// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "coordinated_journey.h"
#include "detail/candidate_trace.h"
#include "simulation/force_group.h"
#include <rgn/planning/coordination_schedule.h>
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::studio {
namespace {
using namespace simulation;
constexpr std::size_t members = 2;
using navigation_detail::CandidateTrace;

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
}

struct CoordinatedJourney::Host {
    PreviewScene& scene;
    JourneySettings settings;
    const CoordinatedJourneySettings options;
    std::pmr::memory_resource& memory;
    NavigationConfiguration configuration;
    std::array<SceneWorld, members> worlds;
    ForceGroup group;
    std::array<ForceHost, members> hosts;
    std::array<ForceHost*, members> bound{&hosts[0], &hosts[1]};
    const bool boundGroup;
    std::uint64_t requests{}, calendars{}, executions{}, snapshots{};

    static std::array<SceneWorld, members> makeWorlds(const PreviewScene& scene,
                                                      const JourneySettings& settings) {
        const bool borrowObstacles = scene.definition().domain == SceneDomain::volume;
        return {makeSceneWorld(scene, settings, {1}, borrowObstacles),
                makeSceneWorld(scene, settings, {2}, borrowObstacles)};
    }
    static MovementState endpoint(const PreviewScene& scene, const SceneWorld& world, Vec3 local) {
        if (scene.definition().domain == SceneDomain::ground) {
            const auto position = local + scene.definition().origin;
            return {position, {}, world.contact(position, {}), 0};
        }
        return {local, {}, {}, 0};
    }
    NavigationConfiguration resolve(const PreviewScene& source,
                                    const JourneySettings& draft) const {
        const auto movement = source.definition().domain == SceneDomain::ground
                                  ? std::string_view(options.supportMovement)
                                  : std::string_view{};
        return SceneJourney::profile(draft, source.revision(), memory, movement);
    }
    Host(PreviewScene& scene,
         JourneySettings settings,
         CoordinatedJourneySettings options,
         std::pmr::memory_resource& memory)
        : scene(scene), settings(std::move(settings)), options(options), memory(memory),
          configuration(resolve(scene, this->settings)), worlds(makeWorlds(scene, this->settings)),
          group(options.separation),
          hosts{ForceHost(worlds[0],
                          worlds[0],
                          {1},
                          endpoint(scene, worlds[0], scene.definition().spawn),
                          this->settings.physics,
                          nullptr,
                          &group),
                ForceHost(worlds[1],
                          worlds[1],
                          {2},
                          endpoint(scene, worlds[1], options.secondSpawn),
                          this->settings.physics,
                          nullptr,
                          &group)},
          boundGroup(group.bind(bound)) {}

    std::array<MovementObservation, members> observed() const noexcept {
        return {hosts[0].snapshot(), hosts[1].snapshot()};
    }
    bool released() const noexcept {
        return hosts[0].canPublishScene() && hosts[1].canPublishScene();
    }
    bool compatible(const PreviewScene& source, const JourneySettings& profile) const noexcept {
        const auto domain = source.definition().domain;
        const auto geometry =
            domain == SceneDomain::ground
                ? source.ground().mesh && !profile.volume && !options.supportMovement.empty()
                : domain == SceneDomain::volume && source.volume().volume && profile.volume;
        return geometry && !profile.mixed && !profile.smoothing.enabled
               && !profile.following.enabled && (!options.rolling || options.maximumSlots)
               && boundGroup;
    }
    bool usable(const NavigationConfiguration& profile) const noexcept {
        if (profile.movements().size() != 1)
            return false;
        const auto durations = profile.movements().front().entry->choice().durations;
        return durations.size() == 1 && durations.front() <= options.population.horizon;
    }
};

struct CoordinatedJourney::Attempt final : CoordinationScheduleWorld {
    enum class StopMode {
        none,
        nominal,
        observed
    };
    Host& host;
    const PreviewScene& scene;
    const SourceRevision epoch;
    const JourneySettings& settings;
    const CoordinatedJourneySettings& options;
    std::pmr::memory_resource& memory;
    QuotaResource windowMemory;
    WorkBudget planning, physical;
    std::array<MovementState, members> goals;
    std::array<MovementObservation, members> starts;
    std::array<std::unique_ptr<MovementSequence>, members> routes;
    std::shared_ptr<const MovementModel> model;
    std::array<std::uint64_t, members> legs{};
    std::array<std::uint64_t, members> windowBase{}, windowLegs{};
    std::optional<CoordinationSchedule> schedule;
    std::unique_ptr<NavigationPlan> routePlan;
    std::unique_ptr<SearchQuery> calendarQuery;
    std::size_t routeMember{};
    std::size_t windowSlot{};
    std::pmr::vector<SearchPathStep> path;
    std::pmr::vector<std::byte> scratch;
    std::array<std::optional<MovementExecution>, members> owners;
    CoordinatedJourneyReport state{};
    double elapsed{};
    double slotDuration{};
    StopMode stopMode{};

    Attempt(Host& host, bool reverse)
        : host(host), scene(host.scene), epoch(scene.revision()), settings(host.settings),
          options(host.options), memory(host.memory),
          // Account for the window separately. Search, path and transaction
          // retain their individual quotas and borrow the same upstream.
          windowMemory(std::numeric_limits<std::size_t>::max(), memory),
          planning(settings.navigationWork), physical(settings.physicalWork),
          goals{Host::endpoint(scene,
                               host.worlds[0],
                               reverse ? scene.definition().spawn : scene.definition().goal),
                Host::endpoint(
                    scene, host.worlds[1], reverse ? options.secondSpawn : options.secondGoal)},
          starts(host.observed()), path(&windowMemory), scratch(&windowMemory) {}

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
        if (state.recovery && state.recovery->phase != JourneyRecoveryPhase::cancelled)
            state.recovery->phase = JourneyRecoveryPhase::refused;
    }

    MovementState at(std::size_t member, std::size_t progress) const noexcept {
        progress += windowBase[member];
        return progress ? routes[member]->phases()[progress - 1].candidate.request().terminal
                        : routes[member]->request().initial;
    }
    AvoidancePopulationBuild population(const std::array<MovementObservation, members>& before,
                                        WorkContext& context) {
        if (host.snapshots == std::numeric_limits<std::uint64_t>::max())
            return {NeighborStatus::numericRange, {}};
        std::array<std::optional<Aabb>, members> envelopes;
        for (std::size_t i = 0; i < members; ++i) {
            const auto center =
                Aabb::fromCorners(before[i].state.position, before[i].state.position);
            const auto envelope =
                center ? outerBodyBox(*center, host.worlds[i].physics.shape.envelope())
                       : std::nullopt;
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
            {{3, ++host.snapshots}, {4, 1}, before[0].time, before[0].time, complete},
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
        auto prepared =
            prepareMovement(*model,
                            {from, to, host.hosts[member].snapshot().body, slotDuration},
                            host.worlds[member],
                            settings.checks,
                            context.work,
                            context.memory);
        if (!settings.volume && prepared.candidate
            && prepared.candidate->program().contact != MovementContact::continuousSupport)
            return {
                MovementStatus::unsupported, MovementRefusal::capability, {}, prepared.statistics};
        return prepared;
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext& context) override {
        auto before = host.observed();
        std::array<std::optional<MovementCandidate>, members> candidates;
        for (std::size_t i = 0; i < members; ++i) {
            before[i].time = slot.begin;
            before[i].state = at(i, slot.progress[i]);
            const auto target = at(i, slot.progress[i] + slot.moves(i));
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
        if (!host.compatible(scene, settings) || !host.usable(host.configuration)) {
            fail(MovementStatus::invalidSettings);
            return;
        }
        if (!host.released() || starts[0].time != starts[1].time) {
            fail({ExecutionIssue::staleObservation});
            return;
        }
        if (scene.definition().domain == SceneDomain::ground)
            for (std::size_t i = 0; i < members; ++i)
                if (!starts[i].state.support || !goals[i].support) {
                    fail(MovementStatus::refused, MovementRefusal::support);
                    return;
                }
        const auto choice = host.configuration.movements().front().entry->choice();
        model = choice.model;
        slotDuration = choice.durations.front();
    }

    void advanceRoute() {
        const auto member = routeMember;
        if (!routePlan) {
            SearchRegistry registry;
            NavigationBuilder builder;
            const auto& observed = starts[member];
            builder.body(observed.body, host.worlds[member])
                .configuration(host.configuration)
                .search(registry);
            if (settings.volume)
                builder.volume(
                    *scene.volume().volume, settings.volume->variants, settings.volume->source);
            else
                builder.ground(*scene.ground().mesh,
                               host.worlds[member],
                               settings.generation,
                               settings.sourceLimits);
            auto built = builder.build(
                observed.state, goals[member], {5 + member, host.requests}, planning, memory);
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
        state.routeBytes[member] = report.sequence.residentBytes;
        for (const auto& phase : routes[member]->phases()) {
            const auto& request = phase.candidate.request();
            if (phase.model != model || request.duration != slotDuration
                || (!settings.volume
                    && phase.candidate.program().contact != MovementContact::continuousSupport)
                || request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{}) {
                fail(MovementStatus::unsupported, MovementRefusal::capability);
                return;
            }
        }
        ++routeMember;
    }

    void buildCalendar() {
        if (host.calendars == std::numeric_limits<std::uint64_t>::max()) {
            fail(MovementStatus::numericRange);
            return;
        }
        SearchRegistry registry;
        const auto startTime = starts[0].time;
        // A window borrows the routes. O(G) time and retained counters for G
        // bodies. Clipping each radix bounds the search independently of the
        // number of phases retained by the route preparation.
        windowBase = state.completedPhases;
        for (std::size_t i = 0; i < members; ++i) {
            const auto remaining = legs[i] - windowBase[i];
            windowLegs[i] = options.rolling ? std::min(remaining, options.maximumSlots) : remaining;
        }
        if (legs[0] == 0 && legs[1] == 0) {
            WorkContext context{planning, windowMemory};
            const std::array<std::uint64_t, members> progress{};
            const auto hold =
                check({0, startTime, startTime + slotDuration, progress, {}}, context);
            if (!hold.admissible) {
                fail(hold.status == SearchSourceStatus::workLimit ? MovementStatus::workLimit
                                                                  : MovementStatus::refused);
                return;
            }
        }
        auto built = CoordinationSchedule::build(*this,
                                                 windowLegs,
                                                 {startTime,
                                                  slotDuration,
                                                  settings.execution.timeTolerance,
                                                  members,
                                                  options.maximumSlots,
                                                  options.simultaneous,
                                                  options.rolling},
                                                 {9, ++host.calendars},
                                                 planning);
        if (!built.schedule) {
            fail(planning.exhausted() ? MovementStatus::workLimit
                                      : MovementStatus::invalidSettings);
            return;
        }
        schedule.emplace(std::move(*built.schedule));
        auto query = registry.create(
            settings.strategy, *schedule, {0}, planning, settings.searchLimits, windowMemory);
        if (!query.query) {
            fail(MovementStatus::invalidSettings);
            return;
        }
        calendarQuery = std::move(query.query);
        state.calendar = calendarQuery->report();
    }

    void advancePlanning() {
        const auto observed = host.observed();
        for (std::size_t i = 0; i < members; ++i)
            if (!force_detail::sameObservation(starts[i], observed[i])) {
                fail({ExecutionIssue::staleObservation});
                return;
            }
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
        if (state.recovery)
            state.recovery->phase = state.phase == JourneyPhase::arrived
                                        ? JourneyRecoveryPhase::arrived
                                        : JourneyRecoveryPhase::restarted;
    }

    void stop(StopMode mode) noexcept {
        for (auto& owner : owners)
            owner->requestInterruption();
        stopMode = mode;
        state.phase = JourneyPhase::stopping;
    }

    void replan(const std::array<MovementObservation, members>& observed) {
        if (!host.released() || observed[0].time != observed[1].time) {
            fail({ExecutionIssue::invalidReceipt});
            return;
        }
        if (host.requests == std::numeric_limits<std::uint64_t>::max()) {
            fail(MovementStatus::numericRange);
            return;
        }
        // Fixed G hosts and goals. Retire the old routes and calendar before
        // allocating a new frontier; the existing grants keep cumulative work.
        // Only the O(G) stop observations survive, apart from cached receipts.
        schedule.reset();
        for (auto& owner : owners)
            owner.reset();
        routes = {};
        legs = {};
        std::pmr::vector<SearchPathStep>(&windowMemory).swap(path);
        std::pmr::vector<std::byte>(&windowMemory).swap(scratch);
        routeMember = 0;
        windowSlot = 0;
        state.routes = {};
        state.calendar = {};
        state.routeBytes = {};
        state.completedPhases = {};
        if (!options.rolling)
            state.settledSlots = 0;
        stopMode = StopMode::none;
        starts = observed;
        state.recovery->stop = starts;
        state.recovery->phase = JourneyRecoveryPhase::replanning;
        state.phase = JourneyPhase::idle;
        ++host.requests;
        plan();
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
        const auto result = host.group.apply(entries, scratch, physical, snapshot, interval);
        if (result.issue != ExecutionIssue::none) {
            fail(result);
            return false;
        }
        WorkBudget reserved(members);
        WorkContext receipts{reserved, memory};
        std::optional<ExecutionProblem> failed;
        for (std::size_t i = 0; i < members; ++i) {
            const auto result = host.hosts[i].reconcile(
                commands[i]->execution(), commands[i]->sequence(), receipts);
            state.receipts[i] = result;
            const auto acknowledged = owners[i]->acknowledge(result);
            if (acknowledged.report.phase == ExecutionPhase::failed)
                failed = acknowledged.report.problem;
            else if (acknowledged.report.phase == ExecutionPhase::awaitingReceipt
                     && (stopMode == StopMode::none
                         || result.status != ExecutionReceiptStatus::unknown))
                failed = ExecutionProblem{ExecutionIssue::invalidReceipt};
        }
        if (failed)
            fail(*failed);
        return !failed;
    }
    void openSlot() {
        if (state.settledSlots == std::numeric_limits<std::size_t>::max()) {
            fail(MovementStatus::numericRange);
            return;
        }
        std::array<std::uint64_t, members> progress;
        const auto selected =
            schedule->readSlot(state.calendar, path, windowSlot, progress, physical);
        if (!selected.slot) {
            fail(selected.status == SearchSourceStatus::workLimit ? MovementStatus::workLimit
                                                                  : MovementStatus::stale);
            return;
        }
        const auto before = host.observed();
        for (std::size_t i = 0; i < members; ++i) {
            const auto start = at(i, progress[i]);
            const auto& actual = before[i].state;
            if (std::abs(before[i].time - selected.slot->begin) > settings.execution.timeTolerance
                || (actual.position - start.position).length()
                       > settings.execution.positionTolerance
                || (actual.velocity - start.velocity).length()
                       > settings.execution.velocityTolerance
                || actual.support != start.support || actual.hostState != start.hostState) {
                const ExecutionProblem problem{ExecutionIssue::deviation};
                if (settings.resumeAfterDeviation && host.released()) {
                    state.recovery = CoordinatedRecoveryInspection{
                        JourneyRecoveryPhase::replanning, problem, {}};
                    replan(before);
                } else
                    fail(problem);
                return;
            }
        }
        WorkContext context{physical, memory};
        const auto snapshot = population(before, context);
        if (!snapshot.population) {
            fail(populationStatus(snapshot.status));
            return;
        }
        if (host.executions == std::numeric_limits<std::uint64_t>::max()) {
            fail(MovementStatus::numericRange);
            return;
        }
        const auto execution = ++host.executions;
        std::array<std::optional<MovementCommand>, members> commands;
        for (std::size_t i = 0; i < members; ++i) {
            const auto& actual = before[i].state;
            const auto target = at(i, progress[i] + selected.slot->moves(i));
            const auto prepared = prepare(i, actual, target, context);
            if (!prepared.candidate) {
                fail(prepared.status, prepared.refusal);
                return;
            }
            owners[i].emplace(model,
                              *prepared.candidate,
                              host.worlds[i],
                              settings.execution,
                              SourceRevision{7 + i, execution},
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
            for (std::size_t i = 0; i < members; ++i)
                state.moving[i] = selected.slot->moves(i);
            state.phase = JourneyPhase::executing;
        }
    }
    bool deviated(const std::array<MovementObservation, members>& observed) const noexcept {
        // O(G) comparison against existing receipts, O(1) extra storage.
        // Only an observed mismatch switches to a new swept braking proof.
        for (std::size_t i = 0; i < members; ++i) {
            const auto& receipt = state.receipts[i];
            if (!receipt || !receipt->observation
                || !force_detail::sameObservation(*receipt->observation, observed[i]))
                return true;
        }
        return false;
    }
    void finishWindow() {
        const auto actual = host.observed();
        const bool arrived = state.completedPhases == legs;
        if (!host.released() || actual[0].time != actual[1].time
            || (!arrived && (!options.rolling || state.completedPhases == windowBase))) {
            fail({ExecutionIssue::invalidReceipt});
            return;
        }
        for (std::size_t i = 0; i < members; ++i) {
            const auto arrival = owners[i]->arrival();
            if (!arrival || !force_detail::sameObservation(*arrival, actual[i])) {
                fail({ExecutionIssue::invalidReceipt});
                return;
            }
        }
        ++state.settledWindows;
        if (arrived) {
            state.phase = JourneyPhase::arrived;
            if (state.recovery)
                state.recovery->phase = JourneyRecoveryPhase::arrived;
            return;
        }
        // Retire the calendar after settlement. Reuse bounded path and
        // transaction capacity and keep both routes and their grants.
        schedule.reset();
        path.clear();
        windowSlot = 0;
        starts = actual;
        state.phase = JourneyPhase::planning;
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
        const auto observed = host.observed();
        if (stopMode == StopMode::none && deviated(observed)) {
            if (settings.resumeAfterDeviation)
                state.recovery = CoordinatedRecoveryInspection{
                    JourneyRecoveryPhase::braking, {ExecutionIssue::deviation}, {}};
            stop(StopMode::observed);
        }
        std::optional<AvoidancePopulation> brakingPopulation;
        if (stopMode == StopMode::observed) {
            WorkContext context{physical, memory};
            auto snapshot = population(observed, context);
            if (!snapshot.population) {
                fail(populationStatus(snapshot.status));
                return;
            }
            brakingPopulation = std::move(snapshot.population);
        }
        const auto increment = std::min(settings.physicalStep, settings.execution.maximumStep);
        const auto end = std::min(slotDuration, elapsed + increment);
        std::array<std::optional<MovementCommand>, members> commands;
        for (std::size_t i = 0; i < members; ++i) {
            if (stopMode != StopMode::none && owners[i]->pending())
                commands[i] = owners[i]->pending();
            else {
                const auto proposed = owners[i]->propose(observed[i], increment);
                if (!proposed.command) {
                    fail(proposed.update.report.problem);
                    return;
                }
                commands[i] = proposed.command;
            }
        }
        if (!publish(commands,
                     brakingPopulation ? &*brakingPopulation : nullptr,
                     ForceGroupStep{elapsed, end}))
            return;
        elapsed = end;
        if (end != slotDuration)
            return;
        const auto stopped = stopMode != StopMode::none;
        for (const auto& owner : owners)
            if (owner->report().phase
                != (stopped ? ExecutionPhase::interrupted : ExecutionPhase::completed)) {
                fail({ExecutionIssue::invalidReceipt});
                return;
            }
        ++state.settledSlots;
        ++windowSlot;
        if (!stopped)
            for (std::size_t i = 0; i < members; ++i)
                state.completedPhases[i] += state.moving[i];
        state.moving = {};
        state.phase = stopped ? JourneyPhase::stopped : JourneyPhase::ready;
        if (stopped && state.recovery && state.recovery->phase == JourneyRecoveryPhase::braking) {
            const auto actual = host.observed();
            for (std::size_t i = 0; i < members; ++i) {
                const auto stop = owners[i]->stopped();
                if (!stop || !force_detail::sameObservation(*stop, actual[i])) {
                    fail({ExecutionIssue::invalidReceipt});
                    return;
                }
            }
            replan(actual);
        } else if (!stopped && windowSlot == path.size() - 1)
            finishWindow();
    }
};

CoordinatedJourney::CoordinatedJourney(PreviewScene& scene,
                                       JourneySettings settings,
                                       CoordinatedJourneySettings options,
                                       std::pmr::memory_resource& memory)
    : host_(std::make_unique<Host>(scene, std::move(settings), options, memory)) {}
CoordinatedJourney::~CoordinatedJourney() = default;
bool CoordinatedJourney::plan(bool reverse) {
    if (!released() || (attempt_ && attempt_->state.phase == JourneyPhase::planning))
        return false;
    if (host_->worlds[0].revision() != host_->scene.revision()
        || host_->requests == std::numeric_limits<std::uint64_t>::max()) {
        const auto status = host_->worlds[0].revision() != host_->scene.revision()
                                ? MovementStatus::stale
                                : MovementStatus::numericRange;
        startProblem_ = {ExecutionIssue::movementFailure, status};
        attempt_.reset();
        return false;
    }
    // A new explicit request retires the previous proposal before allocating its
    // workspace. Hosts and observations are kept, including monotonic versions.
    attempt_.reset();
    startProblem_ = {};
    try {
        attempt_ = std::make_unique<Attempt>(*host_, reverse);
        ++host_->requests;
        attempt_->plan();
        return true;
    } catch (const std::bad_alloc&) {
        startProblem_ = {ExecutionIssue::movementFailure, MovementStatus::allocationFailure};
    } catch (...) {
        startProblem_ = {ExecutionIssue::movementFailure, MovementStatus::callbackFailure};
    }
    attempt_.reset();
    return false;
}
void CoordinatedJourney::step() {
    if (!attempt_)
        return;
    try {
        attempt_->step();
    } catch (const std::bad_alloc&) {
        attempt_->fail(MovementStatus::allocationFailure);
    } catch (...) {
        attempt_->fail(MovementStatus::callbackFailure);
    }
}
void CoordinatedJourney::interrupt() noexcept {
    if (!attempt_)
        return;
    if (attempt_->state.recovery)
        attempt_->state.recovery->phase = JourneyRecoveryPhase::cancelled;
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
    else if (attempt_->state.phase == JourneyPhase::executing)
        attempt_->stop(attempt_->deviated(host_->observed()) ? Attempt::StopMode::observed
                                                             : Attempt::StopMode::nominal);
}
bool CoordinatedJourney::disturb(std::size_t member, Vec3 impulse) {
    if (!attempt_ || member >= members || attempt_->state.phase != JourneyPhase::executing
        || !impulse.finite() || impulse.length() > host_->settings.physics.maximumImpulseSpeed)
        return false;
    auto& body = host_->hosts[member];
    const auto observed = body.snapshot();
    const auto& owner = attempt_->owners[member];
    if (!owner || owner->pending() || observed.owner != owner->executionRevision()
        || observed.version == std::numeric_limits<std::uint64_t>::max()
        || (observed.state.support && impulse.y != 0)
        || !(observed.state.velocity + impulse).finite())
        return false;
    body.impulse(impulse);
    return true;
}
bool CoordinatedJourney::released() const noexcept {
    return host_->released();
}
EditIssue CoordinatedJourney::replaceScene(PreviewScene&& candidate, JourneySettings settings) {
    const auto current = host_->scene.revision();
    if (current.revision == std::numeric_limits<std::uint64_t>::max())
        return EditIssue::revisionExhausted;
    if (candidate.revision() != SourceRevision{current.identity, current.revision + 1}
        || host_->worlds[0].revision() != current)
        return EditIssue::buildOrDefinition;
    if (!released())
        return EditIssue::bodyState;
    if (!host_->compatible(candidate, settings)
        || candidate.definition().domain != host_->scene.definition().domain
        || candidate.definition().origin != host_->scene.definition().origin)
        return EditIssue::settings;
    try {
        auto profile = host_->resolve(candidate, settings);
        if (!host_->usable(profile))
            return EditIssue::settings;
        auto worlds = Host::makeWorlds(candidate, settings);
        const bool supported = candidate.definition().domain == SceneDomain::ground;
        std::array<std::optional<MovementSupport>, members> supports{};
        const auto observations = host_->observed();
        if (observations[0].time != observations[1].time)
            return EditIssue::bodyState;
        WorkBudget work(settings.physicalWork);
        WorkContext context{work, host_->memory};
        for (std::size_t i = 0; i < members; ++i) {
            const auto& body = observations[i];
            if (body.state.hostState != 0)
                return EditIssue::bodyState;
            if (supported) {
                if (!work.consume(worlds[i].platforms.size()))
                    return EditIssue::workLimit;
                supports[i] = worlds[i].contact(body.state.position, body.state.velocity);
                if (!supports[i])
                    return EditIssue::bodyState;
            } else if (body.state.support)
                return EditIssue::bodyState;
            const ForceMotion still{body.state.position, {}, {}, {}};
            ForceTrajectory pose(still, 0, 0);
            const auto checked = worlds[i].validateActual(body.body, pose, context);
            if (checked.status == MovementStatus::workLimit)
                return EditIssue::workLimit;
            if (checked.status == MovementStatus::refused
                && checked.refusal == MovementRefusal::collision)
                return EditIssue::collision;
            if (checked.status != MovementStatus::ready
                || checked.coverage != MovementCoverage::wholeMovement
                || checked.source != candidate.revision())
                return EditIssue::bodyState;
        }

        // Fixed-orientation rest poses. Compare the actual part pairs so empty
        // space in a compound is preserved. For P parts per body, O(P²) work
        // capped by the edit grant and O(1) scratch. Bounds are outward rounded;
        // overlap without an interior witness is refused as unresolved coverage.
        const auto first =
            Aabb::fromCorners(observations[0].state.position, observations[0].state.position);
        const auto second =
            Aabb::fromCorners(observations[1].state.position, observations[1].state.position);
        if (!first || !second)
            return EditIssue::bodyState;
        const auto parts = candidate.definition().body.parts();
        for (const auto& part : parts) {
            const auto a = outerBodyBox(*first, part);
            if (!a)
                return EditIssue::bodyState;
            for (const auto& other : parts) {
                if (!work.consume(1))
                    return EditIssue::workLimit;
                const auto b = outerBodyBox(*second, other);
                if (!b)
                    return EditIssue::bodyState;
                if (!a->overlaps(*b))
                    continue;
                const auto innerA = innerBodyBox(*first, part);
                const auto innerB = innerBodyBox(*second, other);
                return innerA && innerB && innerA->overlaps(*innerB) ? EditIssue::collision
                                                                     : EditIssue::bodyState;
            }
        }

        // One owner-thread publication. Retire borrowers before freeing the
        // old geometry. Payload moves are O(1), aside from old destruction.
        // The candidate is independently bounded; both scenes coexist until commit.
        static_assert(std::is_nothrow_move_assignable_v<PreviewScene>);
        static_assert(std::is_nothrow_move_assignable_v<SceneWorld>);
        static_assert(std::is_nothrow_move_assignable_v<JourneySettings>);
        static_assert(std::is_nothrow_move_assignable_v<NavigationConfiguration>);
        attempt_.reset();
        host_->scene = std::move(candidate);
        host_->settings = std::move(settings);
        host_->configuration = std::move(profile);
        for (std::size_t i = 0; i < members; ++i) {
            if (!supported)
                worlds[i].physics.sceneObstacles = host_->scene.definition().obstacles;
            host_->worlds[i] = std::move(worlds[i]);
            host_->hosts[i].publishedScene(supports[i], host_->settings.physics);
        }
        startProblem_ = {};
        return EditIssue::none;
    } catch (const std::bad_alloc&) {
        return EditIssue::allocation;
    } catch (const std::exception&) {
        return EditIssue::settings;
    }
}
const JourneySettings& CoordinatedJourney::settings() const noexcept {
    return host_->settings;
}
const NavigationConfiguration& CoordinatedJourney::configuration() const noexcept {
    return host_->configuration;
}
JourneyPhase CoordinatedJourney::phase() const noexcept {
    if (attempt_)
        return attempt_->state.phase;
    return startProblem_.issue == ExecutionIssue::none ? JourneyPhase::idle : JourneyPhase::failed;
}
std::array<MovementObservation, 2> CoordinatedJourney::observations() const noexcept {
    return host_->observed();
}
CoordinatedJourneyReport CoordinatedJourney::report() const noexcept {
    auto result = attempt_ ? attempt_->state : CoordinatedJourneyReport{};
    result.observations = observations();
    result.phase = phase();
    if (attempt_) {
        result.planningWork = attempt_->planning.used();
        result.physicalWork = attempt_->physical.used();
        result.peakWindowBytes = attempt_->windowMemory.peak();
    } else {
        result.execution = startProblem_;
    }
    return result;
}
const MovementSequence* CoordinatedJourney::prepared(std::size_t member) const noexcept {
    return attempt_ && member < members ? attempt_->routes[member].get() : nullptr;
}
} // namespace rgn::studio
