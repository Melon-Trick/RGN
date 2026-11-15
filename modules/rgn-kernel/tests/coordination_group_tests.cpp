// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/motion/formation.h>
#include <rgn/navigation/coordination.h>
#include <rgn/support/quota_resource.h>
#include "simulation/force_group.h"
#include "simulation/movement_descriptions.h"
#include "simulation/scene_world.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <rgn/movement/endpoint_trajectory.h>
#include <limits>
#include <string_view>
#include <stdexcept>
#include <vector>

namespace {
using namespace rgn;
using namespace rgn::studio::simulation;
namespace demo = rgn::studio::simulation::demonstration;
constexpr double duration = 2, step = .125;
constexpr auto steps = static_cast<unsigned>(duration / step);
constexpr CoordinationLimits limits{3, 4, 65536, 12};
constexpr Vec3 half{.1, .1, .1};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
SceneWorld world(MovementBody body, bool ground) {
    SceneWorld scene(
        BoxBodyWorld{body, {1, 1}, ground ? Vec3{0, -10, 0} : Vec3{}, half, ground, 0, 20},
        ground ? std::vector<Platform>{{-4, 4, -4, 4}} : std::vector<Platform>{});
    scene.domain = Aabb::fromCorners({-4, -4, -4}, {4, 4, 4});
    return scene;
}
MovementState state(Vec3 p, bool ground) {
    return {p, {}, ground ? std::optional(MovementSupport{1}) : std::nullopt, 0};
}
ForceBodySettings settings(bool ground, double braking = 20) {
    return {2,
            1000,
            20,
            braking,
            1e-7,
            1e-7,
            1e-7,
            65536,
            ground ? ForceConstraint::support : ForceConstraint::freeSpace,
            1e-7};
}

struct Triangle {
    std::array<MovementState, 3> vertices;
    std::array<SceneWorld, 3> worlds;
    ForceGroup group;
    std::array<ForceHost, 3> actors;
    std::array<ForceHost*, 3> members{&actors[0], &actors[1], &actors[2]};
    std::shared_ptr<const MovementModel> model;
    WorkBudget work{1000000};
    WorkContext context{work, *std::pmr::new_delete_resource()};
    std::array<std::optional<MovementExecution>, 3> executions;
    std::array<std::optional<MovementCommand>, 3> commands;
    std::array<std::byte, 128 * 1024> scratch;
    std::uint64_t nomination{}, populationRevision{};

    explicit Triangle(bool ground = true,
                      CoordinationLimits grant = limits,
                      double firstBraking = 20,
                      std::optional<std::array<Vec3, 3>> positions = {})
        : vertices{state(positions ? (*positions)[0] : Vec3{0, ground ? 0. : 2., 0}, ground),
                   state(positions ? (*positions)[1] : Vec3{2, ground ? 0. : 2., 0}, ground),
                   state(positions ? (*positions)[2] : Vec3{1, ground ? 0. : 2., 2}, ground)},
          worlds{world({1}, ground), world({2}, ground), world({3}, ground)}, group(grant),
          actors{
              ForceHost(worlds[0],
                        worlds[0],
                        {1},
                        vertices[0],
                        settings(ground, firstBraking),
                        nullptr,
                        &group),
              ForceHost(worlds[1], worlds[1], {2}, vertices[1], settings(ground), nullptr, &group),
              ForceHost(worlds[2], worlds[2], {3}, vertices[2], settings(ground), nullptr, &group)},
          model(MovementBuilder(ground ? demo::walking({20, 40, 20, 10}, {1, 1, 0})
                                       : demo::flying({20, 40, 20, 10}, {1, 1, 0}, 100))
                    .build({2, 1})
                    .model) {
        require(group.bind(members) && model, "explicit force group composition");
    }

    void nominate(std::array<std::size_t, 3> goals = {1, 2, 0}) {
        nominateStates({vertices[goals[0]], vertices[goals[1]], vertices[goals[2]]});
    }

    void nominateStates(const std::array<MovementState, 3>& goals) {
        ++nomination;
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto observed = actors[i].snapshot();
            auto prepared = prepareMovement(*model,
                                            {observed.state, goals[i], observed.body, duration},
                                            worlds[i],
                                            {65536, 1e-7, 1e-7},
                                            work,
                                            context.memory);
            require(prepared.candidate.has_value(), "individual physical candidate");
            executions[i].emplace(model,
                                  *prepared.candidate,
                                  worlds[i],
                                  MovementExecutionSettings{1e-6, 1e-6, 1e-6, step, 65536},
                                  SourceRevision{3 + nomination, i + 1},
                                  work,
                                  context.memory);
        }
        propose();
    }

    void propose() {
        for (std::size_t i = 0; i < actors.size(); ++i) {
            if (const auto& pending = executions[i]->pending();
                pending && pending->kind() == MovementCommandKind::interrupt) {
                commands[i] = *pending;
                continue;
            }
            commands[i] = executions[i]->propose(actors[i].snapshot(), step).command;
            require(commands[i].has_value(), "each existing owner stages one pending command");
        }
    }

    AvoidancePopulation population(std::optional<Vec3> external = {}, double coverage = 32) {
        std::vector<NeighborObservation> input;
        input.reserve(actors.size() + bool(external));
        const auto envelope = [](Vec3 center) {
            return *Aabb::fromCorners(center - half, center + half);
        };
        const auto time = actors.front().snapshot().time;
        for (std::size_t i = 0; i < actors.size(); ++i) {
            const auto observed = actors[i].snapshot();
            input.push_back({observed,
                             envelope(observed.state.position),
                             NeighborKnowledge::linearVelocity,
                             {}});
        }
        if (external)
            input.push_back({{{4}, {1, 1}, 1, time, {*external, {}, {}, 0}, {}},
                             envelope(*external),
                             NeighborKnowledge::positionOnly,
                             {}});
        const auto neighbors = NeighborPopulationBuilder().observations(input).build(
            {{4, ++populationRevision},
             {5, 1},
             time,
             time,
             Aabb::fromCorners({-coverage, -coverage, -coverage}, {coverage, coverage, coverage})},
            {4, 2, 65536},
            work,
            context.memory);
        require(bool(neighbors.source), "complete current population");
        const auto result = AvoidancePopulation::prepare(
            neighbors.source, {duration, 5, .25, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9}, work);
        require(result.population.has_value(), "checked group population");
        return *result.population;
    }

    static auto entries(const std::array<std::optional<MovementCommand>, 3>& batch) {
        return std::array{ForceGroupCommand{*batch[0], 0, 1e-6},
                          ForceGroupCommand{*batch[1], 1, 1e-6},
                          ForceGroupCommand{*batch[2], 2, 1e-6}};
    }
    auto entries() const {
        return entries(commands);
    }
    ExecutionProblem apply(const AvoidancePopulation* neighbors = nullptr) {
        return group.apply(entries(), scratch, work, neighbors);
    }
    ExecutionProblem continueAt(unsigned index) {
        return group.apply(
            entries(), scratch, work, nullptr, ForceGroupStep{index * step, (index + 1) * step});
    }
    ExecutionProblem mixedAt(unsigned index, const AvoidancePopulation& neighbors) {
        return group.apply(entries(),
                           scratch,
                           work,
                           &neighbors,
                           {ForceGroupStep{index * step, (index + 1) * step}});
    }
    void begin() {
        nominate();
        beginNominated();
    }
    void beginNominated() {
        const auto neighbors = population();
        require(apply(&neighbors).issue == ExecutionIssue::none, "joint departure");
        acknowledgeAll();
    }
    void advance() {
        propose();
        require(apply().issue == ExecutionIssue::none, "joint advance");
        acknowledgeAll();
    }
    ExecutionReceipt receipt(std::size_t i) {
        return actors[i].reconcile(commands[i]->execution(), commands[i]->sequence(), context);
    }
    void acknowledge(std::size_t i) {
        const auto result = receipt(i);
        require(result.status == ExecutionReceiptStatus::applied, "physical receipt cached");
        executions[i]->acknowledge(result);
    }
    void acknowledgeAll() {
        for (std::size_t i = 0; i < actors.size(); ++i)
            acknowledge(i);
    }
    bool untouched() const {
        for (const auto& actor : actors)
            if (actor.appliedCommands || actor.physicsSteps || actor.snapshot().owner)
                return false;
        return true;
    }
};

