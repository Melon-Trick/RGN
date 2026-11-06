// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "coordinated_journey.h"
#include "simulation/force_group.h"
#include <rgn/planning/coordination_schedule.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::studio {
namespace {
using namespace simulation;
constexpr std::size_t members = 2;

SearchSourceStatus sourceStatus(MovementStatus status) {
    switch (status) {
        case MovementStatus::ready:
            return SearchSourceStatus::ready;
        case MovementStatus::stale:
            return SearchSourceStatus::stale;
        case MovementStatus::workLimit:
            return SearchSourceStatus::workLimit;
        case MovementStatus::memoryLimit:
            return SearchSourceStatus::memoryLimit;
        case MovementStatus::allocationFailure:
            return SearchSourceStatus::allocationFailure;
        case MovementStatus::callbackFailure:
            return SearchSourceStatus::callbackFailure;
        case MovementStatus::numericRange:
            return SearchSourceStatus::numericRange;
        case MovementStatus::missingData:
            return SearchSourceStatus::missingData;
        case MovementStatus::phaseLimit:
            return SearchSourceStatus::stateLimit;
        case MovementStatus::unsupported:
            return SearchSourceStatus::unsupported;
        default:
            return SearchSourceStatus::invalid;
    }
}
MovementStatus populationStatus(NeighborStatus status) {
    switch (status) {
        case NeighborStatus::ready:
            return MovementStatus::ready;
        case NeighborStatus::workLimit:
            return MovementStatus::workLimit;
        case NeighborStatus::memoryLimit:
            return MovementStatus::memoryLimit;
        case NeighborStatus::allocationFailure:
            return MovementStatus::allocationFailure;
        case NeighborStatus::missingCoverage:
            return MovementStatus::missingData;
        case NeighborStatus::numericRange:
            return MovementStatus::numericRange;
        default:
            return MovementStatus::invalidInput;
    }
}
MovementStatus searchFailure(SearchStatus status) {
    switch (status) {
        case SearchStatus::noPath:
            return MovementStatus::refused;
        case SearchStatus::workLimit:
            return MovementStatus::workLimit;
        case SearchStatus::memoryLimit:
            return MovementStatus::memoryLimit;
        case SearchStatus::stateLimit:
        case SearchStatus::frontierLimit:
            return MovementStatus::phaseLimit;
        case SearchStatus::missingData:
            return MovementStatus::missingData;
        case SearchStatus::stale:
            return MovementStatus::stale;
        case SearchStatus::unsupported:
            return MovementStatus::unsupported;
        case SearchStatus::allocationFailure:
            return MovementStatus::allocationFailure;
        case SearchStatus::callbackFailure:
            return MovementStatus::callbackFailure;
        case SearchStatus::numericRange:
            return MovementStatus::numericRange;
        default:
            return MovementStatus::invalidInput;
    }
}
class CandidateTrace final : public MovementTrajectory {
public:
    CandidateTrace(const MovementModel& model,
                   const MovementCandidate& candidate,
                   WorkContext& context)
        : model_(model), candidate_(candidate), context_(context) {}
    double duration() const noexcept override {
        return candidate_.request().duration;
    }
    MovementSampleResult sample(double elapsed) override {
        return model_.sample(candidate_, elapsed, context_);
    }
    MovementBoundsResult bounds(double begin, double end) override {
        return model_.bounds(candidate_, begin, end, context_);
    }

private:
    const MovementModel& model_;
    const MovementCandidate& candidate_;
    WorkContext& context_;
};
}

