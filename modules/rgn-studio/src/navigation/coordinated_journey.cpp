// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "coordinated_journey.h"
#include "detail/candidate_trace.h"
#include "detail/guide_preparation.h"
#include "detail/mixed_route.h"
#include "simulation/force_group.h"
#include "simulation/movement_descriptions.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace rgn::studio {
namespace {
using namespace simulation;
using navigation_detail::CandidateTrace;
// The low identities belong to the scene, calendar and neighborhood.
// Each member owns disjoint route, execution, refinement and hold identities.
constexpr std::uint64_t memberIdentityBase = 16;
constexpr std::uint64_t memberIdentityStride = 4;
std::uint64_t routeIdentity(std::size_t member) noexcept {
    return memberIdentityBase + memberIdentityStride * static_cast<std::uint64_t>(member);
}
bool sharedClock(std::span<const MovementObservation> observed) noexcept {
    return std::ranges::all_of(
        observed, [&](const auto& body) { return body.time == observed.front().time; });
}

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
    std::pmr::vector<SceneWorld> worlds;
    ForceGroup group;
    std::pmr::vector<ForceHost> hosts;
    std::pmr::vector<ForceHost*> bound;
    bool boundGroup{};
    std::uint64_t requests{}, calendars{}, executions{}, snapshots{}, holds{};