auto nativeStarts(const Triangle& group) {
    return std::array{CoordinatedStart{0, *group.commands[0], 1e-6, {}},
                      CoordinatedStart{1, *group.commands[1], 1e-6, {}},
                      CoordinatedStart{2, *group.commands[2], 1e-6, {}}};
}

void nativeStartComposition() {
    for (const bool ground : {true, false}) {
        Triangle group(ground);
        group.nominate();
        const auto population = group.population();
        auto members = nativeStarts(group);
        for (auto& member : members)
            member.steeringFrame = population.source()->description().frame;
        const auto result = verifyCoordinatedStarts(population, members, limits, group.context);
        require(result.status == MovementStatus::ready && result.source == SourceRevision{1, 1}
                    && result.coverage == MovementCoverage::wholeMovement && group.untouched(),
                "shared start uses native models for ground and volume without applying them");
    }
}

void nativeStartContracts() {
    Triangle group;
    group.nominate();
    const auto population = group.population();
    auto members = nativeStarts(group);
    members[1].neighborIndex = 0;
    require(verifyCoordinatedStarts(population, members, limits, group.context).status
                == MovementStatus::invalidInput,
            "duplicate indices refuse the common proof");
    members[1].neighborIndex = 1;
    members[0].steeringFrame = SourceRevision{99, 1};
    require(verifyCoordinatedStarts(population, members, limits, group.context).status
                    == MovementStatus::stale
                && group.untouched(),
            "steering frame mismatch refuses without effect");
    members[0].steeringFrame.reset();
    auto reduced = limits;
    reduced.maximumMembers = 2;
    require(verifyCoordinatedStarts(population, members, reduced, group.context).status
                == MovementStatus::phaseLimit,
            "member cap applies before allocation");
    require(group.apply(&population).issue == ExecutionIssue::none, "actual joint begin");
    group.acknowledgeAll();
    group.propose();
    require(checkCoordinatedStart(*group.commands[0]) == MovementStatus::unsupported,
            "an actual advance is not an eligible joint begin");
}

void nativeStartOwnership() {
    Triangle group;
    group.nominate();
    const auto population = group.population();
    const auto members = nativeStarts(group);
    for (int attempt = 0; attempt < 2; ++attempt) {
        require(verifyCoordinatedStarts(population, members, limits, group.context).status
                        == MovementStatus::ready
                    && group.untouched(),
                "borrowed proof neither consumes a pending command nor takes authority");
        for (std::size_t index = 0; index < members.size(); ++index) {
            require(group.executions[index]->pending()
                        && group.executions[index]->pending()->sequence()
                               == members[index].command.sequence()
                        && group.executions[index]->report().phase
                               == ExecutionPhase::awaitingReceipt,
                    "same live pending commands and owners survive proof return");
        }
    }
}

void nativeStartResources() {
    Triangle group;
    group.nominate();
    const auto population = group.population();
    const auto members = nativeStarts(group);
    std::uint64_t exactWork{};
    std::size_t exactBytes{};
    const auto run = [&](std::uint64_t credits, std::size_t bytes) {
        WorkBudget work(credits);
        QuotaResource memory(65536, *std::pmr::new_delete_resource());
        WorkContext context{work, memory};
        auto settings = limits;
        settings.maximumScratchBytes = bytes;
        const auto result = verifyCoordinatedStarts(population, members, settings, context);
        exactWork = work.used();
        exactBytes = memory.peak();
        require(memory.resident() == 0 && group.untouched(),
                "all proof scratch retires and the host is unchanged");
        return result.status;
    };
    require(run(65536, 65536) == MovementStatus::ready, "measure real native proof resources");
    const auto work = exactWork;
    const auto bytes = exactBytes;
    require(work > 0 && bytes > 0 && run(work, bytes) == MovementStatus::ready,
            "exact measured work and scratch caps suffice");
    require(run(work - 1, bytes) == MovementStatus::workLimit,
            "one less credit refuses without renewed grant");
    require(run(work, bytes - 1) == MovementStatus::memoryLimit,
            "one less scratch byte refuses including the continuous sweep");
    require(run(0, bytes) == MovementStatus::workLimit && exactBytes == 0,
            "no scratch allocation before the initial work admission");
    std::printf(
        "native start exact work=%llu scratch=%zu\n", static_cast<unsigned long long>(work), bytes);
}

void nativeStartConsumers() {
    Triangle group;
    group.nominate();
    const auto population = group.population();
    const auto members = nativeStarts(group);
    require(verifyCoordinatedStarts(population, members, limits, group.context).status
                    == MovementStatus::ready
                && group.untouched(),
            "proof succeeds before atomic publication");
    require(group.apply(&population).issue == ExecutionIssue::none, "host applies the exact group");
    group.acknowledgeAll();
    for (unsigned tick = 0; tick < steps; ++tick)
        group.advance();
    for (std::size_t index = 0; index < members.size(); ++index) {
        const auto arrived = group.actors[index].snapshot();
        require(
            !arrived.owner && arrived.time == duration
                && (arrived.state.position - group.vertices[(index + 1) % members.size()].position)
                           .length()
                       < 1e-6
                && group.executions[index]->report().phase == ExecutionPhase::completed,
            "physical receipts complete each existing owner at its real destination");
    }
}