struct CoordinatedJourney::Attempt final : CoordinationScheduleWorld {
    const PreviewScene& scene;
    const SourceRevision epoch;
    JourneySettings settings;
    CoordinatedJourneySettings options;
    std::pmr::memory_resource& memory;
    NavigationConfiguration configuration;
    WorkBudget planning, physical;
    std::array<SceneWorld, members> worlds;
    ForceGroup group;
    std::array<ForceHost, members> hosts;
    std::array<ForceHost*, members> bound{&hosts[0], &hosts[1]};
    std::array<MovementState, members> goals;
    std::array<std::unique_ptr<MovementSequence>, members> routes;
    std::shared_ptr<const MovementModel> model;
    std::array<std::uint64_t, members> legs{};
    std::optional<CoordinationSchedule> schedule;
    std::unique_ptr<NavigationPlan> routePlan;
    std::unique_ptr<SearchQuery> calendarQuery;
    std::size_t routeMember{};
    std::pmr::vector<SearchPathStep> path;
    std::pmr::vector<std::byte> scratch;
    std::array<std::optional<MovementExecution>, members> owners;
    CoordinatedJourneyReport state{};
    std::uint64_t snapshots{};
    double elapsed{};
    bool stopping{};

    Attempt(const PreviewScene& scene,
            JourneySettings settings,
            CoordinatedJourneySettings options,
            std::pmr::memory_resource& memory)
        : scene(scene), epoch(scene.revision()), settings(std::move(settings)), options(options),
          memory(memory), configuration(SceneJourney::profile(this->settings, epoch, memory)),
          planning(this->settings.navigationWork), physical(this->settings.physicalWork),
          worlds{SceneJourney::world(scene, this->settings, {1}, true),
                 SceneJourney::world(scene, this->settings, {2}, true)},
          group(options.separation), hosts{ForceHost(worlds[0],
                                                     worlds[0],
                                                     {1},
                                                     {scene.definition().spawn, {}, {}, 0},
                                                     this->settings.physics,
                                                     nullptr,
                                                     &group),
                                           ForceHost(worlds[1],
                                                     worlds[1],
                                                     {2},
                                                     {options.secondSpawn, {}, {}, 0},
                                                     this->settings.physics,
                                                     nullptr,
                                                     &group)},
          goals{MovementState{scene.definition().goal, {}, {}, 0},
                MovementState{options.secondGoal, {}, {}, 0}},
          path(&memory), scratch(&memory) {}

    SourceRevision revision() const noexcept override {
        return scene.revision();
    }
    SearchSourceStatus exhaustionStatus() const noexcept override {
        return SearchSourceStatus::ready;
    }

    bool coherent() {
        if (revision() == epoch)
            return true;
        if (routePlan)
            state.routes[routeMember].status = SearchStatus::stale;
        if (calendarQuery)
            state.calendar.status = SearchStatus::stale;
        fail(MovementStatus::stale);
        return false;
    }
    void fail(MovementStatus status, MovementRefusal reason = MovementRefusal::none) noexcept {
        fail(ExecutionProblem{ExecutionIssue::movementFailure, status, reason});
    }
    void fail(ExecutionProblem problem) noexcept {
        routePlan.reset();
        calendarQuery.reset();
        state.phase = JourneyPhase::failed;
        state.execution = problem.issue == ExecutionIssue::none
                              ? ExecutionProblem{ExecutionIssue::invalidInput}
                              : problem;
    }