    std::size_t memberCount() const noexcept {
        const auto limit =
            std::min(options.neighbors.maximumActors, options.separation.maximumMembers);
        constexpr auto maximumIdentities =
            (std::numeric_limits<std::uint64_t>::max() - memberIdentityBase + 1)
            / memberIdentityStride;
        if (limit < 2 || options.additionalMembers.size() > limit - 2
            || options.additionalMembers.size() > maximumIdentities - 2)
            return 0;
        return 2 + options.additionalMembers.size();
    }
    std::pmr::vector<SceneWorld> makeWorlds(const PreviewScene& scene,
                                            const JourneySettings& settings) const {
        const bool borrowObstacles = scene.definition().domain == SceneDomain::volume;
        const auto count = memberCount();
        std::pmr::vector<SceneWorld> result(&memory);
        result.reserve(count);
        for (std::size_t i = 0; i < count; ++i)
            result.push_back(makeSceneWorld(scene, settings, {i + 1}, borrowObstacles));
        return result;
    }
    CoordinationEndpoints endpoints(std::size_t member) const noexcept {
        if (!member)
            return {scene.definition().spawn, scene.definition().goal};
        return member == 1 ? CoordinationEndpoints{options.secondSpawn, options.secondGoal}
                           : options.additionalMembers[member - 2];
    }
    const std::array<MixedPort, 2>& mixedPorts(std::size_t member) const noexcept {
        if (member < options.mixedPorts.size() && options.mixedPorts[member])
            return *options.mixedPorts[member];
        return settings.mixed->ports;
    }
    static MovementState endpoint(const PreviewScene& scene, const SceneWorld& world, Vec3 local) {
        if (scene.definition().domain != SceneDomain::volume) {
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
        : scene(scene), settings(std::move(settings)), options(std::move(options)), memory(memory),
          configuration(resolve(scene, this->settings)), worlds(makeWorlds(scene, this->settings)),
          group(this->options.separation), hosts(&memory), bound(&memory) {
        // Reserve once so the group and each host retain stable addresses.
        hosts.reserve(worlds.size());
        bound.reserve(worlds.size());
        for (std::size_t i = 0; i < worlds.size(); ++i) {
            auto& world = worlds[i];
            hosts.emplace_back(world,
                               world,
                               MovementBody{i + 1},
                               endpoint(scene, world, endpoints(i).spawn),
                               this->settings.physics,
                               nullptr,
                               &group);
            bound.push_back(&hosts.back());
        }
        boundGroup = group.bind(bound);
    }

    void observe(std::span<MovementObservation> result) const noexcept {
        for (std::size_t i = 0; i < hosts.size(); ++i)
            result[i] = hosts[i].snapshot();
    }
    bool released() const noexcept {
        return std::ranges::all_of(hosts, &ForceHost::canPublishScene);
    }
    bool compatible(const PreviewScene& source, const JourneySettings& profile) const noexcept {
        const auto domain = source.definition().domain;
        const auto geometry = domain == SceneDomain::ground
                                  ? source.ground().mesh && !profile.volume && !profile.mixed
                                        && !options.supportMovement.empty()
                              : domain == SceneDomain::volume
                                  ? source.volume().volume && profile.volume && !profile.mixed
                                  : source.ground().mesh && source.volume().volume && profile.mixed
                                        && profile.volume && !options.rolling
                                        && options.subgroups.empty()
                                        && !options.maximumAutomaticSubgroups;
        const bool ports = options.mixedPorts.empty()
                           || (profile.mixed && options.mixedPorts.size() <= memberCount()
                               && std::ranges::all_of(options.mixedPorts, [](const auto& pair) {
                                      return !pair || std::ranges::all_of(*pair, &MixedPort::valid);
                                  }));
        return geometry && ports && (!profile.smoothing.enabled || profile.mixed)
               && !profile.following.enabled && (!options.rolling || options.maximumSlots)
               && boundGroup;
    }
    bool usable(const NavigationConfiguration& profile, bool mixed) const noexcept {
        if (mixed)
            return !profile.movements().empty();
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
    // One immutable search state, with at most two inputs per member
    // (hold/advance). O(G) storage reserved once under the group resource.
    // The snapshot uses the existing search byte quota.
    struct SlotInputs {
        SlotInputs(std::size_t members, std::pmr::memory_resource& memory)
            : progress(members, &memory), before(members, &memory), candidates(members, &memory) {}
        std::optional<std::uint64_t> index;
        double begin{}, end{};
        std::pmr::vector<std::uint64_t> progress;
        std::pmr::vector<MovementObservation> before;
        std::pmr::vector<std::array<std::optional<MovementCandidate>, 2>> candidates;
        std::optional<AvoidancePopulation> snapshot;

        void clear() noexcept {
            index.reset();
            snapshot.reset();
            std::ranges::fill(candidates, std::array<std::optional<MovementCandidate>, 2>{});
        }
        bool matches(const CoordinationSlot& slot) const noexcept {
            return index == slot.index && begin == slot.begin && end == slot.end
                   && std::ranges::equal(slot.progress, progress);
        }
    };
    Host& host;
    const PreviewScene& scene;
    const SourceRevision epoch;
    const JourneySettings& settings;
    const CoordinatedJourneySettings& options;
    const std::size_t members;
    const bool reverse;
    std::pmr::memory_resource& memory;
    QuotaResource windowMemory;
    WorkBudget planning, physical;
    std::pmr::vector<MovementState> goals;
    std::pmr::vector<MovementObservation> starts, observationBuffer;
    std::pmr::vector<std::unique_ptr<MovementSequence>> routes;
    // One slot's alternate sequences, including waits after early arrival.
    std::pmr::vector<std::unique_ptr<MovementSequence>> mixedHolds;
    std::pmr::vector<double> mixedDurations;
    std::shared_ptr<const MovementModel> model;
    std::pmr::vector<std::uint64_t> legs, windowBase, windowLegs, progress;
    std::optional<CoordinationSchedule> schedule;
    std::unique_ptr<NavigationPlan> routePlan;
    std::unique_ptr<SearchQuery> calendarQuery;
    SlotInputs slotInputs;
    bool reuseInputs{};
    std::size_t routeMember{};
    std::size_t windowSlot{};
    std::optional<std::size_t> heldFor;
    std::pmr::vector<SearchPathStep> path;
    std::pmr::vector<std::byte> scratch;
    std::pmr::vector<std::optional<MovementExecution>> owners;
    std::pmr::vector<std::optional<MovementCommand>> commands;
    std::pmr::vector<ForceGroupCommand> entries;
    std::pmr::vector<NeighborObservation> neighborInputs;
    std::pmr::vector<const MovementCandidate*> candidates;
    std::pmr::vector<std::optional<CandidateTrace>> traces;
    std::pmr::vector<CoordinatedPhase> phases;
    CoordinatedJourneyReport state;
    double elapsed{};
    double slotDuration{};
    StopMode stopMode{};
    std::optional<std::size_t> deferredMember;
    std::optional<ExecutionReceipt> deferredReceipt;
    bool deliverDeferred{}, interruptAfterReceipt{};
    bool mixedJunction{}, timelineSlot{};

    Attempt(Host& host, bool reverse)
        : host(host), scene(host.scene), epoch(scene.revision()), settings(host.settings),
          options(host.options), members(host.hosts.size()), reverse(reverse), memory(host.memory),
          // Account for the window separately. Search, path and transaction
          // retain their individual quotas and borrow the same upstream.
          windowMemory(std::numeric_limits<std::size_t>::max(), memory),
          planning(settings.navigationWork), physical(settings.physicalWork),
          goals(members, &memory), starts(members, &memory), observationBuffer(members, &memory),
          routes(members, &memory), mixedHolds(&memory), mixedDurations(&memory),
          legs(members, &memory), windowBase(members, &memory), windowLegs(members, &memory),
          progress(members, &memory), slotInputs(members, memory), path(&windowMemory),
          scratch(&windowMemory), owners(members, &memory), commands(members, &memory),
          entries(&memory), neighborInputs(&memory), candidates(members, &memory),
          traces(members, &memory), phases(&memory), state(&memory) {
        state.memberCount = members;
        state.routes.resize(members);
        state.completedPhases.resize(members);
        state.moving.resize(members);
        state.receipts.resize(members);
        state.routeBytes.resize(members);
        if (settings.mixed) {
            mixedHolds.resize(members);
            mixedDurations.resize(members);
        }
        entries.reserve(members);
        neighborInputs.reserve(members);
        phases.reserve(members);
        host.observe(starts);
        for (std::size_t i = 0; i < members; ++i) {
            const auto ends = host.endpoints(i);
            goals[i] = Host::endpoint(scene, host.worlds[i], reverse ? ends.spawn : ends.goal);
        }
    }

    std::span<const MovementObservation> observe() noexcept {
        host.observe(observationBuffer);
        return observationBuffer;
    }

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
        if (settings.mixed)
            return progress ? goals[member] : starts[member].state;
        progress += windowBase[member];
        return progress ? routes[member]->phases()[progress - 1].candidate.request().terminal
                        : routes[member]->request().initial;
    }
    AvoidancePopulationBuild population(std::span<const MovementObservation> before,
                                        WorkContext& context) {
        if (host.snapshots == std::numeric_limits<std::uint64_t>::max())
            return {NeighborStatus::numericRange, {}};
        neighborInputs.clear();
        for (std::size_t i = 0; i < members; ++i) {
            const auto center =
                Aabb::fromCorners(before[i].state.position, before[i].state.position);
            const auto envelope =
                center ? outerBodyBox(*center, host.worlds[i].physics.shape.envelope())
                       : std::nullopt;
            if (!envelope)
                return {NeighborStatus::numericRange, {}};
            neighborInputs.push_back({before[i], *envelope, NeighborKnowledge::linearVelocity, {}});
        }
        // The closed Studio scene has exactly these members. This finite
        // observation coverage does not extend the physical Volume domain.
        constexpr auto limit = std::numeric_limits<double>::max();
        const auto complete = Aabb::fromCorners({-limit, -limit, -limit}, {limit, limit, limit});
        const auto built =
            NeighborPopulationBuilder()
                .observations(neighborInputs)
                .build({{3, ++host.snapshots}, {4, 1}, before[0].time, before[0].time, complete},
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
    MovementBodyCheck verifySlot(const AvoidancePopulation& snapshot,
                                 std::span<const MovementObservation> before,
                                 WorkContext& context) {
        for (std::size_t i = 0; i < members; ++i)
            phases.push_back({i, before[i], *candidates[i], *traces[i], options.trackingError});
        const auto beforeSeparation = context.work.used();
        CoordinationProofWork measured;
        const auto proof =
            verifyCoordinatedPhases(snapshot, phases, options.separation, context, measured);
        phases.clear();
        for (auto& trace : traces)
            trace.reset();
        state.checkWork.separation += context.work.used() - beforeSeparation;
        auto& parts = state.checkWork.separationParts;
        parts.rootBounds += measured.rootBounds;
        parts.neighborhood += measured.neighborhood;
        parts.sweeps += measured.sweeps;
        return proof;
    }
    CoordinationSlotCheck
    checkInputs(const CoordinationSlot& slot, WorkContext& context, SlotInputs& inputs) {
        // O(G) key check, initialization and lookups per proposal. Fresh
        // preparation is lazy, at most once per successful choice in this
        // state. Neither preparation costs nor separation are included here.
        if (!inputs.matches(slot)) {
            inputs.clear();
            inputs.index = slot.index;
            inputs.begin = slot.begin;
            inputs.end = slot.end;
            std::ranges::copy(slot.progress, inputs.progress.begin());
            host.observe(inputs.before);
            for (std::size_t i = 0; i < members; ++i) {
                inputs.before[i].time = slot.begin;
                inputs.before[i].state = at(i, slot.progress[i]);
            }
        }
        for (std::size_t i = 0; i < members; ++i) {
            const auto advance = slot.moves(i);
            auto& choice = inputs.candidates[i][advance];
            if (!choice) {
                const auto target = at(i, slot.progress[i] + advance);
                const auto start = context.work.used();
                auto prepared = prepare(i, inputs.before[i].state, target, context);
                state.checkWork.preparation += context.work.used() - start;
                if (!prepared.candidate)
                    return prepared.status == MovementStatus::refused
                                   || (prepared.status == MovementStatus::unsupported
                                       && prepared.refusal == MovementRefusal::coverage)
                               ? CoordinationSlotCheck{SearchSourceStatus::ready, false}
                               : CoordinationSlotCheck{sourceStatus(prepared.status), false};
                choice = std::move(prepared.candidate);
            }
            candidates[i] = &*choice;
        }
        if (!inputs.snapshot) {
            const auto beforeSnapshot = context.work.used();
            auto snapshot = population(inputs.before, context);
            state.checkWork.snapshot += context.work.used() - beforeSnapshot;
            if (!snapshot.population)
                return {sourceStatus(populationStatus(snapshot.status)), false};
            inputs.snapshot = std::move(snapshot.population);
        }
        for (std::size_t i = 0; i < members; ++i)
            traces[i].emplace(*model, *candidates[i], context);
        const auto proof = verifySlot(*inputs.snapshot, inputs.before, context);
        if (proof.status == MovementStatus::unsupported
            && proof.refusal == MovementRefusal::coverage)
            return {SearchSourceStatus::ready,
                    false}; // Complete population; this slot was not proved.
        return {sourceStatus(proof.status), proof.status == MovementStatus::ready};
    }
    std::optional<std::size_t> mixedTiming(const CoordinationSlot& slot, WorkBudget& work) const {
        if (const auto mover = slot.movingMember())
            return mover;
        if (slot.holds() || slot.index != 0 || !work.consume(members))
            return {};
        // The terminal joint slot lasts as long as its longest route.
        // Finding the horizon takes O(G) work and O(1) extra memory.
        std::optional<std::size_t> timing;
        for (std::size_t member = 0; member < members; ++member) {
            if (!slot.moves(member))
                continue;
            if (!timing || mixedDurations[member] > mixedDurations[*timing])
                timing = member;
        }
        return timing;
    }
    std::unique_ptr<MovementSequence>& mixedSequence(std::size_t member) noexcept {
        return mixedHolds[member] ? mixedHolds[member] : routes[member];
    }
    bool mixedGridAligned(std::size_t timingMember, WorkBudget& work) {
        // The existing equal-grid path tolerates world-clock rounding.
        // O(G*P) comparisons for G bodies with up to P phases, O(1) scratch.
        const auto grid = routes[timingMember]->phases();
        for (std::size_t member = 0; member < members; ++member) {
            const auto phases = mixedSequence(member)->phases();
            if (phases.size() != grid.size() || !work.consume(phases.size()))
                return false;
            if (!std::ranges::equal(phases, grid, [](const auto& a, const auto& b) {
                    return a.begin == b.begin && a.end == b.end
                           && a.candidate.request().duration == b.candidate.request().duration;
                }))
                return false;
        }
        return true;
    }

    ExecutionProblem verifyMixedSlot(std::size_t timingMember,
                                     std::span<MovementObservation> before,
                                     double startTime,
                                     WorkContext& context) {
        // P actual phase intervals share O(G) forecast scratch for G members.
        // Sweep, contact and neighbor costs are charged by their own proofs.
        const auto grid = routes[timingMember]->phases();
        for (std::size_t index = 0; index < grid.size(); ++index) {
            if (!context.work.consume(members))
                return {ExecutionIssue::movementFailure, MovementStatus::workLimit};
            const auto& timing = grid[index];
            const auto time = startTime + timing.begin;
            const auto end = startTime + timing.end;
            if (!(end > time)
                || std::abs((end - time) - timing.candidate.request().duration)
                       > settings.execution.timeTolerance)
                return {ExecutionIssue::movementFailure, MovementStatus::numericRange};
            for (std::size_t member = 0; member < members; ++member) {
                const auto& phase = mixedSequence(member)->phases()[index];
                before[member].state = phase.candidate.request().initial;
                before[member].time = time;
                candidates[member] = &phase.candidate;
            }
            const auto work = context.work.used();
            const auto snapshot = population(before, context);
            state.checkWork.snapshot += context.work.used() - work;
            if (!snapshot.population)
                return {ExecutionIssue::movementFailure, populationStatus(snapshot.status)};
            for (std::size_t member = 0; member < members; ++member)
                traces[member].emplace(
                    *mixedSequence(member)->phases()[index].model, *candidates[member], context);
            const auto proof = verifySlot(*snapshot.population, before, context);
            if (proof.status != MovementStatus::ready)
                return {ExecutionIssue::movementFailure, proof.status, proof.refusal};
        }
        return {};
    }
    ExecutionProblem verifyMixedTimeline(std::span<MovementObservation> before,
                                         double startTime,
                                         double horizon,
                                         WorkContext& context) {
        // One cursor and view per body. For G bodies and B distinct
        // boundaries this visits O(G*B) entries with O(G) scratch.
        // Sampling and swept separation are charged by their own calls.
        std::pmr::vector<std::size_t> cursor(members, &context.memory);
        std::pmr::vector<CoordinatedTrace> windows(&context.memory);
        std::pmr::vector<CandidateTrace> paths(&context.memory);
        windows.reserve(members);
        paths.reserve(members);
        double elapsed = 0;
        while (elapsed < horizon) {
            if (!context.work.consume(members))
                return {ExecutionIssue::movementFailure, MovementStatus::workLimit};
            auto end = horizon;
            for (std::size_t member = 0; member < members; ++member) {
                const auto phases = mixedSequence(member)->phases();
                if (phases[cursor[member]].end == elapsed)
                    ++cursor[member];
                if (cursor[member] == phases.size())
                    return {ExecutionIssue::movementFailure, MovementStatus::numericRange};
                end = std::min(end, phases[cursor[member]].end);
            }
            const auto time = startTime + elapsed;
            const auto duration = end - elapsed;
            if (!(duration > 0) || !std::isfinite(time) || (startTime + end) - time != duration)
                return {ExecutionIssue::movementFailure,
                        MovementStatus::unsupported,
                        MovementRefusal::duration};
            windows.clear();
            paths.clear();
            for (std::size_t member = 0; member < members; ++member) {
                const auto& phase = mixedSequence(member)->phases()[cursor[member]];
                const auto begin = elapsed - phase.begin;
                const auto stop = end - phase.begin;
                if (begin < 0 || stop - begin != duration
                    || stop > phase.candidate.request().duration)
                    return {ExecutionIssue::movementFailure,
                            MovementStatus::unsupported,
                            MovementRefusal::duration};
                auto& trace =
                    paths.emplace_back(*phase.model, phase.candidate, context, begin, stop);
                before[member].time = time;
                before[member].state = phase.candidate.request().initial;
                if (begin != 0) {
                    const auto sample = trace.sample(0);
                    if (sample.status != MovementStatus::ready)
                        return {ExecutionIssue::movementFailure, sample.status};
                    before[member].state = {sample.sample.position,
                                            sample.sample.velocity,
                                            sample.sample.contact ? sample.sample.contact->support
                                                                  : std::nullopt,
                                            sample.sample.hostState};
                }
                windows.push_back({member, before[member], trace, options.trackingError});
            }
            const auto work = context.work.used();
            const auto snapshot = population(before, context);
            state.checkWork.snapshot += context.work.used() - work;
            if (!snapshot.population)
                return {ExecutionIssue::movementFailure, populationStatus(snapshot.status)};
            const auto beforeSweep = context.work.used();
            const auto proof =
                verifyCoordinatedTraces(*snapshot.population, windows, options.separation, context);
            state.checkWork.separation += context.work.used() - beforeSweep;
            if (proof.status != MovementStatus::ready)
                return {ExecutionIssue::movementFailure, proof.status, proof.refusal};
            elapsed = end;
        }
        return {};
    }
    CoordinationSlotCheck checkMixedSlot(const CoordinationSlot& slot, WorkContext& context) {
        const auto timing = mixedTiming(slot, context.work);
        if (!timing)
            return {context.work.exhausted() ? SearchSourceStatus::workLimit
                                             : SearchSourceStatus::ready,
                    false};
        const auto begin = mixedSlotStart(slot.progress, context.work);
        if (!begin)
            return {context.work.exhausted() ? SearchSourceStatus::workLimit
                                             : SearchSourceStatus::numericRange,
                    false};
        auto& before = slotInputs.before;
        std::ranges::copy(starts, before.begin());
        for (std::size_t member = 0; member < members; ++member)
            before[member].state = at(member, slot.progress[member]);
        auto problem = prepareMixedHolds(slot, *timing, before, context);
        if (problem.issue == ExecutionIssue::none) {
            const bool aligned = slot.movingMember() || mixedGridAligned(*timing, context.work);
            if (context.work.exhausted())
                return {SearchSourceStatus::workLimit, false};
            problem = aligned
                          ? verifyMixedSlot(*timing, before, *begin, context)
                          : verifyMixedTimeline(before, *begin, mixedDurations[*timing], context);
        }
        if (problem.movement == MovementStatus::refused
            || (problem.movement == MovementStatus::unsupported
                && (problem.refusal == MovementRefusal::coverage
                    || (!slot.movingMember() && problem.refusal == MovementRefusal::duration))))
            return {SearchSourceStatus::ready, false};
        return {sourceStatus(problem.movement), problem.issue == ExecutionIssue::none};
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext& context) override {
        if (settings.mixed)
            return checkMixedSlot(slot, context);
        if (reuseInputs) {
            if (!context.work.consume(members))
                return {SearchSourceStatus::workLimit, false};
            return checkInputs(slot, context, slotInputs);
        }
        struct Reset {
            SlotInputs& inputs;
            ~Reset() {
                inputs.clear();
            }
        };
        const Reset reset{slotInputs};
        return checkInputs(slot, context, slotInputs);
    }

    SearchReport advanceCalendar() {
        if (!options.reuseSlotInputs)
            return calendarQuery->advance(settings.searchExpansionsPerTick);
        // The search is synchronous on the Studio owner thread. The model,
        // hosts, routes and physical world stay fixed during this call; the
        // schedule checks scene revision around every callback. The snapshot
        // is released while its search allocator is still alive, even on failure.
        struct Reset {
            SlotInputs& inputs;
            bool& active;
            ~Reset() {
                active = false;
                inputs.clear();
            }
        };
        reuseInputs = true;
        const Reset reset{slotInputs, reuseInputs};
        return calendarQuery->advance(settings.searchExpansionsPerTick);
    }

    void plan() {
        if (state.phase != JourneyPhase::idle || !coherent())
            return;
        state.phase = JourneyPhase::planning;
        if (!host.compatible(scene, settings)
            || !host.usable(host.configuration, bool(settings.mixed))) {
            fail(MovementStatus::invalidSettings);
            return;
        }
        if (!host.released() || !sharedClock(starts)) {
            fail({ExecutionIssue::staleObservation});
            return;
        }
        if (settings.mixed) {
            for (std::size_t member = 0; member < members; ++member)
                if (starts[member].state != goals[member]
                    && (!starts[member].state.support || !goals[member].support)) {
                    fail(MovementStatus::refused, MovementRefusal::support);
                    return;
                }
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
        if (settings.mixed && starts[member].state == goals[member]) {
            ++routeMember;
            return;
        }
        if (!routePlan) {
            SearchRegistry registry;
            NavigationBuilder builder;
            const auto& observed = starts[member];
            builder.body(observed.body, host.worlds[member])
                .configuration(host.configuration)
                .search(registry);
            if (settings.volume && !settings.mixed)
                builder.volume(
                    *scene.volume().volume, settings.volume->variants, settings.volume->source);
            else if (!settings.mixed)
                builder.ground(*scene.ground().mesh,
                               host.worlds[member],
                               settings.generation,
                               settings.sourceLimits);
            const SourceRevision routeRevision{routeIdentity(member), host.requests};
            WorkContext context{planning, memory};
            bool routeReverse = reverse;
            if (settings.mixed && observed.state.support != goals[member].support) {
                const auto& world = host.worlds[member];
                if (!planning.consume(world.platforms.size())
                    || !planning.consume(world.platforms.size())) {
                    fail(MovementStatus::workLimit);
                    return;
                }
                const auto origin = scene.definition().origin;
                const auto& ports = host.mixedPorts(member);
                const auto first = world.contact(origin + ports.front().supported, {});
                const auto last = world.contact(origin + ports.back().supported, {});
                if (first != last && observed.state.support == last
                    && goals[member].support == first)
                    routeReverse = true;
                else if (first != last && observed.state.support == first
                         && goals[member].support == last)
                    routeReverse = false;
            }
            auto built =
                settings.mixed
                    ? navigation_detail::planMixedRoute(builder,
                                                        scene,
                                                        settings,
                                                        host.worlds[member],
                                                        host.configuration,
                                                        {observed.body,
                                                         observed.state,
                                                         goals[member],
                                                         routeReverse,
                                                         routeRevision,
                                                         host.mixedPorts(member)},
                                                        context)
                    : builder.build(observed.state, goals[member], routeRevision, planning, memory);
            if (!built.plan) {
                fail(built.problem.movement != MovementStatus::ready ? built.problem.movement
                     : planning.exhausted()                          ? MovementStatus::workLimit
                     : built.problem.source == SearchSourceStatus::missingData
                         ? MovementStatus::missingData
                         : MovementStatus::invalidInput,
                     built.problem.refusal);
                return;
            }
            routePlan = std::move(built.plan);
            state.routes[member] = routePlan->report().search;
            return;
        }
        auto report = routePlan->advance(settings.searchExpansionsPerTick);
        state.routes[member] = report.search;
        if (report.phase == NavigationPhase::planning)
            return;
        if (report.phase == NavigationPhase::ready && settings.smoothing.enabled) {
            state.smoothing =
                navigation_detail::smoothGuide(*routePlan,
                                               host.configuration,
                                               settings,
                                               {routeIdentity(member), host.requests},
                                               {routeIdentity(member) + 2, host.requests},
                                               planning);
            state.checkWork.preparation += state.smoothing->work;
            if (!state.smoothing->committed
                || state.smoothing->problem.issue != NavigationIssue::none) {
                const auto& smoothed = state.smoothing->report;
                fail(smoothed.status == MovementStatus::ready ? MovementStatus::invalidInput
                                                              : smoothed.status,
                     smoothed.refusal);
                return;
            }
            report = routePlan->report();
        }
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
        if (settings.mixed) {
            const auto& route = *routes[member];
            if (!planning.consume(route.phases().size())) {
                fail(MovementStatus::workLimit);
                return;
            }
            for (const auto& phase : route.phases()) {
                const auto& program = phase.candidate.program();
                if (phase.candidate.request().duration > options.population.horizon
                    || program.contact == MovementContact::takeoffAndLanding
                    || program.initialVelocityChange != Vec3{}
                    || program.terminalVelocityChange != Vec3{}) {
                    fail(MovementStatus::unsupported, MovementRefusal::capability);
                    return;
                }
            }
            mixedDurations[member] = route.duration();
            ++routeMember;
            return;
        }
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

    std::optional<double> mixedSlotStart(std::span<const std::uint64_t> completed,
                                         WorkBudget& work) const noexcept {
        if (!work.consume(members))
            return {};
        // A joint slot is terminal. Every other completed slot had one mover.
        // The completed set determines start time in O(G) and O(1) scratch.
        double time = starts.front().time;
        for (std::size_t member = 0; member < members; ++member)
            if (completed[member])
                time += mixedDurations[member];
        return std::isfinite(time) ? std::optional(time) : std::nullopt;
    }

    ExecutionProblem prepareMixedHolds(const CoordinationSlot& slot,
                                       std::size_t timing,
                                       std::span<const MovementObservation> before,
                                       WorkContext& context) {
        if (!context.work.consume(members))
            return {ExecutionIssue::movementFailure, MovementStatus::workLimit};
        // One possible joint set, keyed after all single-member selections.
        const auto selection = slot.movingMember().value_or(members);
        bool cached = heldFor == selection;
        for (std::size_t member = 0; cached && member < members; ++member)
            if (!slot.moves(member))
                cached = mixedHolds[member]
                         && mixedHolds[member]->request().initial == before[member].state;
        if (cached)
            return {};
        heldFor.reset();
        for (auto& hold : mixedHolds)
            hold.reset();
        if (host.holds == std::numeric_limits<std::uint64_t>::max())
            return {ExecutionIssue::movementFailure, MovementStatus::numericRange};
        const auto revision = ++host.holds;
        const auto grid = routes[timing]->phases();
        const auto horizon = mixedDurations[timing];
        // Retain one slot's waits and extended guides. Reuse a bounded
        // descriptor buffer for each body, independent of search state count.
        // For P phases per guide and G bodies: O(P) descriptor scratch and
        // O(G*P) retained phases. Each preparation and sweep is charged apart.
        QuotaResource descriptors(settings.sequenceLimits.maximumScratchBytes, context.memory);
        std::pmr::vector<MovementPhase> holds(&descriptors);
        const auto choices = host.configuration.movements();
        for (std::size_t member = 0; member < members; ++member) {
            const bool moving = slot.moves(member);
            const auto duration = moving ? mixedDurations[member] : 0.;
            if (duration == horizon)
                continue;
            const auto prefix =
                moving ? routes[member]->phases() : std::span<const PreparedMovementPhase>{};
            if (!context.work.consume(prefix.size()) || !context.work.consume(grid.size()))
                return {ExecutionIssue::movementFailure, MovementStatus::workLimit};
            const auto& observed = before[member];
            const auto terminal = moving ? routes[member]->request().terminal : observed.state;
            const auto key =
                terminal.support ? demonstration::keys::walk : demonstration::keys::flight;
            const auto selected = std::ranges::find_if(
                choices, [key](const auto& entry) { return entry.entry->key() == key; });
            if (selected == choices.end())
                return {ExecutionIssue::movementFailure, MovementStatus::invalidSettings};
            const auto hold = selected->entry->choice().model;
            holds.clear();
            try {
                for (const auto& phase : prefix)
                    holds.push_back({phase.model,
                                     {},
                                     phase.candidate.request().duration,
                                     phase.candidate.request().terminal});
                for (const auto& phase : grid)
                    if (phase.end > duration)
                        holds.push_back({hold,
                                         {},
                                         duration <= phase.begin
                                             ? phase.candidate.request().duration
                                             : phase.end - duration});
            } catch (const std::bad_alloc&) {
                return {ExecutionIssue::movementFailure,
                        descriptors.exhausted() ? MovementStatus::memoryLimit
                                                : MovementStatus::allocationFailure};
            }
            auto prepared = MovementSequenceBuilder()
                                .phases(holds)
                                .checks(settings.checks)
                                .limits(settings.sequenceLimits)
                                .prepare({observed.state, terminal, observed.body},
                                         host.worlds[member],
                                         nullptr,
                                         {routeIdentity(member) + 3, revision},
                                         context.work,
                                         memory);
            state.checkWork.preparation += prepared.statistics.work;
            if (!prepared.sequence)
                return {ExecutionIssue::movementFailure, prepared.status, prepared.refusal};
            if (prepared.sequence->duration() != horizon)
                return {ExecutionIssue::movementFailure,
                        MovementStatus::unsupported,
                        MovementRefusal::duration};
            if (!legs[member])
                state.routeBytes[member] = prepared.statistics.residentBytes;
            mixedHolds[member] = std::move(prepared.sequence);
        }
        heldFor = selection;
        return {};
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
            windowLegs[i] = settings.mixed    ? std::uint64_t(remaining != 0)
                            : options.rolling ? std::min(remaining, options.maximumSlots)
                                              : remaining;
        }
        if (std::ranges::all_of(legs, [](auto count) { return count == 0; })) {
            if (settings.mixed) {
                state.phase = JourneyPhase::arrived;
                return;
            }
            WorkContext context{planning, windowMemory};
            std::ranges::fill(progress, 0);
            const auto hold =
                check({0, startTime, startTime + slotDuration, progress, {}}, context);
            if (!hold.admissible) {
                fail(hold.status == SearchSourceStatus::workLimit ? MovementStatus::workLimit
                                                                  : MovementStatus::refused);
                return;
            }
        }
        auto built =
            CoordinationSchedule::build(*this,
                                        windowLegs,
                                        // Mixed states count ordered itineraries.
                                        // Their physical clock is decoded by mixedSlotStart.
                                        {settings.mixed ? 0. : startTime,
                                         settings.mixed ? 1. : slotDuration,
                                         settings.execution.timeTolerance,
                                         members,
                                         options.maximumSlots,
                                         options.simultaneous,
                                         options.rolling,
                                         options.subgroups,
                                         options.maximumAutomaticSubgroups},
                                        {9, ++host.calendars},
                                        planning);
        if (!built.schedule) {
            switch (built.status) {
                case SearchSourceStatus::numericRange:
                    fail(MovementStatus::numericRange);
                    break;
                case SearchSourceStatus::workLimit:
                    fail(MovementStatus::workLimit);
                    break;
                case SearchSourceStatus::stale:
                    fail(MovementStatus::stale);
                    break;
                default:
                    fail(MovementStatus::invalidSettings);
                    break;
            }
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
        const auto observed = observe();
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
        state.calendar = advanceCalendar();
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
        deferredMember.reset();
        for (auto& owner : owners)
            owner->requestInterruption();
        stopMode = mode;
        state.phase = JourneyPhase::stopping;
    }

    void replan(std::span<const MovementObservation> observed) {
        if (!host.released() || !sharedClock(observed)) {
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
        for (auto& route : routes)
            route.reset();
        for (auto& hold : mixedHolds)
            hold.reset();
        heldFor.reset();
        std::ranges::fill(mixedDurations, 0.);
        std::ranges::fill(legs, 0);
        std::pmr::vector<SearchPathStep>(&windowMemory).swap(path);
        std::pmr::vector<std::byte>(&windowMemory).swap(scratch);
        routeMember = 0;
        windowSlot = 0;
        std::ranges::fill(state.routes, SearchReport{});
        state.smoothing.reset();
        state.calendar = {};
        std::ranges::fill(state.routeBytes, 0);
        std::ranges::fill(state.completedPhases, 0);
        if (!options.rolling)
            state.settledSlots = 0;
        stopMode = StopMode::none;
        std::ranges::copy(observed, starts.begin());
        state.recovery->stop.emplace(observed.begin(), observed.end(), &memory);
        state.recovery->phase = JourneyRecoveryPhase::replanning;
        state.phase = JourneyPhase::idle;
        ++host.requests;
        plan();
    }

    bool publish(const AvoidancePopulation* snapshot, std::optional<ForceGroupStep> interval) {
        // Reserve the reads before effect. The cached host receipts remain
        // available even if owner-side validation later consumes its last credit.
        if (!physical.consume(members)) {
            fail(MovementStatus::workLimit);
            return false;
        }
        for (std::size_t i = 0; i < members; ++i)
            entries.push_back({*commands[i], i, options.trackingError});
        const auto result = timelineSlot
                                ? host.group.applyTimeline(entries, scratch, physical, snapshot)
                                : host.group.apply(entries, scratch, physical, snapshot, interval);
        entries.clear();
        if (result.issue != ExecutionIssue::none) {
            fail(result);
            return false;
        }
        WorkBudget reserved(members);
        WorkContext receipts{reserved, memory};
        std::optional<ExecutionProblem> failed;
        for (std::size_t i = 0; i < members; ++i) {
            if (timelineSlot && snapshot && commands[i]->kind() == MovementCommandKind::advance)
                continue; // An incumbent witnessed the junction with its existing receipt.
            auto result = host.hosts[i].reconcile(
                commands[i]->execution(), commands[i]->sequence(), receipts);
            const bool withheld =
                deferredMember == i && result.status == ExecutionReceiptStatus::applied;
            if (withheld) {
                deferredReceipt = result;
                result = {result.execution, result.sequence, ExecutionReceiptStatus::unknown};
            }
            state.receipts[i] = result;
            const auto acknowledged = owners[i]->acknowledge(result);
            if (acknowledged.report.phase == ExecutionPhase::failed)
                failed = acknowledged.report.problem;
            else if (acknowledged.report.phase == ExecutionPhase::awaitingReceipt && !withheld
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
        const auto selected =
            schedule->readSlot(state.calendar, path, windowSlot, progress, physical);
        if (!selected.slot) {
            fail(selected.status == SearchSourceStatus::workLimit ? MovementStatus::workLimit
                                                                  : MovementStatus::stale);
            return;
        }
        const auto before = observe();
        const auto timing = settings.mixed ? mixedTiming(*selected.slot, physical) : std::nullopt;
        const auto begin = settings.mixed ? mixedSlotStart(progress, physical)
                                          : std::optional(selected.slot->begin);
        if (!begin || (settings.mixed && !timing)) {
            fail(physical.exhausted() ? MovementStatus::workLimit : MovementStatus::numericRange);
            return;
        }
        bool mixedProofChanged = false;
        for (std::size_t i = 0; i < members; ++i) {
            const auto start = at(i, progress[i]);
            const auto& actual = before[i].state;
            mixedProofChanged |= settings.mixed && (actual != start || before[i].time != *begin);
            if ((timing && selected.slot->moves(i) && actual != start)
                || std::abs(before[i].time - *begin) > settings.execution.timeTolerance
                || (actual.position - start.position).length()
                       > settings.execution.positionTolerance
                || (actual.velocity - start.velocity).length()
                       > settings.execution.velocityTolerance
                || actual.support != start.support || actual.hostState != start.hostState) {
                const ExecutionProblem problem{ExecutionIssue::deviation};
                if (settings.resumeAfterDeviation && host.released()) {
                    state.recovery =
                        CoordinatedRecoveryReport{JourneyRecoveryPhase::replanning, problem, {}};
                    replan(before);
                } else
                    fail(problem);
                return;
            }
        }
        WorkContext context{physical, memory};
        timelineSlot = false;
        if (timing) {
            const auto prepared = prepareMixedHolds(*selected.slot, *timing, before, context);
            if (prepared.issue != ExecutionIssue::none) {
                fail(prepared);
                return;
            }
            timelineSlot = !selected.slot->movingMember() && !mixedGridAligned(*timing, physical);
            if (physical.exhausted()) {
                fail(MovementStatus::workLimit);
                return;
            }
            if (mixedProofChanged) {
                auto& forecast = slotInputs.before;
                std::ranges::copy(before, forecast.begin());
                const auto proof =
                    timelineSlot
                        ? verifyMixedTimeline(
                              forecast, before.front().time, mixedDurations[*timing], context)
                        : verifyMixedSlot(*timing, forecast, before.front().time, context);
                if (proof.issue != ExecutionIssue::none) {
                    fail(proof);
                    return;
                }
            }
        }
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
        for (std::size_t i = 0; i < members; ++i) {
            const SourceRevision grant{routeIdentity(i) + 1, execution};
            if (timing) {
                auto sequence = std::move(mixedSequence(i));
                // The admitted guide replaces its shorter prefix at once.
                if (selected.slot->moves(i))
                    routes[i].reset();
                owners[i].emplace(std::move(sequence),
                                  host.worlds[i],
                                  nullptr,
                                  settings.execution,
                                  settings.checks,
                                  grant,
                                  physical,
                                  memory);
            } else {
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
                                  grant,
                                  physical,
                                  memory);
            }
        }
        if (timing)
            heldFor.reset();
        if (proposeCommands(before, settings.physicalStep) && publish(&*snapshot.population, {})) {
            elapsed = 0;
            for (std::size_t i = 0; i < members; ++i)
                state.moving[i] = selected.slot->moves(i);
            state.phase = JourneyPhase::executing;
        }
    }
    bool proposeCommands(std::span<const MovementObservation> observed,
                         double increment,
                         bool junction = false) {
        for (std::size_t i = 0; i < members; ++i) {
            if (timelineSlot && junction && !commands[i]->phaseFinal())
                continue;
            if (stopMode != StopMode::none && owners[i]->pending())
                commands[i] = owners[i]->pending();
            else {
                const auto proposed = owners[i]->propose(observed[i], increment);
                if (!proposed.command) {
                    fail(proposed.update.report.problem);
                    return false;
                }
                commands[i] = proposed.command;
            }
        }
        return true;
    }

    void openMixedJunction(std::span<const MovementObservation> observed) {
        WorkContext context{physical, memory};
        const auto snapshot = population(observed, context);
        if (!snapshot.population) {
            fail(populationStatus(snapshot.status));
            return;
        }
        if (proposeCommands(observed, settings.physicalStep, true)
            && publish(&*snapshot.population, {})) {
            elapsed = 0;
            mixedJunction = false;
        }
    }
    bool deviated(std::span<const MovementObservation> observed) const noexcept {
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
        const auto actual = observe();
        const bool arrived = state.completedPhases == legs;
        if (!confirmedArrivals(actual)
            || (!arrived && (!options.rolling || state.completedPhases == windowBase))) {
            fail({ExecutionIssue::invalidReceipt});
            return;
        }
        ++state.settledWindows;
        if (arrived) {
            state.phase = JourneyPhase::arrived;
            if (state.recovery)
                state.recovery->phase = JourneyRecoveryPhase::arrived;
            return;
        }
        // Retire the calendar after settlement. Reuse bounded path and
        // transaction capacity and keep the routes and their grants.
        schedule.reset();
        path.clear();
        windowSlot = 0;
        std::ranges::copy(actual, starts.begin());
        state.phase = JourneyPhase::planning;
    }

    bool confirmedArrivals(std::span<const MovementObservation> actual) const noexcept {
        if (!host.released() || !sharedClock(actual))
            return false;
        for (std::size_t i = 0; i < members; ++i) {
            const auto arrival = owners[i]->arrival();
            if (!arrival || !force_detail::sameObservation(*arrival, actual[i]))
                return false;
        }
        return true;
    }

    void step() {
        if (state.phase != JourneyPhase::planning && state.phase != JourneyPhase::ready
            && state.phase != JourneyPhase::executing && state.phase != JourneyPhase::stopping)
            return;
        if (!coherent())
            return;
        if (deferredReceipt) {
            if (deliverDeferred) {
                const auto member = *deferredMember;
                const auto result = owners[member]->acknowledge(*deferredReceipt);
                state.receipts[member] = *deferredReceipt;
                deferredReceipt.reset();
                deferredMember.reset();
                deliverDeferred = false;
                if (result.report.phase == ExecutionPhase::failed
                    || result.report.phase == ExecutionPhase::awaitingReceipt)
                    fail(result.report.problem);
                else if (commands[member]->kind() == MovementCommandKind::advance
                         || commands[member]->kind() == MovementCommandKind::interrupt)
                    settleSlot();
            }
            return;
        }
        if (state.phase == JourneyPhase::planning) {
            advancePlanning();
            return;
        }
        if (state.phase == JourneyPhase::ready) {
            openSlot();
            return;
        }
        const auto observed = observe();
        if (stopMode == StopMode::none && deviated(observed)) {
            if (settings.mixed) {
                fail({ExecutionIssue::deviation});
                return;
            }
            if (settings.resumeAfterDeviation)
                state.recovery = CoordinatedRecoveryReport{
                    JourneyRecoveryPhase::braking, {ExecutionIssue::deviation}, {}};
            stop(StopMode::observed);
        }
        if (mixedJunction) {
            openMixedJunction(observed);
            return;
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
        auto increment = std::min(settings.physicalStep, settings.execution.maximumStep);
        if (timelineSlot) {
            // O(G) scan over existing commands, no phase copies. The earliest
            // local boundary caps the physical step for every member. Choose
            // a representable world endpoint and check that each local
            // clock can advance by that same exact increment.
            if (!physical.consume(members)) {
                fail(MovementStatus::workLimit);
                return;
            }
            for (const auto& command : commands)
                increment =
                    std::min(increment, command->candidate().request().duration - command->end());
            const auto time = observed.front().time;
            const auto next = body_detail::sumBounds(time, increment).lo;
            const auto applied = body_detail::sumBounds(next, -time);
            if (!std::isfinite(next) || !(applied.lo > 0) || applied.lo != applied.hi) {
                fail(MovementStatus::numericRange);
                return;
            }
            increment = applied.lo;
            for (const auto& command : commands) {
                const auto local = command->end();
                const auto deadline = body_detail::sumBounds(local, increment);
                if (deadline.lo != deadline.hi
                    || deadline.hi > command->candidate().request().duration) {
                    fail(MovementStatus::numericRange);
                    return;
                }
            }
        }
        if (!proposeCommands(observed, increment))
            return;
        const auto interval =
            settings.mixed ? ForceGroupStep{commands.front()->begin(), commands.front()->end()}
                           : ForceGroupStep{elapsed, std::min(slotDuration, elapsed + increment)};
        if (!publish(brakingPopulation ? &*brakingPopulation : nullptr, interval))
            return;
        elapsed = interval.end;
        if (!deferredReceipt)
            settleSlot();
    }

    void settleSlot() {
        if (settings.mixed) {
            // The next junction opens only after every previous receipt is
            // settled. Appended holds do not count as itinerary phases.
            for (std::size_t member = 0; member < members; ++member) {
                if (!commands[member]->phaseFinal())
                    continue;
                if (state.moving[member] && state.completedPhases[member] < legs[member])
                    ++state.completedPhases[member];
                mixedJunction |= !commands[member]->final();
            }
            if (mixedJunction || !commands.front()->final())
                return;
        } else if (elapsed != slotDuration)
            return;
        const auto stopped = stopMode != StopMode::none;
        const bool stopAtEnd = settings.mixed && state.phase == JourneyPhase::stopping;
        for (const auto& owner : owners)
            if (owner->report().phase
                != (stopped ? ExecutionPhase::interrupted : ExecutionPhase::completed)) {
                fail({ExecutionIssue::invalidReceipt});
                return;
            }
        ++state.settledSlots;
        ++windowSlot;
        if (!stopped && !settings.mixed)
            for (std::size_t i = 0; i < members; ++i)
                state.completedPhases[i] += state.moving[i];
        std::ranges::fill(state.moving, 0);
        state.phase = stopped ? JourneyPhase::stopped : JourneyPhase::ready;
        if (stopped && state.recovery && state.recovery->phase == JourneyRecoveryPhase::braking) {
            const auto actual = observe();
            for (std::size_t i = 0; i < members; ++i) {
                const auto stop = owners[i]->stopped();
                if (!stop || !force_detail::sameObservation(*stop, actual[i])) {
                    fail({ExecutionIssue::invalidReceipt});
                    return;
                }
            }
            replan(actual);
        } else if (!stopped) {
            if (windowSlot == path.size() - 1)
                finishWindow();
            else if (settings.mixed && !confirmedArrivals(observe()))
                fail({ExecutionIssue::invalidReceipt});
            if (stopAtEnd
                && (state.phase == JourneyPhase::ready || state.phase == JourneyPhase::arrived))
                state.phase = JourneyPhase::stopped;
        }
    }
};

CoordinatedJourney::CoordinatedJourney(PreviewScene& scene,
                                       JourneySettings settings,
                                       CoordinatedJourneySettings options,
                                       std::pmr::memory_resource& memory)
    : host_(std::make_unique<Host>(scene, std::move(settings), std::move(options), memory)) {}
CoordinatedJourney::~CoordinatedJourney() = default;
bool CoordinatedJourney::plan(bool reverse) {
    if (!released() || (attempt_ && attempt_->state.phase == JourneyPhase::planning))
        return false;
    if (host_->hosts.empty()) {
        startProblem_ = {ExecutionIssue::movementFailure, MovementStatus::phaseLimit};
        return false;
    }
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
        if (attempt_->interruptAfterReceipt && !attempt_->deferredReceipt) {
            attempt_->interruptAfterReceipt = false;
            interrupt();
        }
    } catch (const std::bad_alloc&) {
        attempt_->fail(MovementStatus::allocationFailure);
    } catch (...) {
        attempt_->fail(MovementStatus::callbackFailure);
    }
}
bool CoordinatedJourney::deferNextReceipt(std::size_t member) noexcept {
    if (!attempt_ || member >= host_->hosts.size() || attempt_->deferredMember
        || (phase() != JourneyPhase::ready && phase() != JourneyPhase::executing))
        return false;
    attempt_->deferredMember = member;
    return true;
}
bool CoordinatedJourney::deliverDeferredReceipt() noexcept {
    if (!attempt_ || !attempt_->deferredReceipt || attempt_->deliverDeferred)
        return false;
    attempt_->deliverDeferred = true;
    return true;
}
void CoordinatedJourney::interrupt() noexcept {
    if (!attempt_)
        return;
    if (attempt_->deferredReceipt) {
        attempt_->interruptAfterReceipt = true;
        return;
    }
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
    else if (attempt_->state.phase == JourneyPhase::executing) {
        if (host_->settings.mixed) {
            attempt_->state.phase = JourneyPhase::stopping;
        } else {
            attempt_->stop(attempt_->deviated(attempt_->observe()) ? Attempt::StopMode::observed
                                                                   : Attempt::StopMode::nominal);
        }
    }
}
bool CoordinatedJourney::disturb(std::size_t member, Vec3 impulse) {
    if (!attempt_ || host_->settings.mixed || attempt_->deferredReceipt
        || member >= host_->hosts.size() || attempt_->state.phase != JourneyPhase::executing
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
    return (!attempt_ || !attempt_->deferredReceipt) && host_->released();
}
EditIssue CoordinatedJourney::replaceScene(PreviewScene&& candidate, JourneySettings settings) {
    if (host_->hosts.empty())
        return EditIssue::settings;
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
        if (!host_->usable(profile, bool(settings.mixed)))
            return EditIssue::settings;
        auto worlds = host_->makeWorlds(candidate, settings);
        const auto members = worlds.size();
        const bool supported = candidate.definition().domain != SceneDomain::volume;
        if (settings.mixed
            && candidate.definition().body.bottomOffset()
                   != host_->scene.definition().body.bottomOffset())
            return EditIssue::bodyShape;
        if (settings.mixed && worlds.front().plane() != host_->worlds.front().plane())
            return EditIssue::bodyState;
        std::pmr::vector<std::optional<MovementSupport>> supports(members, &host_->memory);
        std::pmr::vector<MovementObservation> observations(members, &host_->memory);
        host_->observe(observations);
        if (!sharedClock(observations))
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
        // space in a compound is preserved. For G bodies and P parts per
        // body, O(G²P²) work capped by the edit grant and O(1) scratch.
        // Bounds are outward rounded;
        // overlap without an interior witness is refused as unresolved coverage.
        const auto parts = candidate.definition().body.parts();
        for (std::size_t i = 0; i < members; ++i) {
            const auto first =
                Aabb::fromCorners(observations[i].state.position, observations[i].state.position);
            for (std::size_t j = i + 1; j < members; ++j) {
                const auto second = Aabb::fromCorners(observations[j].state.position,
                                                      observations[j].state.position);
                if (!first || !second)
                    return EditIssue::bodyState;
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
    if (host_->hosts.empty())
        return {};
    return {host_->hosts[0].snapshot(), host_->hosts[1].snapshot()};
}
JourneyReport CoordinatedJourney::inspection() const noexcept {
    JourneyReport result{
        .phase = phase(), .execution = startProblem_, .coordination = CoordinationInspection{}};
    if (!attempt_)
        return result;
    const auto& state = attempt_->state;
    auto& view = *result.coordination;
    result.navigationWork = attempt_->planning.used();
    result.physicalWork = attempt_->physical.used();
    result.action = state.settledSlots;
    result.search = state.calendar;
    result.smoothing = state.smoothing;
    result.execution = state.execution;
    view.calendar = state.calendar;
    view.settledSlots = state.settledSlots;
    view.settledWindows = state.settledWindows;
    view.memberCount = std::min(state.memberCount, view.routes.size());
    for (std::size_t i = 0; i < view.memberCount; ++i) {
        view.routes[i] = state.routes[i];
        view.completedPhases[i] = state.completedPhases[i];
        view.moving[i] = state.moving[i] != 0;
        view.receipts[i] = state.receipts[i];
    }
    if (state.recovery) {
        const auto& recovery = *state.recovery;
        view.recovery = CoordinatedRecoveryInspection{recovery.phase, recovery.trigger, {}};
        if (recovery.stop)
            view.recovery->stop = std::array{(*recovery.stop)[0], (*recovery.stop)[1]};
    }
    return result;
}
CoordinatedJourneyReport CoordinatedJourney::report() const {
    auto result = attempt_ ? attempt_->state : CoordinatedJourneyReport{};
    result.observations.resize(host_->hosts.size());
    host_->observe(result.observations);
    result.memberCount = host_->hosts.size();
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
    if (!attempt_ || member >= host_->hosts.size())
        return nullptr;
    if (const auto& route = attempt_->routes[member])
        return route.get();
    return host_->settings.mixed && !attempt_->legs[member] ? attempt_->mixedHolds[member].get()
                                                            : nullptr;
}
} // namespace rgn::studio