class EndpointTrace final : public EndpointTrajectory {
public:
    EndpointTrace(const MovementState& initial,
                  MovementState terminal,
                  double duration,
                  WorkContext& context)
        : EndpointTrajectory(initial, terminal, duration, context),
          box(*Aabb::fromCorners(initial.position, terminal.position)) {}
    Aabb box;
    unsigned calls{};
    bool missing{}, throws{}, allocate{};

private:
    MovementBoundsResult enclose(double, double, WorkContext& context) override {
        ++calls;
        // Deliberately ignore a failed host debit: the base must still refuse READY.
        (void)context.work.consume(1);
        if (throws)
            throw std::runtime_error("host bounds");
        if (allocate)
            throw std::bad_alloc{};
        return {MovementStatus::ready, missing ? std::nullopt : std::optional{box}};
    }
};
void endpointComposition() {
    auto initial = state({0, 0, 0}, true), terminal = state({2, 0, 0}, true);
    terminal.hostState = 42;
    WorkBudget work(64);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    EndpointTrace trace(initial, terminal, 1, context);
    const auto start = trace.sample(0), end = trace.sample(1);
    require(trace.duration() == 1 && start.sample.position == initial.position
                && end.sample.position == terminal.position && end.sample.hostState == 42
                && end.sample.contact->support == terminal.support && trace.calls == 0
                && work.used() == 0,
            "native exact endpoints retain state/contact with no invented interior sample");
    require(trace.sample(.5).status == MovementStatus::unsupported
                && trace.bounds(0, 1).status == MovementStatus::ready && work.used() == 2,
            "host supplies actual enclosure under the same grant");
}
void endpointContracts() {
    auto initial = state({0, 0, 0}, false), terminal = state({2, 0, 0}, false);
    WorkBudget work(64);
    WorkContext context{work, *std::pmr::new_delete_resource()};
    EndpointTrace trace(initial, terminal, 1, context);
    trace.box = *Aabb::fromCorners({10, 0, 0}, {11, 0, 0});
    require(trace.bounds(0, .5).status == MovementStatus::callbackFailure
                && trace.bounds(.5, 1).status == MovementStatus::callbackFailure,
            "both endpoint enclosure obligations live in the kernel");
    trace.missing = true;
    require(trace.bounds(0, 1).status == MovementStatus::callbackFailure,
            "ready without bounds refuses");
    trace.missing = false;
    trace.throws = true;
    require(trace.bounds(0, 1).status == MovementStatus::callbackFailure,
            "host exception stays a refusal");
    trace.throws = false;
    trace.allocate = true;
    require(trace.bounds(0, 1).status == MovementStatus::allocationFailure,
            "upstream allocation failure stays typed");
    Triangle group;
    group.begin();
    const auto engagement = *group.executions[0]->engagement();
    auto stopped = engagement.observation().state;
    require(checkCoordinatedStop(engagement, stopped, 0, .5) == MovementStatus::ready,
            "real settled engagement accepts a finite stop interval");
    require(checkCoordinatedStop(engagement, stopped, 0, engagement.remaining())
                == MovementStatus::unsupported,
            "stop must precede nominal completion");
    require(checkCoordinatedStop(engagement, stopped, std::ldexp(1., 53), .5)
                == MovementStatus::numericRange,
            "an unrepresentable absolute deadline refuses without changing the generic sweep");
    require(checkCoordinatedStop(engagement, stopped, 0, 0) == MovementStatus::invalidInput,
            "positive duration is required");
    stopped.velocity = {1, 0, 0};
    require(checkCoordinatedStop(engagement, stopped, 0, .5) == MovementStatus::invalidInput,
            "a stop endpoint is at rest");
}
void endpointOwnership() {
    auto initial = state({0, 0, 0}, false), terminal = state({2, 0, 0}, false);
    WorkBudget work(64);
    QuotaResource memory(0, *std::pmr::new_delete_resource());
    WorkContext context{work, memory};
    EndpointTrace trace(initial, terminal, 1, context);
    terminal.position = {99, 0, 0};
    require(
        trace.sample(1).sample.position == Vec3{2, 0, 0}
            && trace.bounds(0, 1).status == MovementStatus::ready && initial.position == Vec3{}
            && memory.peak() == 0,
        "terminal copied once, initial/context borrowed without retained allocation or effects");
}
void endpointResources() {
    const auto initial = state({0, 0, 0}, false), terminal = state({1, 0, 0}, false);
    for (std::uint64_t credits = 0; credits < 3; ++credits) {
        WorkBudget work(credits);
        QuotaResource memory(0, *std::pmr::new_delete_resource());
        WorkContext context{work, memory};
        EndpointTrace trace(initial, terminal, 1, context);
        const auto result = trace.bounds(0, 1);
        require(result.status == (credits == 2 ? MovementStatus::ready : MovementStatus::workLimit)
                    && work.used() <= credits && memory.peak() == 0
                    && trace.calls == (credits ? 1U : 0U),
                "dispatch and host credits are exact, no allocation or implicit grant");
    }
}
void endpointConsumers() {
    Triangle group;
    group.begin();
    const std::array engagements{*group.executions[0]->engagement(),
                                 *group.executions[1]->engagement(),
                                 *group.executions[2]->engagement()};
    std::array traces{EndpointTrace(engagements[0].observation().state,
                                    engagements[0].observation().state,
                                    .5,
                                    group.context),
                      EndpointTrace(engagements[1].observation().state,
                                    engagements[1].observation().state,
                                    .5,
                                    group.context),
                      EndpointTrace(engagements[2].observation().state,
                                    engagements[2].observation().state,
                                    .5,
                                    group.context)};
    std::array phases{CoordinatedContinuation{0, engagements[0], traces[0], 1e-6},
                      CoordinatedContinuation{1, engagements[1], traces[1], 1e-6},
                      CoordinatedContinuation{2, engagements[2], traces[2], 1e-6}};
    const auto population = group.population();
    const std::array priorSteps{
        group.actors[0].physicsSteps, group.actors[1].physicsSteps, group.actors[2].physicsSteps};
    require(verifyCoordinatedContinuations(population, phases, limits, group.context).status
                == MovementStatus::ready,
            "same continuous verifier consumes the real receipt-backed native endpoint traces");
    for (std::size_t index = 0; index < phases.size(); ++index) {
        const auto now = group.actors[index].snapshot();
        const auto before = engagements[index].observation();
        require(now.owner == before.owner && now.state == before.state
                    && now.version == before.version && now.time == before.time
                    && group.actors[index].physicsSteps == priorSteps[index],
                "a stop proof changes no physical observation or authority");
    }
}

void formationRing(bool ground) {
    constexpr double radius = 1.5, turn = .125;
    const auto lateral = std::sqrt(3.) * radius / 2;
    const double height = ground ? 0 : 1;
    const std::array slots{FormationSlot{1, {radius, 0, 0}},
                           FormationSlot{2, {-radius / 2, lateral, 0}},
                           FormationSlot{3, {-radius / 2, -lateral, 0}}};
    auto assignments = slots;
    assignments.front() = {};
    Triangle ring(ground,
                  limits,
                  20,
                  std::array{Vec3{radius, height, 0},
                             Vec3{-radius / 2, height, -lateral},
                             Vec3{-radius / 2, height, lateral}});
    std::array<MovementState, 3> goals;
    double minimumGap = std::numeric_limits<double>::max();
    const double gapBound = 2 * lateral * std::cos(turn / 2);
    constexpr unsigned phases = 4;
    for (unsigned phase = 1; phase <= phases; ++phase) {
        const auto peers = ring.population();
        const auto& source = *peers.source();
        const auto& description = source.description();
        FormationEpoch epoch{{description.frame, description.sampledAt}, {13, 2 * phase - 1}};
        const auto angle = turn * phase;
        const Vec3 center{.25 * phase, height + (ground ? 0 : .125 * phase), -.125 * phase};
        const Vec3 previousCenter = center - Vec3{.25, ground ? 0. : .125, -.125};
        SteeringFrameObservation frame{center,
                                       {std::cos(angle), 0, -std::sin(angle)},
                                       {0, 1, 0},
                                       {},
                                       {},
                                       epoch.steering,
                                       epoch.formation};
        FormationAssignments current{epoch.formation, description.revision, assignments};
        if (phase == 1) {
            const auto observed = ring.actors.front().snapshot();
            const auto proposed = selectFreeFormationSlot(
                source, frame, {epoch, current, slots, 0, observed, .04}, ring.work);
            require(proposed.placement && proposed.placement->slot == slots.front().identity
                        && proposed.placement->matches(epoch, description.revision, observed),
                    "unassigned body proposes the remaining angular slot");
            assignments.front() = slots.front();
            ++epoch.formation.revision;
            frame.revision = current.formation = epoch.formation;
            require(
                !proposed.placement->matches(epoch, description.revision, observed),
                "assignment publication retires the earlier proposal before physical admission");
        }
        for (std::size_t i = 0; i < goals.size(); ++i) {
            const auto observed = ring.actors[i].snapshot();
            const auto target = resolveAssignedFormationSlot(
                source, frame, current, i, observed.body, epoch, ring.work);
            require(target.target && target.target->motion
                        && target.target->motion->velocity == Vec3{},
                    "a current assigned slot resolves a rest endpoint");
            goals[i] = state(target.target->position, ground);
        }
        ring.nominateStates(goals);
        require(ring.apply(&peers).issue == ExecutionIssue::none, "ring phases admit jointly");
        ring.acknowledgeAll();
        for (unsigned tick = 0; tick < steps; ++tick) {
            ring.advance();
            const auto a = ring.actors[0].snapshot(), b = ring.actors[1].snapshot(),
                       c = ring.actors[2].snapshot();
            const auto ab = (a.state.position - b.state.position).length();
            const auto bc = (b.state.position - c.state.position).length();
            const auto ca = (c.state.position - a.state.position).length();
            const auto centroid = (a.state.position + b.state.position + c.state.position) / 3;
            const double fraction = double(tick + 1) / steps;
            const double blend = fraction * fraction * (3 - 2 * fraction);
            require(a.time == b.time && b.time == c.time && std::abs(ab - bc) < 1e-6
                        && std::abs(bc - ca) < 1e-6
                        && (centroid - previousCenter - (center - previousCenter) * blend).length()
                               < 1e-6
                        && ab >= gapBound - 1e-6,
                    "every receipt preserves the moving center and angular distribution");
            minimumGap = std::min({minimumGap, ab, bc, ca});
        }
        for (std::size_t i = 0; i < goals.size(); ++i) {
            const auto arrived = ring.actors[i].snapshot();
            require(!arrived.owner && arrived.state.support == goals[i].support
                        && (arrived.state.position - goals[i].position).length() < 1e-6
                        && ring.executions[i]->report().phase == ExecutionPhase::completed,
                    "each member observes its assigned endpoint and releases authority");
        }
    }
    std::array<MovementObservation, 3> before;
    for (std::size_t i = 0; i < before.size(); ++i)
        before[i] = ring.actors[i].snapshot();
    std::swap(goals[0], goals[1]);
    ring.nominateStates(goals);
    const auto conflict = ring.population();
    require(ring.apply(&conflict).refusal == MovementRefusal::coverage,
            "distinct ring slots cannot authorize an intersecting swap");
    for (std::size_t i = 0; i < before.size(); ++i) {
        const auto after = ring.actors[i].snapshot();
        require(!after.owner && after.version == before[i].version
                    && after.state == before[i].state,
                "ring conflict leaves every body unchanged");
    }
    std::printf("formation ring %s minimum_gap=%.6f phases=%u\n",
                ground ? "ground" : "volume",
                minimumGap,
                phases);
}