    std::array<MovementObservation, members> observed() const noexcept {
        return {hosts[0].snapshot(), hosts[1].snapshot()};
    }
    MovementState at(std::size_t member, std::size_t progress) const noexcept {
        return progress ? routes[member]->phases()[progress - 1].candidate.request().terminal
                        : routes[member]->request().initial;
    }
    AvoidancePopulationBuild population(const std::array<MovementObservation, members>& before,
                                        WorkContext& context) {
        if (snapshots == std::numeric_limits<std::uint64_t>::max())
            return {NeighborStatus::numericRange, {}};
        std::array<std::optional<Aabb>, members> envelopes;
        for (std::size_t i = 0; i < members; ++i) {
            const auto center =
                Aabb::fromCorners(before[i].state.position, before[i].state.position);
            const auto envelope =
                center ? outerBodyBox(*center, worlds[i].physics.shape.envelope()) : std::nullopt;
            if (!envelope)
                return {NeighborStatus::numericRange, {}};
            envelopes[i] = envelope;
        }
        const std::array inputs{
            NeighborObservation{before[0], *envelopes[0], NeighborKnowledge::linearVelocity, {}},
            NeighborObservation{before[1], *envelopes[1], NeighborKnowledge::linearVelocity, {}}};
        // The closed Studio scene has exactly these two bodies. This finite
        // observation coverage does not extend the physical Volume domain.
        constexpr auto limit = std::numeric_limits<double>::max();
        const auto complete = Aabb::fromCorners({-limit, -limit, -limit}, {limit, limit, limit});
        const auto built = NeighborPopulationBuilder().observations(inputs).build(
            {{3, ++snapshots}, {4, 1}, before[0].time, before[0].time, complete},
            options.neighbors,
            context.work,
            context.memory);
        if (!built.source)
            return {built.status, {}};
        return AvoidancePopulation::prepare(built.source, options.population, context.work);
    }
    MovementPreparation prepare(std::size_t member,
                                const MovementState& from,
                                const MovementState& to,
                                WorkContext& context) {
        return prepareMovement(*model,
                               {from, to, hosts[member].snapshot().body, settings.volume->duration},
                               worlds[member],
                               settings.checks,
                               context.work,
                               context.memory);
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext& context) override {
        auto before = observed();
        std::array<std::optional<MovementCandidate>, members> candidates;
        for (std::size_t i = 0; i < members; ++i) {
            before[i].time = slot.begin;
            before[i].state = at(i, slot.progress[i]);
            const auto target = at(i, slot.progress[i] + (slot.movingMember == i));
            auto prepared = prepare(i, before[i].state, target, context);
            if (!prepared.candidate)
                return prepared.status == MovementStatus::refused
                               || (prepared.status == MovementStatus::unsupported
                                   && prepared.refusal == MovementRefusal::coverage)
                           ? CoordinationSlotCheck{SearchSourceStatus::ready, false}
                           : CoordinationSlotCheck{sourceStatus(prepared.status), false};
            candidates[i] = std::move(prepared.candidate);
        }
        const auto snapshot = population(before, context);
        if (!snapshot.population)
            return {sourceStatus(populationStatus(snapshot.status)), false};
        CandidateTrace first(*model, *candidates[0], context),
            second(*model, *candidates[1], context);
        const std::array phases{
            CoordinatedPhase{0, before[0], *candidates[0], first, options.trackingError},
            CoordinatedPhase{1, before[1], *candidates[1], second, options.trackingError}};
        const auto proof =
            verifyCoordinatedPhases(*snapshot.population, phases, options.separation, context);
        if (proof.status == MovementStatus::unsupported
            && proof.refusal == MovementRefusal::coverage)
            return {SearchSourceStatus::ready,
                    false}; // Complete population; this pair was not proved.
        return {sourceStatus(proof.status), proof.status == MovementStatus::ready};
    }

    void plan() {
        if (state.phase != JourneyPhase::idle || !coherent())
            return;
        state.phase = JourneyPhase::planning;
        if (scene.definition().domain != SceneDomain::volume || !scene.volume().volume
            || !settings.volume || settings.smoothing.enabled || settings.following.enabled
            || !settings.searchExpansionsPerTick || configuration.movements().size() != 1
            || options.population.horizon < settings.volume->duration || !group.bind(bound)) {
            fail(MovementStatus::invalidSettings);
            return;
        }
        model = configuration.movements().front().entry->choice().model;
    }

