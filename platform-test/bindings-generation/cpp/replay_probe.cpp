// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "replay_probe_codec.h"
#include "simulation/force_group.h"
#include "simulation/scene_world.h"
#include <rgn/planning/search_registry.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <stdexcept>

namespace rgn_probe::replay {
using namespace rgn;
using namespace rgn::studio::simulation;
using Status = CoordinationReplayStatus;

constexpr std::size_t memberCount = 2;
constexpr double duration = 2, step = .125, speed = 2;
constexpr std::size_t bytes = 1 << 18;
constexpr std::uint64_t hostWork = 65'536;
constexpr SourceRevision worldRevision{7, 2}, modelRevision{5, 1}, calendarRevision{707, 1};
constexpr Vec3 half{.125, .125, .125};
constexpr CoordinationLimits groupLimits{memberCount, memberCount, bytes, 12};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

std::array<MovementState, 2> lane(std::size_t member) {
    const auto direction = member == 0 ? 1. : -1.;
    const MovementState before{
        {-2 * direction, 2, -2 * direction}, {speed * direction, 0, 0}, {}, 0};
    const MovementState after{before.position + before.velocity * duration,
                              before.velocity,
                              before.support,
                              before.hostState};
    return {before, after};
}

// Same linear declaration used by the JNI fixture. ForceGroup integrates the
// actuation separately and the cursor requires the resulting exact observation.
class LinearModel final : public MovementModel {
public:
    SourceRevision revision() const noexcept override {
        return modelRevision;
    }
    MovementPrediction
    predict(const MovementRequest& request, Vec3, WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}, {}};
        return {MovementStatus::ready,
                {},
                {{}, {}, request.duration, 0, MovementContact::endpointSupport, 0}};
    }
    MovementSampleResult
    sample(const MovementCandidate& candidate, double time, WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto& state = candidate.request().initial;
        return {MovementStatus::ready,
                {state.position + state.velocity * time, state.velocity, {}, state.hostState}};
    }
    MovementBoundsResult bounds(const MovementCandidate& candidate,
                                double begin,
                                double end,
                                WorkContext& context) const override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit, {}};
        const auto& state = candidate.request().initial;
        const auto first = state.position + state.velocity * begin;
        const auto last = state.position + state.velocity * end;
        return {MovementStatus::ready,
                Aabb::fromCorners({std::min(first.x, last.x), first.y, first.z},
                                  {std::max(first.x, last.x), first.y, first.z})};
    }
};

class CalendarWorld final : public CoordinationScheduleWorld {
public:
    SourceRevision revision() const noexcept override {
        return revision_;
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return SearchSourceStatus::ready;
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext&) override {
        return {SearchSourceStatus::ready, slot.moves(0) && slot.moves(1)};
    }
    void revise() noexcept {
        ++revision_.revision;
    }

private:
    SourceRevision revision_{788, 1};
};
}

using namespace rgn_probe::replay;
struct RgnReplayProbeAuthority {
    RgnReplayProbeAuthority(std::size_t member, ForceGroup& group)
        : body{member + 1}, states(lane(member)),
          world(BoxBodyWorld{body, worldRevision, {}, half, false, 0, 20}, {}),
          host(world,
               world,
               body,
               states.front(),
               {2, 1000, 20, 20, 1e-7, 1e-7, 1e-7, 1 << 16, ForceConstraint::freeSpace, 1e-7},
               nullptr,
               &group) {}

    MovementBody body;
    std::array<MovementState, 2> states;
    SceneWorld world;
    ForceHost host;
    std::optional<MovementExecution> execution;
};

struct RgnReplayProbe {
    explicit RgnReplayProbe(std::uint64_t maximumWork)
        : work(maximumWork),
          actors{RgnReplayProbeAuthority(0, group), RgnReplayProbeAuthority(1, group)},
          routes{CoordinationReplayRoute{actors[0].body, actors[0].states, legModels, holdModels},
                 CoordinationReplayRoute{actors[1].body, actors[1].states, legModels, holdModels}} {
        require(group.bind(hosts), "bind actual host group");
        auto model = std::make_shared<const LinearModel>();
        for (auto& actor : actors) {
            const auto prepared =
                prepareMovement(*model,
                                {actor.states.front(), actor.states.back(), actor.body, duration},
                                actor.world,
                                {bytes, 1e-7, 1e-7},
                                physics,
                                memory);
            require(prepared.candidate.has_value(), "prepare native linear trajectory");
            actor.execution.emplace(model,
                                    *prepared.candidate,
                                    actor.world,
                                    MovementExecutionSettings{1e-6, 1e-6, 1e-6, step, bytes},
                                    SourceRevision{6, actor.body.value},
                                    physics,
                                    memory);
        }
        auto built = CoordinationSchedule::build(
            planning, legs, {0, duration, 0, memberCount, 1, true}, calendarRevision, physics);
        require(built.schedule.has_value(), "build native calendar");
        schedule.emplace(std::move(*built.schedule));
        const auto query = SearchRegistry().create(
            searchAlgorithms::aStar, *schedule, {}, physics, {16, 16, bytes}, memory);
        require(bool(query.query), "choose native schedule");
        selected = query.query->advance(16);
        require(selected.status == SearchStatus::found && selected.pathSize == path.size()
                    && query.query->copyPath(path) == SearchCopyStatus::copied,
                "copy selected joint slot");
        cursor.emplace(*schedule, selected, path, routes, replayMembers);
    }