void rotation() {
    for (const bool ground : {true, false}) {
        Triangle t(ground);
        t.nominate();
        const auto neighbors = t.population();
        require(t.actors[0].submit(*t.commands[0], t.context).status
                        == ExecutionReceiptStatus::unknown
                    && t.untouched(),
                "group-owned host cannot apply an individual departure");
        require(t.apply(&neighbors).issue == ExecutionIssue::none, "joint departure is admitted");
        t.acknowledgeAll();
        double gap = std::numeric_limits<double>::max();
        for (unsigned k = 0; k < steps; ++k) {
            t.propose();
            require(t.apply().issue == ExecutionIssue::none, "joint physical advance");
            t.acknowledgeAll();
            for (std::size_t i = 0; i < t.actors.size(); ++i) {
                const auto a = t.actors[i].snapshot();
                const auto b = t.actors[(i + 1) % t.actors.size()].snapshot();
                require(a.time == b.time, "all physical observations share the clock");
                gap = std::min(gap, (a.state.position - b.state.position).length());
            }
        }
        for (std::size_t i = 0; i < t.actors.size(); ++i) {
            const auto a = t.actors[i].snapshot();
            require(
                !a.owner && a.time == duration && t.actors[i].physicsSteps == steps
                    && (a.state.position - t.vertices[(i + 1) % t.actors.size()].position).length()
                           < 1e-6
                    && t.executions[i]->report().phase == ExecutionPhase::completed,
                "each owner observes its own arrival and release");
        }
        require(gap > .95, "observed rotation stays separated");
        std::printf("group %s gap=%.6f ticks=%u work=%llu\n",
                    ground ? "support" : "volume",
                    gap,
                    steps * 3,
                    static_cast<unsigned long long>(t.work.used()));
    }
}

void conflicts() {
    for (std::size_t first = 0; first < 3; ++first) {
        Triangle t;
        std::array<std::size_t, 3> goals{0, 1, 2};
        goals[first] = (first + 1) % goals.size();
        t.nominate(goals);
        const auto neighbors = t.population();
        const auto result = t.apply(&neighbors);
        require(result.movement == MovementStatus::unsupported
                    && result.refusal == MovementRefusal::coverage && t.untouched(),
                "no first departure is safe with both other bodies holding");
    }
    Triangle crossing;
    crossing.nominate({1, 0, 2});
    const auto peers = crossing.population();
    require(crossing.apply(&peers).refusal == MovementRefusal::coverage && crossing.untouched(),
            "interior collision refuses the entire batch before effect");
    Triangle outside;
    outside.nominate();
    const auto external = outside.population(Vec3{1, 0, 0});
    require(outside.apply(&external).refusal == MovementRefusal::coverage && outside.untouched(),
            "external occupation stays in the group proof");
}

void epochs() {
    for (bool starting : {true, false}) {
        Triangle t;
        t.nominate();
        const auto neighbors = t.population();
        if (!starting) {
            require(t.apply(&neighbors).issue == ExecutionIssue::none, "initial group adopted");
            t.acknowledgeAll();
            t.propose();
        }
        const auto first = t.actors[0].snapshot(), second = t.actors[1].snapshot();
        t.actors.back().impulse({.01, 0, 0});
        const auto failure = t.apply(starting ? &neighbors : nullptr);
        require(failure.issue == ExecutionIssue::staleObservation
                    && t.actors[0].snapshot().version == first.version
                    && t.actors[1].snapshot().version == second.version
                    && t.actors[0].snapshot().time == first.time && t.actors[0].physicsSteps == 0
                    && t.receipt(0).status == ExecutionReceiptStatus::unknown,
                "a late stale member publishes none of the staged states");
    }
}

void receipts() {
    Triangle t;
    t.nominate();
    const auto neighbors = t.population();
    require(t.apply(&neighbors).issue == ExecutionIssue::none, "group begins");
    t.acknowledgeAll();
    t.propose();
    require(t.apply().issue == ExecutionIssue::none, "group advances");
    t.acknowledge(0);
    t.acknowledge(1);
    t.executions[2]->acknowledge({t.commands[2]->execution(),
                                  t.commands[2]->sequence(),
                                  ExecutionReceiptStatus::unknown,
                                  {},
                                  {}});
    require(t.executions[2]->pending() && !t.executions[2]->engagement(),
            "receipt loss leaves that owner unresolved");
    const auto before = t.actors[2].snapshot();
    require(t.apply().issue == ExecutionIssue::none && t.actors[2].physicsSteps == 1
                && t.actors[2].snapshot().version == before.version,
            "repeated batch obtains cached effects without advancing the clock");
    t.acknowledge(2);
    require(t.executions[2]->engagement().has_value(), "owner reconciles its own physical receipt");
    t.propose();
    require(t.apply().issue == ExecutionIssue::none, "group resumes after full reconciliation");
    t.acknowledgeAll();
}