    void advanceRoute() {
        const auto member = routeMember;
        if (!routePlan) {
            SearchRegistry registry;
            NavigationBuilder builder;
            builder.body(hosts[member].snapshot().body, worlds[member])
                .configuration(configuration)
                .search(registry)
                .volume(*scene.volume().volume, settings.volume->variants, settings.volume->source);
            auto built = builder.build(
                hosts[member].snapshot().state, goals[member], {5, member + 1}, planning, memory);
            if (!built.plan) {
                fail(built.problem.movement != MovementStatus::ready ? built.problem.movement
                     : planning.exhausted()                          ? MovementStatus::workLimit
                                                                     : MovementStatus::invalidInput,
                     built.problem.refusal);
                return;
            }
            routePlan = std::move(built.plan);
            state.routes[member] = routePlan->report().search;
            return;
        }
        const auto report = routePlan->advance(settings.searchExpansionsPerTick);
        state.routes[member] = report.search;
        if (report.phase == NavigationPhase::planning)
            return;
        routes[member] = routePlan->takeSequence();
        routePlan.reset();
        if (!routes[member]) {
            fail(report.problem.movement != MovementStatus::ready
                     ? report.problem.movement
                     : searchFailure(report.search.status),
                 report.problem.refusal);
            return;
        }
        legs[member] = routes[member]->phases().size();
        for (const auto& phase : routes[member]->phases()) {
            const auto& request = phase.candidate.request();
            if (phase.model != model || request.duration != settings.volume->duration
                || request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{}) {
                fail(MovementStatus::unsupported, MovementRefusal::capability);
                return;
            }
        }
        ++routeMember;
    }

    void buildCalendar() {
        SearchRegistry registry;
        if (legs[0] == 0 && legs[1] == 0) {
            WorkContext context{planning, memory};
            const std::array<std::uint64_t, members> progress{};
            const auto hold = check({0, 0, settings.volume->duration, progress, {}}, context);
            if (!hold.admissible) {
                fail(hold.status == SearchSourceStatus::workLimit ? MovementStatus::workLimit
                                                                  : MovementStatus::refused);
                return;
            }
        }
        auto built = CoordinationSchedule::build(*this,
                                                 legs,
                                                 {0,
                                                  settings.volume->duration,
                                                  settings.execution.timeTolerance,
                                                  members,
                                                  options.maximumSlots},
                                                 {6, 1},
                                                 planning);
        if (!built.schedule) {
            fail(planning.exhausted() ? MovementStatus::workLimit
                                      : MovementStatus::invalidSettings);
            return;
        }
        schedule.emplace(std::move(*built.schedule));
        auto query = registry.create(
            settings.strategy, *schedule, {0}, planning, settings.searchLimits, memory);
        if (!query.query) {
            fail(MovementStatus::invalidSettings);
            return;
        }
        calendarQuery = std::move(query.query);
        state.calendar = calendarQuery->report();
    }

    void advancePlanning() {
        // One configured search slice per frame. The active query's frontier
        // persists without copying; only one frontier is retained at a time.
        // Source callbacks and final path/sequence preparation still consume
        // the shared work grant and are not bounded by the expansion count.
        if (routeMember < members) {
            advanceRoute();
            return;
        }
        if (!calendarQuery) {
            buildCalendar();
            return;
        }
        state.calendar = calendarQuery->advance(settings.searchExpansionsPerTick);
        if (state.calendar.status == SearchStatus::inProgress)
            return;
        if (state.calendar.status != SearchStatus::found) {
            fail(searchFailure(state.calendar.status));
            return;
        }
        if (state.calendar.pathSize > settings.maximumPathBytes / sizeof(SearchPathStep)) {
            fail(MovementStatus::memoryLimit);
            return;
        }
        path.resize(state.calendar.pathSize);
        if (path.capacity() > settings.maximumPathBytes / sizeof(SearchPathStep)) {
            fail(MovementStatus::memoryLimit);
            return;
        }
        if (calendarQuery->copyPath(path) != SearchCopyStatus::copied) {
            fail(planning.exhausted() ? MovementStatus::workLimit : MovementStatus::stale);
            return;
        }
        calendarQuery.reset();
        scratch.resize(options.transactionBytes);
        if (scratch.capacity() > options.transactionBytes) {
            fail(MovementStatus::memoryLimit);
            return;
        }
        state.phase = path.size() == 1 ? JourneyPhase::arrived : JourneyPhase::ready;
    }