    const RgnReplayProbeAuthority*
    authenticate(const RgnReplayProbeAuthority* given) const noexcept {
        // Fixed two actors. Never follow a foreign opaque address into memory.
        for (const auto& own : actors)
            if (&own == given)
                return &own;
        return nullptr;
    }

    bool released() const noexcept {
        return std::ranges::all_of(actors, [](const auto& actor) {
            return !actor.execution->pending()
                   && actor.execution->report().authority == ExecutionAuthority::notOwned;
        });
    }

    bool prepare() {
        for (auto& actor : actors)
            if (!actor.execution->propose(actor.host.snapshot(), step).command)
                return false;
        return true;
    }

    AvoidancePopulation population() {
        const auto observe = [](const auto& actor) {
            const auto observation = actor.host.snapshot();
            const auto point = observation.state.position;
            return NeighborObservation{observation,
                                       *Aabb::fromCorners(point - half, point + half),
                                       NeighborKnowledge::linearVelocity,
                                       {}};
        };
        const std::array input{observe(actors[0]), observe(actors[1])};
        const auto coverage = Aabb::fromCorners({-32, -32, -32}, {32, 32, 32});
        const auto neighbors = NeighborPopulationBuilder().observations(input).build(
            {{2, 1}, {99, 1}, 0, 0, coverage}, {memberCount, memberCount, bytes}, physics, memory);
        require(bool(neighbors.source), "complete population before physical group start");
        const auto checked = AvoidancePopulation::prepare(
            neighbors.source, {duration, 4, 1, .125, {1, 0, 0}, 0, 0, 0}, physics);
        require(checked.population.has_value(), "prepare separation before the joint effect");
        return *checked.population;
    }

    ExecutionReceipt receipt(std::size_t member) {
        auto& actor = actors[member];
        const auto& pending = *actor.execution->pending();
        const auto result = actor.host.reconcile(pending.execution(), pending.sequence(), context);
        require(result.status == ExecutionReceiptStatus::applied,
                "read original host ledger receipt");
        return result;
    }

    bool apply(bool loseFinalReceipt) {
        if (!actors[0].execution->pending() || !actors[1].execution->pending())
            return false;
        const auto& first = *actors[0].execution->pending();
        const auto& second = *actors[1].execution->pending();
        if (loseFinalReceipt && (!first.final() || !second.final()))
            return false;
        const std::array commands{ForceGroupCommand{first, 0, 1e-6},
                                  ForceGroupCommand{second, 1, 1e-6}};
        const auto proof =
            first.kind() == MovementCommandKind::begin ? std::optional{population()} : std::nullopt;
        if (group.apply(commands, scratch, physics, proof ? &*proof : nullptr).issue
            != ExecutionIssue::none)
            return false;
        actors[0].execution->acknowledge(receipt(0));
        auto applied = receipt(1);
        if (loseFinalReceipt) {
            applied.status = ExecutionReceiptStatus::unknown;
            applied.observation.reset();
        }
        actors[1].execution->acknowledge(applied);
        return true;
    }

    bool reconcile(bool original) {
        auto& execution = *actors[1].execution;
        if (!execution.pending())
            return false;
        auto applied = receipt(1);
        if (!original)
            ++applied.sequence;
        execution.acknowledge(applied);
        return execution.pending().has_value() != original;
    }

    WorkBudget work, physics{hostWork};
    QuotaResource memory{bytes, *std::pmr::new_delete_resource()};
    WorkContext context{physics, memory};
    CalendarWorld planning;
    ForceGroup group{groupLimits};
    std::array<RgnReplayProbeAuthority, memberCount> actors;
    std::array<ForceHost*, memberCount> hosts{&actors[0].host, &actors[1].host};
    const std::array<std::uint64_t, memberCount> legs{1, 1};
    const std::array<SourceRevision, 1> legModels{modelRevision};
    const std::array<SourceRevision, 2> holdModels{modelRevision, modelRevision};
    const std::array<CoordinationReplayRoute, memberCount> routes;
    std::array<SearchPathStep, 2> path;
    SearchReport selected;
    std::array<CoordinationReplayMember, memberCount> replayMembers;
    std::array<std::byte, bytes> scratch;
    std::optional<CoordinationSchedule> schedule;
    std::optional<CoordinationReplay> cursor;
};

RgnReplayProbe* rgnReplayProbeCreate(uint64_t work) {
    try {
        return new RgnReplayProbe(work);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "replay fixture: %s\n", error.what());
        return nullptr;
    } catch (...) {
        return nullptr;
    }
}

bool rgnReplayProbeDestroy(RgnReplayProbe* probe) {
    if (!probe || !probe->released())
        return false;
    delete probe;
    return true;
}