void resources() {
    Triangle t;
    t.nominate();
    const auto neighbors = t.population();
    WorkBudget empty(0);
    require(t.group.apply(t.entries(), t.scratch, empty, &neighbors).movement
                    == MovementStatus::workLimit
                && t.untouched(),
            "zero credits prevent any effect");
    require(t.group.apply(t.entries(), {}, t.work, &neighbors).movement
                    == MovementStatus::memoryLimit
                && t.untouched(),
            "the staging buffer has no heap fallback");
    auto grant = limits;
    grant.maximumScratchBytes = 0;
    Triangle capped(true, grant);
    capped.nominate();
    const auto population = capped.population();
    require(capped.apply(&population).movement == MovementStatus::memoryLimit && capped.untouched(),
            "the continuous proof has an independent byte ceiling");
}

void abandonment() {
    Triangle t;
    t.nominate({1, 0, 2});
    const auto incompatible = t.population();
    require(t.apply(&incompatible).refusal == MovementRefusal::coverage && t.untouched(),
            "a rejected departure remains pending without effect");
    const auto rejected = t.commands;
    t.actors.back().impulse({}); // Advance the observation version before settlement.
    require(t.group.abandon(t.entries(), t.scratch, t.work).issue == ExecutionIssue::none
                && t.untouched(),
            "abandonment resolves a stale attempt before effect");
    for (std::size_t i = 0; i < t.actors.size(); ++i) {
        const auto receipt = t.receipt(i);
        require(receipt.status == ExecutionReceiptStatus::declined && receipt.observation
                    && receipt.observation->state == t.vertices[i] && receipt.observation->time == 0
                    && receipt.observation->version > t.commands[i]->before().version,
                "declined receipt carries the real observation without moving");
        require(t.executions[i]->acknowledge(receipt).event == ExecutionEvent::declined
                    && !t.executions[i]->pending(),
                "the individual owner resolves the declined command");
    }
    const auto after = t.actors.front().snapshot();
    require(t.group.abandon(t.entries(), {}, t.work).issue == ExecutionIssue::none
                && t.actors.front().snapshot().version == after.version
                && t.apply(&incompatible).issue == ExecutionIssue::staleObservation,
            "duplicate abandonment is idempotent and the old start cannot take effect");

    t.nominate();
    const auto fresh = t.population();
    const auto applied = t.commands;
    require(t.apply(&fresh).issue == ExecutionIssue::none, "fresh attempt can start after refusal");
    t.acknowledgeAll();
    for (unsigned i = 0; i < steps; ++i)
        t.advance();
    require(t.group.abandon(Triangle::entries(applied), t.scratch, t.work).issue
                    == ExecutionIssue::staleObservation
                && t.group.abandon(Triangle::entries(rejected), t.scratch, t.work).issue
                       == ExecutionIssue::staleObservation,
            "a replaced receipt does not allow old departures to be falsely declined");
}

void deferredStop() {
    constexpr unsigned cancelAt = 4;
    for (const bool ground : {true, false}) {
        Triangle t(ground);
        t.begin();
        for (unsigned i = 0; i < cancelAt; ++i)
            t.advance();
        const auto requested = t.actors.front().snapshot();
        require(requested.state.velocity.length() > 0, "interruption requested while moving");
        t.executions[0]->requestInterruption();
        double minimum = std::numeric_limits<double>::max();
        for (unsigned i = cancelAt; i < steps; ++i) {
            t.propose();
            require(t.commands[0]->kind() == MovementCommandKind::interrupt
                        && t.commands[1]->kind() == MovementCommandKind::advance
                        && t.continueAt(i).issue == ExecutionIssue::none,
                    "the pending interrupt progresses with other owners' advances");
            for (std::size_t j = 0; j < t.actors.size(); ++j) {
                const auto a = t.actors[j].snapshot(),
                           b = t.actors[(j + 1) % t.actors.size()].snapshot();
                require(a.time == b.time && a.time == (i + 1) * step,
                        "the interrupted body preserves the common clock");
                minimum = std::min(minimum, (a.state.position - b.state.position).length());
            }
            const auto stopped = t.receipt(0);
            if (i + 1 == steps) {
                require(stopped.status == ExecutionReceiptStatus::applied && stopped.observation
                            && stopped.observation->state.velocity == Vec3{}
                            && !stopped.observation->owner,
                        "the stop receipt appears at physical rest");
            } else {
                require(stopped.status == ExecutionReceiptStatus::unknown && stopped.observation
                            && stopped.observation->owner,
                        "an in-flight continuation cannot acknowledge physical stopping");
            }
            t.executions[0]->acknowledge(stopped);
            t.acknowledge(1);
            t.acknowledge(2);
        }
        const auto settled = t.actors.front().snapshot();
        require(settled.time == duration && settled.state == t.vertices[1]
                    && settled.state.position != requested.state.position && minimum > .95
                    && t.executions[0]->report().phase == ExecutionPhase::interrupted
                    && t.executions[1]->report().phase == ExecutionPhase::completed
                    && t.executions[2]->report().phase == ExecutionPhase::completed,
                "the stopped and uninterrupted owners settle the same physical phase");
        std::printf("group stop %s protection=%.6f gap=%.6f ticks=%llu work=%llu\n",
                    ground ? "support" : "volume",
                    settled.time - requested.time,
                    minimum,
                    static_cast<unsigned long long>(t.actors[0].physicsSteps
                                                    + t.actors[1].physicsSteps
                                                    + t.actors[2].physicsSteps),
                    static_cast<unsigned long long>(t.work.used()));
    }
}

void allStop() {
    Triangle t;
    t.begin();
    t.advance();
    for (auto& execution : t.executions)
        execution->requestInterruption();
    t.propose();
    require(t.continueAt(1).issue == ExecutionIssue::none,
            "an explicit interval advances all stops");
    const auto version = t.actors.front().snapshot().version;
    bool refusedSolo = false;
    try {
        t.actors.front().safetyTick(step, t.context);
    } catch (const std::runtime_error&) {
        refusedSolo = true;
    }
    require(refusedSolo && t.actors.front().snapshot().version == version,
            "individual safety ticks cannot bypass the group proof");
    require(t.continueAt(1).issue == ExecutionIssue::none
                && t.actors.front().snapshot().version == version
                && t.actors.front().physicsSteps == 2
                && t.receipt(0).status == ExecutionReceiptStatus::unknown,
            "replaying an all-stop interval does not advance the group");
    for (unsigned i = 2; i < steps; ++i)
        require(t.continueAt(i).issue == ExecutionIssue::none,
                "the same interrupt commands can protect distinct ticks");
    require(t.continueAt(steps - 1).issue == ExecutionIssue::none, "terminal retry is idempotent");
    t.acknowledgeAll();
    for (std::size_t i = 0; i < t.actors.size(); ++i)
        require(t.actors[i].physicsSteps == steps && !t.actors[i].snapshot().owner
                    && t.executions[i]->report().phase == ExecutionPhase::interrupted,
                "every interrupted owner reconciles its own final receipt");
}

void stopEpochs() {
    Triangle t;
    t.begin();
    t.advance();
    t.executions[0]->requestInterruption();
    t.propose();
    require(t.continueAt(1).issue == ExecutionIssue::none, "first protected stop tick applied");
    t.acknowledge(1);
    t.acknowledge(2);
    t.propose();
    const auto before = t.actors.front().snapshot();
    t.worlds.back().physics.version = {1, 2};
    require(t.continueAt(2).issue == ExecutionIssue::staleObservation
                && t.actors.front().snapshot().version == before.version
                && t.actors.front().snapshot().state == before.state
                && t.actors.front().snapshot().time == before.time
                && t.actors[1].snapshot().time == before.time
                && t.receipt(0).status == ExecutionReceiptStatus::unknown
                && t.receipt(1).status == ExecutionReceiptStatus::unknown,
            "a changed late member prevents any new effects or applied receipts");
}