    bool publish(const std::array<std::optional<MovementCommand>, members>& commands,
                 const AvoidancePopulation* snapshot,
                 std::optional<ForceGroupStep> interval) {
        // Reserve the reads before effect. The two cached host receipts remain
        // available even if owner-side validation later consumes its last credit.
        if (!physical.consume(members)) {
            fail(MovementStatus::workLimit);
            return false;
        }
        const std::array entries{ForceGroupCommand{*commands[0], 0, options.trackingError},
                                 ForceGroupCommand{*commands[1], 1, options.trackingError}};
        const auto result = group.apply(entries, scratch, physical, snapshot, interval);
        if (result.issue != ExecutionIssue::none) {
            fail(result);
            return false;
        }
        WorkBudget reserved(members);
        WorkContext receipts{reserved, memory};
        std::optional<ExecutionProblem> failed;
        for (std::size_t i = 0; i < members; ++i) {
            const auto result =
                hosts[i].reconcile(commands[i]->execution(), commands[i]->sequence(), receipts);
            const auto acknowledged = owners[i]->acknowledge(result);
            if (acknowledged.report.phase == ExecutionPhase::failed)
                failed = acknowledged.report.problem;
            else if (acknowledged.report.phase == ExecutionPhase::awaitingReceipt
                     && (!stopping || result.status != ExecutionReceiptStatus::unknown))
                failed = ExecutionProblem{ExecutionIssue::invalidReceipt};
        }
        if (failed)
            fail(*failed);
        return !failed;
    }
    void openSlot() {
        std::array<std::uint64_t, members> progress;
        const auto selected =
            schedule->readSlot(state.calendar, path, state.settledSlots, progress, physical);
        if (!selected.slot) {
            fail(selected.status == SearchSourceStatus::workLimit ? MovementStatus::workLimit
                                                                  : MovementStatus::stale);
            return;
        }
        const auto before = observed();
        WorkContext context{physical, memory};
        const auto snapshot = population(before, context);
        if (!snapshot.population) {
            fail(populationStatus(snapshot.status));
            return;
        }
        std::array<std::optional<MovementCommand>, members> commands;
        for (std::size_t i = 0; i < members; ++i) {
            const auto start = at(i, progress[i]);
            const auto& actual = before[i].state;
            if (std::abs(before[i].time - selected.slot->begin) > settings.execution.timeTolerance
                || (actual.position - start.position).length()
                       > settings.execution.positionTolerance
                || (actual.velocity - start.velocity).length()
                       > settings.execution.velocityTolerance
                || actual.support != start.support || actual.hostState != start.hostState) {
                fail({ExecutionIssue::deviation});
                return;
            }
            const auto target = at(i, progress[i] + (selected.slot->movingMember == i));
            const auto prepared = prepare(i, actual, target, context);
            if (!prepared.candidate) {
                fail(prepared.status, prepared.refusal);
                return;
            }
            owners[i].emplace(model,
                              *prepared.candidate,
                              worlds[i],
                              settings.execution,
                              SourceRevision{7 + i, state.settledSlots + 1},
                              physical,
                              memory);
            const auto proposal = owners[i]->propose(before[i], settings.physicalStep);
            if (!proposal.command) {
                fail(proposal.update.report.problem);
                return;
            }
            commands[i] = proposal.command;
        }
        if (publish(commands, &*snapshot.population, {})) {
            elapsed = 0;
            state.phase = JourneyPhase::executing;
        }
    }
    void step() {
        if (state.phase != JourneyPhase::planning && state.phase != JourneyPhase::ready
            && state.phase != JourneyPhase::executing && state.phase != JourneyPhase::stopping)
            return;
        if (!coherent())
            return;
        if (state.phase == JourneyPhase::planning) {
            advancePlanning();
            return;
        }
        if (state.phase == JourneyPhase::ready) {
            openSlot();
            return;
        }
        const auto increment = std::min(settings.physicalStep, settings.execution.maximumStep);
        const auto end = std::min(settings.volume->duration, elapsed + increment);
        std::array<std::optional<MovementCommand>, members> commands;
        for (std::size_t i = 0; i < members; ++i) {
            if (stopping && owners[i]->pending())
                commands[i] = owners[i]->pending();
            else {
                const auto proposed = owners[i]->propose(hosts[i].snapshot(), increment);
                if (!proposed.command) {
                    fail(proposed.update.report.problem);
                    return;
                }
                commands[i] = proposed.command;
            }
        }
        if (!publish(commands, nullptr, ForceGroupStep{elapsed, end}))
            return;
        elapsed = end;
        if (end != settings.volume->duration)
            return;
        for (const auto& owner : owners)
            if (owner->report().phase
                != (stopping ? ExecutionPhase::interrupted : ExecutionPhase::completed)) {
                fail({ExecutionIssue::invalidReceipt});
                return;
            }
        ++state.settledSlots;
        state.phase = stopping                                ? JourneyPhase::stopped
                      : state.settledSlots + 1 == path.size() ? JourneyPhase::arrived
                                                              : JourneyPhase::ready;
    }
};