RgnReplayProbeAuthorityView rgnReplayProbeAuthority(const RgnReplayProbe* probe, size_t member) {
    return probe && member < memberCount ? &probe->actors[member] : nullptr;
}

RgnReplayProbeStatus rgnReplayProbeOpen(RgnReplayProbe* probe,
                                        const RgnReplayProbeAuthority* const* authorities,
                                        size_t count,
                                        uint64_t* output,
                                        size_t capacity) {
    if (!probe || !authorities || count != memberCount)
        return encode(Status::invalid);
    if (probe->cursor->nextSlot() < probe->path.size() - 1) {
        if (capacity < count)
            return encode(Status::stateLimit);
        if (!output)
            return encode(Status::invalid);
        if (!probe->work.consume(count))
            return encode(Status::workLimit);
    }
    std::array<CoordinationReplayInput, memberCount> inputs;
    for (std::size_t member = 0; member < count; ++member) {
        const auto* authority = probe->authenticate(authorities[member]);
        if (!authority)
            return encode(Status::invalid);
        inputs[member] = {&*authority->execution, authority->host.snapshot()};
    }
    std::array<std::uint64_t, memberCount> progress;
    const auto result = probe->cursor->open(inputs, progress, probe->work);
    // A routes: O(A) copy from the existing scratch, after the cursor validates
    // all members. The fixed fixture scratch costs O(A) stack and no allocation.
    if (result == Status::ready)
        std::ranges::copy(progress, output);
    return encode(result);
}

RgnReplayProbeStatus rgnReplayProbeApprove(RgnReplayProbe* probe,
                                           RgnReplayProbeMember member,
                                           const RgnReplayProbeAuthority* authority) {
    const auto* own = probe ? probe->authenticate(authority) : nullptr;
    return own ? encode(probe->cursor->approve(
                     member, *own->execution, own->host.snapshot(), probe->work))
               : encode(Status::invalid);
}

RgnReplayProbeStatus rgnReplayProbeSettle(RgnReplayProbe* probe,
                                          const RgnReplayProbeAuthority* const* authorities,
                                          size_t count) {
    if (!probe || !authorities || count != memberCount)
        return encode(Status::invalid);
    std::array<const MovementExecution*, memberCount> inputs;
    for (std::size_t member = 0; member < count; ++member) {
        const auto* authority = probe->authenticate(authorities[member]);
        if (!authority)
            return encode(Status::invalid);
        inputs[member] = &*authority->execution;
    }
    return encode(probe->cursor->settle(inputs, probe->work));
}

size_t rgnReplayProbeNextSlot(const RgnReplayProbe* probe) {
    return probe ? probe->cursor->nextSlot() : 0;
}

RgnReplayProbeStatus
rgnReplayProbeReadSlot(RgnReplayProbe* probe, size_t index, RgnReplayProbeSlot* output) {
    if (!probe || !output)
        return encode(Status::invalid);
    std::array<std::uint64_t, memberCount> progress;
    const auto read =
        probe->schedule->readSlot(probe->selected, probe->path, index, progress, probe->work);
    if (!read.slot) {
        switch (read.status) {
            case SearchSourceStatus::stale:
                return encode(Status::stale);
            case SearchSourceStatus::workLimit:
                return encode(Status::workLimit);
            default:
                return encode(Status::invalid);
        }
    }
    const auto& slot = *read.slot;
    const auto moving = std::uint64_t{slot.moves(0)} | (std::uint64_t{slot.moves(1)} << 1);
    *output = {probe->selected.revision.identity,
               probe->selected.revision.revision,
               slot.index,
               slot.begin,
               slot.end,
               progress[0],
               progress[1],
               moving};
    return encode(Status::ready);
}

uint64_t rgnReplayProbeWork(const RgnReplayProbe* probe) {
    return probe ? probe->work.used() : 0;
}

bool rgnReplayProbePrepare(RgnReplayProbe* probe) {
    try {
        return probe && probe->prepare();
    } catch (...) {
        return false;
    }
}

bool rgnReplayProbeApply(RgnReplayProbe* probe, bool loseFinalReceipt) {
    try {
        return probe && probe->apply(loseFinalReceipt);
    } catch (...) {
        return false;
    }
}

bool rgnReplayProbeReconcile(RgnReplayProbe* probe, bool original) {
    try {
        return probe && probe->reconcile(original);
    } catch (...) {
        return false;
    }
}

void rgnReplayProbeRevise(RgnReplayProbe* probe) {
    if (probe)
        probe->planning.revise();
}

bool rgnReplayProbeObserve(const RgnReplayProbe* probe,
                           size_t member,
                           RgnReplayProbeObserved* output) {
    if (!probe || !output || member >= memberCount)
        return false;
    const auto& host = probe->actors[member].host;
    const auto observed = host.snapshot();
    *output = {observed.body.value,
               host.appliedCommands,
               observed.time,
               observed.state.position.x,
               observed.owner.has_value()};
    return true;
}