void stopResources() {
    Triangle t;
    t.nominate();
    const auto initial = t.actors.front().snapshot();
    require(t.group.abandon(t.entries(), {}, t.work).movement == MovementStatus::memoryLimit
                && t.actors.front().snapshot().version == initial.version
                && t.receipt(0).status == ExecutionReceiptStatus::unknown,
            "abandonment cannot publish a partial result when scratch is exhausted");
    const auto neighbors = t.population();
    require(t.apply(&neighbors).issue == ExecutionIssue::none,
            "original attempt remains retryable");
    t.acknowledgeAll();
    t.advance();
    t.executions[0]->requestInterruption();
    t.propose();
    const auto before = t.actors.front().snapshot();
    WorkBudget shortStep(16);
    require(
        t.group.apply(t.entries(), t.scratch, shortStep, nullptr, ForceGroupStep{step, 2 * step})
                    .movement
                == MovementStatus::workLimit
            && t.actors.front().snapshot().version == before.version
            && t.actors.front().snapshot().time == before.time && !t.actors.front().stopping(),
        "exhausted staging credits publish neither a stop intent nor a physical step");
    require(t.continueAt(1).issue == ExecutionIssue::none && t.actors.front().stopping(),
            "a new explicit attempt can publish the protected continuation");
}

constexpr double brakeWindow = .5;

std::array<MovementEngagement, 3> interruptGroup(Triangle& t) {
    std::array engagements{*t.executions[0]->engagement(),
                           *t.executions[1]->engagement(),
                           *t.executions[2]->engagement()};
    for (auto& execution : t.executions)
        execution->requestInterruption();
    t.propose();
    return engagements;
}

std::array<MovementEngagement, 3> proposeBraking(Triangle& t) {
    t.begin();
    for (unsigned i = 0; i < 4; ++i)
        t.advance();
    return interruptGroup(t);
}

bool noBrakeEffects(Triangle& t, std::span<const MovementEngagement> engagements) {
    for (std::size_t i = 0; i < t.actors.size(); ++i) {
        const auto now = t.actors[i].snapshot();
        const auto& before = engagements[i].observation();
        if (now.time != before.time || now.version != before.version || now.state != before.state
            || now.owner != before.owner || t.actors[i].stopping()
            || t.receipt(i).status != ExecutionReceiptStatus::unknown)
            return false;
    }
    return true;
}

void earlyBrake() {
    for (const bool ground : {true, false}) {
        Triangle t(ground);
        const auto engagements = proposeBraking(t);
        const auto population = t.population();
        const auto used = t.work.used();
        require(
            t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, t.work)
                    .issue
                == ExecutionIssue::none,
            "joint braking and hold are published");
        for (std::size_t i = 0; i < t.actors.size(); ++i) {
            const auto stopped = t.actors[i].snapshot();
            const auto& before = engagements[i].observation();
            require(stopped.time == before.time + brakeWindow && stopped.time < duration
                        && stopped.state.velocity == Vec3{} && !stopped.owner
                        && stopped.state.position != before.state.position
                        && stopped.state.position != t.vertices[(i + 1) % t.actors.size()].position
                        && bool(stopped.state.support) == ground && t.actors[i].physicsSteps == 5,
                    "the moving body physically stops before its destination and holds");
        }
        std::printf("early group brake %s from=%.3f to=%.3f work=%llu\n",
                    ground ? "support" : "volume",
                    engagements.front().observation().time,
                    t.actors.front().snapshot().time,
                    static_cast<unsigned long long>(t.work.used() - used));
        const auto actual = t.receipt(2);
        t.executions[2]->acknowledge(
            {actual.execution, actual.sequence, ExecutionReceiptStatus::unknown, {}, {}});
        t.acknowledge(0);
        t.acknowledge(1);
        require(t.executions[2]->pending()
                    && t.executions[2]->report().phase == ExecutionPhase::awaitingReceipt,
                "an unresolved interruption cannot report physical release");
        require(
            t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, t.work)
                        .issue
                    == ExecutionIssue::none
                && t.actors[2].physicsSteps == 5,
            "replaying the group stop never repeats its physical effect");
        t.acknowledge(2);
        for (const auto& execution : t.executions)
            require(execution->report().phase == ExecutionPhase::interrupted
                        && !execution->pending(),
                    "each owner reconciles its actual terminal receipt");
    }
}

void brakeRefusals() {
    Triangle t;
    const auto engagements = proposeBraking(t);
    const auto open = t.population();
    const auto result =
        t.group.stopEarly(t.entries(), engagements, open, .03125, t.scratch, t.work);
    require(result.movement == MovementStatus::refused
                && result.refusal == MovementRefusal::duration && noBrakeEffects(t, engagements),
            "too little time to brake is refused before any physical effect");
    const auto intruder = t.population(t.actors[0].snapshot().state.position + Vec3{0, 0, -.75});
    const auto blocked =
        t.group.stopEarly(t.entries(), engagements, intruder, brakeWindow, t.scratch, t.work);
    require(blocked.movement == MovementStatus::unsupported
                && blocked.refusal == MovementRefusal::coverage && noBrakeEffects(t, engagements),
            "an external actor may reach the braking or hold window");
    const auto partial = t.population({}, 3);
    const auto missing =
        t.group.stopEarly(t.entries(), engagements, partial, brakeWindow, t.scratch, t.work);
    require(missing.movement == MovementStatus::unsupported
                && missing.refusal == MovementRefusal::coverage && noBrakeEffects(t, engagements),
            "the proof cannot claim a stop with incomplete external coverage");
    require(t.group.stopEarly(t.entries(), engagements, open, brakeWindow, t.scratch, t.work).issue
                == ExecutionIssue::none,
            "explicit retry with sufficient coverage can settle the same pending intents");
}

void brakeSeparation() {
    constexpr double holdUntil = .984375;
    for (const bool compatible : {false, true}) {
        Triangle t(true, limits, compatible ? 20. : 2.8);
        t.nominateStates({state({3.45, 0, 0}, true), state({3.87, 0, 0}, true), t.vertices[2]});
        t.beginNominated();
        for (unsigned i = 0; i < steps / 2; ++i)
            t.advance();
        const auto engagements = interruptGroup(t);
        const auto population = t.population();
        require(t.actors[2].snapshot().state == t.vertices[2],
                "the third engaged body is already at rest");
        const auto result =
            t.group.stopEarly(t.entries(), engagements, population, holdUntil, t.scratch, t.work);
        if (compatible) {
            require(result.issue == ExecutionIssue::none
                        && t.actors[2].snapshot().state == t.vertices[2]
                        && t.actors[2].snapshot().time == duration / 2 + holdUntil,
                    "the already stationary body holds through the common deadline");
            t.acknowledgeAll();
        } else {
            require(result.movement == MovementStatus::unsupported
                        && result.refusal == MovementRefusal::coverage
                        && noBrakeEffects(t, engagements),
                    "a slower follower cannot brake through a group member's hold");
        }
    }
}

class RevisionDuringProof final : public NeighborSource {
public:
    RevisionDuringProof(const NeighborSource& source, SceneWorld& world)
        : source_(source), world_(world) {}
    const NeighborDescription& description() const noexcept override {
        return source_.description();
    }
    std::span<const NeighborObservation> observations() const noexcept override {
        return source_.observations();
    }
    NeighborBuildStatistics statistics() const noexcept override {
        return source_.statistics();
    }
    NeighborQueryResult query(const NeighborQuery& query,
                              std::span<std::size_t> output,
                              WorkBudget& work) const noexcept override {
        world_.physics.version = {1, 2};
        return source_.query(query, output, work);
    }

private:
    const NeighborSource& source_;
    SceneWorld& world_;
};