CoordinatedJourney::CoordinatedJourney(const PreviewScene& scene,
                                       JourneySettings settings,
                                       CoordinatedJourneySettings options,
                                       std::pmr::memory_resource& memory)
    : attempt_(std::make_unique<Attempt>(scene, std::move(settings), options, memory)) {}
CoordinatedJourney::~CoordinatedJourney() = default;
void CoordinatedJourney::plan() {
    try {
        attempt_->plan();
    } catch (const std::bad_alloc&) {
        attempt_->fail(MovementStatus::allocationFailure);
    } catch (...) {
        attempt_->fail(MovementStatus::callbackFailure);
    }
}
void CoordinatedJourney::step() {
    try {
        attempt_->step();
    } catch (const std::bad_alloc&) {
        attempt_->fail(MovementStatus::allocationFailure);
    } catch (...) {
        attempt_->fail(MovementStatus::callbackFailure);
    }
}
void CoordinatedJourney::interrupt() noexcept {
    if (attempt_->state.phase == JourneyPhase::planning) {
        if (attempt_->routePlan) {
            attempt_->routePlan->cancel();
            attempt_->state.routes[attempt_->routeMember].status = SearchStatus::cancelled;
            attempt_->routePlan.reset();
        }
        if (attempt_->calendarQuery) {
            attempt_->calendarQuery->cancel();
            attempt_->state.calendar = attempt_->calendarQuery->report();
            attempt_->calendarQuery.reset();
        }
        attempt_->state.phase = JourneyPhase::stopped;
    } else if (attempt_->state.phase == JourneyPhase::ready)
        attempt_->state.phase = JourneyPhase::stopped;
    else if (attempt_->state.phase == JourneyPhase::executing) {
        for (auto& owner : attempt_->owners)
            owner->requestInterruption();
        attempt_->stopping = true;
        attempt_->state.phase = JourneyPhase::stopping;
    }
}
CoordinatedJourneyReport CoordinatedJourney::report() const noexcept {
    auto result = attempt_->state;
    result.observations = attempt_->observed();
    result.planningWork = attempt_->planning.used();
    result.physicalWork = attempt_->physical.used();
    return result;
}
const MovementSequence* CoordinatedJourney::prepared(std::size_t member) const noexcept {
    return member < members ? attempt_->routes[member].get() : nullptr;
}
} // namespace rgn::studio