void brakeEpochs() {
    Triangle t;
    t.begin();
    const auto old = t.population();
    for (unsigned i = 0; i < 4; ++i)
        t.advance();
    const auto engagements = interruptGroup(t);
    require(
        t.group.stopEarly(t.entries(), engagements, old, brakeWindow, t.scratch, t.work).movement
                == MovementStatus::stale
            && noBrakeEffects(t, engagements),
        "a previous population clock cannot authorize a new branch");
    const auto fresh = t.population();
    const auto mutating = AvoidancePopulation::prepare(
        std::make_shared<RevisionDuringProof>(*fresh.source(), t.worlds.back()),
        fresh.settings(),
        t.work);
    require(mutating.population.has_value(), "proof callback uses valid immutable observations");
    require(
        t.group.stopEarly(
                   t.entries(), engagements, *mutating.population, brakeWindow, t.scratch, t.work)
                    .issue
                == ExecutionIssue::staleObservation
            && t.worlds.back().revision() == SourceRevision{1, 2} && noBrakeEffects(t, engagements),
        "a late source revision prevents publishing any staged effects");
}

void brakeResources() {
    Triangle reference;
    const auto initial = proposeBraking(reference);
    const auto baseline = reference.population();
    const auto used = reference.work.used();
    require(reference.group
                    .stopEarly(reference.entries(),
                               initial,
                               baseline,
                               brakeWindow,
                               reference.scratch,
                               reference.work)
                    .issue
                == ExecutionIssue::none,
            "measure an accepted brake under the common work context");
    const auto exact = reference.work.used() - used;
    Triangle t;
    const auto engagements = proposeBraking(t);
    const auto population = t.population();
    require(
        t.group.stopEarly(t.entries(), engagements, population, brakeWindow, {}, t.work).movement
                == MovementStatus::memoryLimit
            && noBrakeEffects(t, engagements),
        "no retained allocation or effect on exhausted staging scratch");
    WorkBudget shortWork(exact - 1);
    require(
        t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, shortWork)
                    .movement
                == MovementStatus::workLimit
            && noBrakeEffects(t, engagements),
        "the final publication guard uses the original work grant");
    WorkBudget enough(exact);
    require(t.group.stopEarly(t.entries(), engagements, population, brakeWindow, t.scratch, enough)
                        .issue
                    == ExecutionIssue::none
                && enough.used() == exact,
            "an explicit retry reuses the scratch and succeeds with the exact grant");
}

constexpr unsigned mixedStart = 4;
constexpr unsigned quickBrakeStart = 5;

auto observations(const Triangle& group) {
    return std::array{
        group.actors[0].snapshot(), group.actors[1].snapshot(), group.actors[2].snapshot()};
}

bool unchanged(const Triangle& group, const std::array<MovementObservation, 3>& before) {
    const auto current = observations(group);
    for (std::size_t i = 0; i < current.size(); ++i)
        if (current[i].version != before[i].version || current[i].time != before[i].time
            || current[i].state != before[i].state || current[i].owner != before[i].owner)
            return false;
    return true;
}

void nominateMixed(Triangle& group, unsigned start = mixedStart) {
    group.begin();
    for (unsigned i = 0; i < start; ++i)
        group.advance();
    group.executions[0]->requestInterruption();
    group.propose();
}

void acknowledgeMixed(Triangle& group, bool final) {
    for (std::size_t i = 0; i < group.actors.size(); ++i) {
        const auto receipt = group.receipt(i);
        const bool holding = group.commands[i]->kind() == MovementCommandKind::interrupt && !final;
        require(
            receipt.status
                    == (holding ? ExecutionReceiptStatus::unknown : ExecutionReceiptStatus::applied)
                && receipt.observation
                && receipt.observation->time == group.actors[i].snapshot().time,
            "each owner receives its own progress or terminal receipt");
        group.executions[i]->acknowledge(receipt);
    }
}

void mixedBraking() {
    for (const bool ground : {true, false}) {
        Triangle group(ground, limits, 3.5);
        nominateMixed(group);
        const auto initial = observations(group);
        std::array<std::optional<MovementState>, 3> resting;
        std::array<double, 3> firstRest{};
        std::uint64_t mixedWork{};
        for (unsigned i = mixedStart; i < steps; ++i) {
            if (i == 7) {
                group.executions[2]->requestInterruption();
                group.propose();
            }
            const auto population = group.population();
            const auto previous = group.work.used();
            require(group.mixedAt(i, population).issue == ExecutionIssue::none,
                    "mixed braking publishes one synchronized step");
            mixedWork += group.work.used() - previous;
            const bool final = i + 1 == steps;
            for (const auto member : {0u, 2u}) {
                const auto observed = group.actors[member].snapshot();
                if (group.commands[member]->kind() != MovementCommandKind::interrupt)
                    continue;
                if (observed.state.velocity == Vec3{} && !resting[member]) {
                    resting[member] = observed.state;
                    firstRest[member] = observed.time;
                }
                if (resting[member])
                    require(
                        observed.state == *resting[member] && bool(observed.owner) == !final,
                        "the body holds its observed stop pose and authority until the common end");
            }
            acknowledgeMixed(group, final);
            if (!final && i + 1 != 7)
                group.propose();
        }
        require(firstRest[0] > initial[0].time && firstRest[0] < firstRest[2]
                    && firstRest[2] < duration
                    && group.actors[0].snapshot().state.position != initial[0].state.position
                    && group.actors[1].snapshot().state == group.vertices[2]
                    && group.executions[1]->report().phase == ExecutionPhase::completed
                    && group.executions[0]->report().phase == ExecutionPhase::interrupted
                    && group.executions[2]->report().phase == ExecutionPhase::interrupted,
                "two moving bodies stop at different times while the nominal body arrives");
        std::printf("mixed brake %s rest=%.3f,%.3f end=%.3f work=%llu\n",
                    ground ? "support" : "volume",
                    firstRest[0],
                    firstRest[2],
                    duration,
                    static_cast<unsigned long long>(mixedWork));
    }
}

void brakeClock(bool unrepresentable) {
    Triangle group(false);
    const double origin = unrepresentable ? 0x1p52 : 0x1p20;
    for (auto& actor : group.actors)
        actor.idleTick(origin, group.context);
    group.begin();
    if (!unrepresentable)
        for (unsigned i = 0; i + 1 < steps; ++i)
            group.advance();
    for (auto& execution : group.executions)
        execution->requestInterruption();
    group.propose();
    const auto before = observations(group);
    const double begin = unrepresentable ? 0. : duration - step;
    const auto intermediate = begin + .05;
    auto population = group.population();
    const auto first = group.group.apply(group.entries(),
                                         group.scratch,
                                         group.work,
                                         &population,
                                         ForceGroupStep{begin, intermediate});
    if (unrepresentable) {
        require(first.movement == MovementStatus::numericRange && unchanged(group, before),
                "a rounded-away physical tick refuses before publishing any member");
        return;
    }
    require(first.issue == ExecutionIssue::none, "decimal step at a translated clock");
    const auto after = observations(group);
    for (std::size_t i = 0; i < after.size(); ++i)
        require(after[i].time == after[0].time && after[i].time > before[i].time
                    && after[i].time - before[i].time <= intermediate - begin
                    && after[i].owner == before[i].owner,
                "all stop paths consume the same bounded physical interval");
    acknowledgeMixed(group, false);
    group.propose();
    population = group.population();
    require(group.group
                    .apply(group.entries(),
                           group.scratch,
                           group.work,
                           &population,
                           ForceGroupStep{intermediate, duration})
                    .issue
                == ExecutionIssue::none,
            "last decimal interval settles the common stop");
    acknowledgeMixed(group, true);
    const auto stopped = observations(group);
    for (std::size_t i = 0; i < stopped.size(); ++i)
        require(!stopped[i].owner && stopped[i].state.velocity == Vec3{}
                    && stopped[i].time == stopped[0].time && stopped[i].time > after[i].time
                    && stopped[i].time <= origin + duration
                    && group.executions[i]->stopped().has_value(),
                "near-deadline braking settles each receipt within the original slot");
}

void mixedConflict() {
    Triangle group;
    group.nominateStates({state({3.45, 0, 0}, true), state({3.87, 0, 0}, true), group.vertices[2]});
    group.beginNominated();
    constexpr auto changeAt = steps / 2;
    for (unsigned i = 0; i < changeAt; ++i)
        group.advance();
    group.executions[1]->requestInterruption();
    group.propose();
    const auto before = observations(group);
    const auto population = group.population();
    const auto refused = group.mixedAt(changeAt, population);
    require(
        refused.movement == MovementStatus::unsupported
            && refused.refusal == MovementRefusal::coverage && unchanged(group, before)
            && !group.actors[1].stopping(),
        "a nominal follower that would later hit the leader's hold refuses before the first tick");
    require(group.continueAt(changeAt).issue == ExecutionIssue::none
                && group.actors[1].snapshot().time == (changeAt + 1) * step,
            "the explicitly selected nominal suffix remains valid under the original proof");
}

void mixedCoverage() {
    Triangle group;
    nominateMixed(group, quickBrakeStart);
    const auto original = group.population();
    require(group.mixedAt(quickBrakeStart, original).issue == ExecutionIssue::none,
            "initial mixed step accepted");
    acknowledgeMixed(group, false);
    group.propose();
    const auto before = observations(group);
    const auto current = quickBrakeStart + 1;
    require(group.continueAt(current).movement == MovementStatus::unsupported
                && unchanged(group, before),
            "the nominal path cannot replace an already applied brake");
    require(group.mixedAt(current, original).movement == MovementStatus::stale
                && unchanged(group, before),
            "a new step cannot reuse a previous population clock");
    const auto partial = group.population({}, 3);
    const auto uncovered = group.mixedAt(current, partial);
    require(uncovered.movement == MovementStatus::unsupported
                && uncovered.refusal == MovementRefusal::coverage && unchanged(group, before),
            "an uncovered suffix leaves the previously published brake and receipts intact");
    const auto fresh = group.population();
    require(group.mixedAt(current, fresh).issue == ExecutionIssue::none,
            "a fresh full view explicitly resumes the same committed brake");
    acknowledgeMixed(group, false);
    group.propose();
    const auto resumed = observations(group);
    group.worlds.back().physics.version = {1, 2};
    const auto revised = group.population();
    require(group.mixedAt(current + 1, revised).issue == ExecutionIssue::staleObservation
                && unchanged(group, resumed) && group.actors[0].stopping(),
            "a revised world prevents publication even with a fresh population");
}

void mixedReceipts() {
    Triangle group(false);
    nominateMixed(group, quickBrakeStart);
    const auto population = group.population();
    require(group.mixedAt(quickBrakeStart, population).issue == ExecutionIssue::none,
            "mixed tick applied");
    const auto before = observations(group);
    const auto lost = group.receipt(1);
    group.executions[1]->acknowledge(
        {lost.execution, lost.sequence, ExecutionReceiptStatus::unknown, {}, {}});
    require(!group.executions[1]->propose(before[1], step).command
                && group.executions[1]->report().phase == ExecutionPhase::awaitingReceipt,
            "the continuing owner needs its own lost receipt");
    require(group.mixedAt(quickBrakeStart, population).issue == ExecutionIssue::none
                && unchanged(group, before),
            "replaying the step returns the original effects and clocks");
    acknowledgeMixed(group, false);
    require(group.executions[1]->report().phase == ExecutionPhase::active
                && group.executions[0]->report().phase == ExecutionPhase::awaitingReceipt
                && before[0].state.velocity == Vec3{},
            "a physically stopped body remains protected while the other owner resumes");
}

void mixedResources() {
    Triangle reference;
    nominateMixed(reference, quickBrakeStart);
    const auto baseline = reference.population();
    const auto before = reference.work.used();
    require(reference.mixedAt(quickBrakeStart, baseline).issue == ExecutionIssue::none,
            "measure the first mixed proof and step");
    const auto exact = reference.work.used() - before;
    Triangle group;
    nominateMixed(group, quickBrakeStart);
    const auto population = group.population();
    const auto initial = observations(group);
    const auto interval = ForceGroupStep{quickBrakeStart * step, (quickBrakeStart + 1) * step};
    require(group.group.apply(group.entries(), {}, group.work, &population, interval).movement
                    == MovementStatus::memoryLimit
                && unchanged(group, initial),
            "mixed scratch exhaustion publishes no partial brake");
    WorkBudget shortWork(exact - 1);
    require(
        group.group.apply(group.entries(), group.scratch, shortWork, &population, interval).movement
                == MovementStatus::workLimit
            && unchanged(group, initial) && !group.actors[0].stopping(),
        "the final publication guard shares the original grant");
    WorkBudget exactWork(exact);
    require(
        group.group.apply(group.entries(), group.scratch, exactWork, &population, interval).issue
                == ExecutionIssue::none
            && exactWork.used() == exact,
        "a new explicit attempt reuses the scratch and exact grant");
}
} // namespace

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    try {
        if (mode == "endpoint-composition")
            endpointComposition();
        else if (mode == "endpoint-contracts")
            endpointContracts();
        else if (mode == "endpoint-ownership")
            endpointOwnership();
        else if (mode == "endpoint-resources")
            endpointResources();
        else if (mode == "endpoint-consumers")
            endpointConsumers();
        else if (mode == "native-start-composition")
            nativeStartComposition();
        else if (mode == "native-start-contracts")
            nativeStartContracts();
        else if (mode == "native-start-ownership")
            nativeStartOwnership();
        else if (mode == "native-start-resources")
            nativeStartResources();
        else if (mode == "native-start-consumers")
            nativeStartConsumers();
        else if (mode == "rotation") {
            rotation();
            formationRing(true);
            formationRing(false);
        } else if (mode == "conflicts")
            conflicts();
        else if (mode == "epochs")
            epochs();
        else if (mode == "receipts")
            receipts();
        else if (mode == "resources")
            resources();
        else if (mode == "abandon")
            abandonment();
        else if (mode == "deferred-stop")
            deferredStop();
        else if (mode == "all-stop")
            allStop();
        else if (mode == "stop-epochs")
            stopEpochs();
        else if (mode == "stop-resources")
            stopResources();
        else if (mode == "early-brake")
            earlyBrake();
        else if (mode == "brake-refusals")
            brakeRefusals();
        else if (mode == "brake-separation")
            brakeSeparation();
        else if (mode == "brake-epochs")
            brakeEpochs();
        else if (mode == "brake-resources")
            brakeResources();
        else if (mode == "mixed-braking")
            mixedBraking();
        else if (mode == "brake-clock" || mode == "brake-clock-range")
            brakeClock(mode == "brake-clock-range");
        else if (mode == "mixed-conflict")
            mixedConflict();
        else if (mode == "mixed-coverage")
            mixedCoverage();
        else if (mode == "mixed-receipts")
            mixedReceipts();
        else if (mode == "mixed-resources")
            mixedResources();
        else
            return 2;
        std::printf("group %s passed\n", argv[1]);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "group: %s\n", error.what());
        return 1;
    }
}
