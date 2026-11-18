// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "navigation/coordinated_journey.h"
#include "navigation/coordinated_control.h"
#include "simulation/force_group.h"
#include <rgn/support/quota_resource.h>
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace {
using namespace rgn;
using namespace rgn::studio;
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

enum class MixedGroupCase {
    passage,
    airHold,
    conflict,
    support,
    quota,
    smoothing,
    smoothingConflict,
    smoothingQuota,
    smoothingHorizon
};

void mixedGroup(MixedGroupCase scenario) {
    using simulation::force_detail::sameObservation;
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    auto definition = defaultMixedPreview();
    const bool smoothing = scenario == MixedGroupCase::smoothing
                           || scenario == MixedGroupCase::smoothingConflict
                           || scenario == MixedGroupCase::smoothingQuota
                           || scenario == MixedGroupCase::smoothingHorizon;
    if (smoothing)
        definition.obstacles.push_back(*Aabb::fromCorners({7, 2.5, -1}, {9, 5.5, 1}));
    PreviewScene scene(definition, {ground, volume}, {1, 1}, memory);
    auto settings = defaultMixedJourneySettings();
    auto options = defaultMixedCoordinationSettings(settings);
    if (smoothing) {
        settings.smoothing.enabled = true;
        settings.smoothing.allowReshape = true;
        settings.smoothing.settings.strategy.clear();
        settings.smoothing.settings.chain = {std::string(smoothingAlgorithms::gradientDescent),
                                             std::string(smoothingAlgorithms::catmullRom)};
        if (scenario != MixedGroupCase::smoothingHorizon)
            options.population.horizon = settings.volume->movement.limits.maximumDuration;
    }
    if (scenario == MixedGroupCase::support)
        settings.mixed->ports.front().supported = {8, 0, 0};
    if (scenario == MixedGroupCase::conflict || scenario == MixedGroupCase::smoothingConflict)
        options.secondSpawn = options.secondGoal = {3, 0, 0};
    if (scenario == MixedGroupCase::airHold)
        options.secondSpawn = options.secondGoal = {1, 4, 1.5};
    if (scenario == MixedGroupCase::quota)
        options.transactionBytes = 1;
    if (scenario == MixedGroupCase::smoothingQuota)
        settings.smoothing.settings.maximumOutputBytes = 0;
    CoordinatedJourney journey(scene, settings, options, memory);
    const auto plan = [&](bool reverse) {
        require(journey.plan(reverse), "request the mixed group through the normal planner");
        for (unsigned step = 0; step < 1000 && journey.phase() == JourneyPhase::planning; ++step)
            journey.step();
    };
    const auto start = journey.observations();
    plan(false);
    if (smoothing) {
        const auto report = journey.report();
        std::printf("mixed smoothing phase=%u movement=%u refusal=%u calendar=%u "
                    "status=%u changed=%d passes=%zu reshapes=%zu planning=%llu route=%zu\n",
                    unsigned(report.phase),
                    unsigned(report.execution.movement),
                    unsigned(report.execution.refusal),
                    unsigned(report.calendar.status),
                    unsigned(report.smoothing ? report.smoothing->report.status
                                              : MovementStatus::invalidInput),
                    report.smoothing && report.smoothing->report.changed,
                    report.smoothing ? report.smoothing->report.statistics.completedPasses : 0,
                    report.smoothing ? report.smoothing->report.statistics.reshapes : 0,
                    static_cast<unsigned long long>(report.planningWork),
                    report.routeBytes[0]);
    }
    if (scenario != MixedGroupCase::passage && scenario != MixedGroupCase::airHold
        && scenario != MixedGroupCase::smoothing) {
        if (scenario == MixedGroupCase::quota) {
            require(journey.phase() == JourneyPhase::ready,
                    "the forecast succeeds before the quota refusal");
            journey.step();
        }
        const auto report = journey.report();
        require(report.phase == JourneyPhase::failed
                    && sameObservation(start[0], report.observations[0])
                    && sameObservation(start[1], report.observations[1]) && !report.receipts[0]
                    && !report.receipts[1],
                "an incompatible mixed attempt leaves both bodies and their receipts untouched");
        require(scenario == MixedGroupCase::conflict
                        || scenario == MixedGroupCase::smoothingConflict
                    ? report.calendar.status == SearchStatus::noPath
                : scenario == MixedGroupCase::support
                    ? report.execution.refusal == MovementRefusal::support
                : scenario == MixedGroupCase::smoothingHorizon
                    ? report.execution.movement == MovementStatus::unsupported
                          && report.execution.refusal == MovementRefusal::capability
                    : report.execution.movement == MovementStatus::memoryLimit,
                "mixed admission reports the refused constraint");
        if (scenario == MixedGroupCase::smoothingConflict)
            require(report.smoothing && report.smoothing->committed
                        && report.smoothing->report.changed && journey.prepared(0)
                        && journey.prepared(0)->revision() == report.smoothing->report.output,
                    "the calendar rejects conflict on the published smoothed guide");
        if (scenario == MixedGroupCase::smoothingQuota)
            require(report.smoothing && !report.smoothing->committed
                        && report.smoothing->report.status == MovementStatus::memoryLimit
                        && report.calendar.status == SearchStatus::inProgress
                        && !journey.prepared(0) && !journey.prepared(1) && report.physicalWork == 0,
                    "smoothing quota refuses before a guide or calendar can be admitted");
        if (scenario == MixedGroupCase::smoothingHorizon)
            require(report.smoothing && report.smoothing->committed && journey.prepared(0)
                        && std::ranges::any_of(journey.prepared(0)->phases(),
                                               [&](const auto& phase) {
                                                   return phase.candidate.request().duration
                                                          > options.population.horizon;
                                               })
                        && !journey.prepared(1) && report.physicalWork == 0,
                    "reshaping cannot extend the declared coordination horizon");
        return;
    }
    require(start[1].state.support.has_value() == (scenario != MixedGroupCase::airHold),
            "the companion starts in the declared contact mode");
    if (smoothing) {
        const auto report = journey.report();
        require(
            report.smoothing && report.smoothing->committed && report.smoothing->report.changed
                && report.smoothing->report.statistics.completedPasses == 2
                && report.smoothing->report.statistics.reshapes > 0
                && report.calendar.status == SearchStatus::found && journey.prepared(0)
                && journey.prepared(1)
                && journey.prepared(0)->revision() == report.smoothing->report.output
                && report.routeBytes[0]
                       == report.smoothing->report.statistics.sequence.residentBytes
                && report.smoothing->work <= report.planningWork,
            "the coordinated calendar receives the final smoothed guide under its planning grant");
        require(sameObservation(start[0], report.observations[0])
                    && sameObservation(start[1], report.observations[1]) && !report.receipts[0]
                    && !report.receipts[1],
                "the smoothed calendar has no physical effects during planning");
        std::size_t ports{};
        for (const auto& phase : journey.prepared(0)->phases()) {
            const auto& request = phase.candidate.request();
            if (request.initial.support == request.terminal.support)
                continue;
            require(ports < settings.mixed->ports.size(), "exactly the declared transfer phases");
            const auto& port = settings.mixed->ports[ports++];
            const auto& supported = request.initial.support ? request.initial : request.terminal;
            const auto& airborne = request.initial.support ? request.terminal : request.initial;
            require(
                supported.position == definition.origin + port.supported
                    && supported.velocity == Vec3{} && supported.support == MovementSupport{ports}
                    && airborne.position == definition.origin + port.airborne
                    && airborne.velocity
                           == port.departureVelocity * (request.initial.support ? 1 : -1)
                    && !airborne.support && request.duration == settings.mixed->duration,
                "smoothing preserves both transfer states, their velocities and their duration");
        }
        require(ports == settings.mixed->ports.size(), "both ports survive smoothing");
    }
    const auto execute = [&](bool reverse) {
        require(journey.phase() == JourneyPhase::ready,
                "the complete mixed slot is admitted by the calendar");
        const auto* sequence = journey.prepared(0);
        require(sequence && sequence->phases().size() > 2,
                "retain the prepared contact and air phases");
        const auto guideRevision = sequence->revision();
        const auto duration = sequence->duration();
        const auto phases = sequence->phases().size();
        const auto before = journey.observations();
        const auto& envelope = scene.definition().body.envelope();
        const auto extent = envelope.maximum() - envelope.minimum();
        const auto maximumSteps =
            static_cast<std::size_t>(std::ceil(duration / settings.physicalStep)) + 3 * phases;
        std::array<std::optional<SourceRevision>, 2> grants;
        bool airborne{}, landed{}, delivered{}, requestedStop{};
        for (std::size_t step = 0; step < maximumSteps && (step == 0 || !journey.released());
             ++step) {
            if (!reverse && !delivered && journey.report().completedPhases[0] == 1) {
                require(journey.deferNextReceipt(1),
                        "defer the companion receipt at the first mixed junction");
                journey.step();
                const auto pending = journey.report();
                require(pending.receipts[1]
                            && pending.receipts[1]->status == ExecutionReceiptStatus::unknown,
                        "a junction can retain an unresolved applied effect");
                journey.step();
                require(sameObservation(journey.observations()[0], pending.observations[0])
                            && sameObservation(journey.observations()[1], pending.observations[1])
                            && journey.deliverDeferredReceipt(),
                        "the group does not advance before both receipts settle");
                delivered = true;
            }
            journey.step();
            const auto current = journey.observations();
            require(current[0].time == current[1].time && current[1].state == before[1].state,
                    "the companion holds at the same physical clock throughout the route");
            const auto separation = current[0].state.position - current[1].state.position;
            require(std::abs(separation.x) > extent.x || std::abs(separation.y) > extent.y
                        || std::abs(separation.z) > extent.z,
                    "observed physical envelopes remain separate");
            for (std::size_t i = 0; i < grants.size(); ++i) {
                if (!grants[i])
                    grants[i] = current[i].owner;
                if (current[i].owner)
                    require(current[i].owner == grants[i],
                            "local junctions preserve the same per-body authority");
            }
            airborne = airborne || !current[0].state.support;
            landed = landed || (airborne && current[0].state.support.has_value());
            if (reverse && airborne && !requestedStop) {
                journey.interrupt();
                require(journey.phase() == JourneyPhase::stopping && !journey.released(),
                        "stop intent waits for the certified terminal boundary");
                requestedStop = true;
            }
            if (journey.phase() == JourneyPhase::failed)
                break;
        }
        const auto report = journey.report();
        if (report.phase == JourneyPhase::failed)
            std::fprintf(stderr,
                         "mixed group issue=%u status=%u refusal=%u time=%g\n",
                         unsigned(report.execution.issue),
                         unsigned(report.execution.movement),
                         unsigned(report.execution.refusal),
                         report.observations[0].time);
        const auto goal = scene.definition().origin
                          + (reverse ? scene.definition().spawn : scene.definition().goal);
        require(report.phase == (reverse ? JourneyPhase::stopped : JourneyPhase::arrived)
                    && airborne && landed && (reverse ? requestedStop : delivered)
                    && journey.released() && report.settledSlots == 1
                    && report.completedPhases[0] == phases
                    && (smoothing ? (report.observations[0].state.position - goal).length()
                                        <= settings.execution.positionTolerance
                                  : report.observations[0].state.position == goal)
                    && report.observations[0].time == before[0].time + duration,
                "the calendar settles the whole itinerary once at the supported destination");
        if (smoothing) {
            require(report.smoothing && guideRevision == report.smoothing->report.output
                        && !journey.prepared(0),
                    "execution consumes the guide the calendar checked");
            for (std::size_t i = 0; i < grants.size(); ++i) {
                const auto& receipt = report.receipts[i];
                require(grants[i] && receipt && receipt->execution == grants[i]
                            && receipt->status == ExecutionReceiptStatus::applied
                            && receipt->observation
                            && sameObservation(*receipt->observation, report.observations[i]),
                        "the terminal receipts confirm release under the admitted authorities");
            }
        }
    };
    execute(false);
    if (scenario == MixedGroupCase::passage) {
        plan(true);
        execute(true);
    }
}

enum class MixedItinerariesCase {
    travel,
    reorder,
    blocked,
    slots,
    transaction
};

enum class JointMixedCase {
    travel,
    crossing,
    timing,
    timingDecimal,
    holdConflict,
    transaction,
    edit
};

enum class TimelineCase {
    junction,
    conflict,
    quota,
    clock
};

void staggeredTimeline(TimelineCase scenario) {
    using namespace simulation;
    using force_detail::sameObservation;
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    const auto definition = defaultMixedPreview();
    const auto settings = defaultMixedJourneySettings();
    const auto options = defaultMixedCoordinationSettings(settings);
    PreviewScene scene(definition, {ground, volume}, {1, 1}, memory);
    auto firstWorld = makeSceneWorld(scene, settings, {1});
    auto secondWorld = makeSceneWorld(scene, settings, {2});
    const bool crossing = scenario == TimelineCase::conflict;
    const auto state = [&](Vec3 local, SceneWorld& world) {
        const auto position = definition.origin + local;
        return MovementState{position, {}, world.contact(position, {}), 0};
    };
    const auto firstStart = state({2, crossing ? 4. : 0., -1}, firstWorld);
    const auto firstJunction = state({3, crossing ? 4. : 0., -1}, firstWorld);
    const auto firstGoal = state({5, crossing ? 4. : 0., -1}, firstWorld);
    const auto secondStart = state({crossing ? 4. : 2., 4, crossing ? 2. : 1.}, secondWorld);
    const auto secondGoal = state({crossing ? 4. : 5., 4, crossing ? -1.5 : 1.}, secondWorld);
    ForceGroup group(options.separation);
    ForceHost first(firstWorld, firstWorld, {1}, firstStart, settings.physics, nullptr, &group);
    ForceHost second(secondWorld, secondWorld, {2}, secondStart, settings.physics, nullptr, &group);
    const std::array hosts{&first, &second};
    require(group.bind(hosts), "bind both clocks to the same force transaction");

    WorkBudget planning(settings.navigationWork), physics(settings.physicalWork);
    WorkContext context{physics, memory};
    const auto model =
        MovementBuilder(crossing ? settings.volume->movement : settings.walk).build({2, 1}).model;
    const auto peerModel = MovementBuilder(settings.volume->movement).build({2, 2}).model;
    require(model && peerModel, "prepare the declared movement models");
    const std::array firstPhases{MovementPhase{model, {}, 1, firstJunction},
                                 MovementPhase{model, {}, 1, {}}};
    const std::array secondPhases{MovementPhase{peerModel, {}, 2, {}}};
    const auto build = [&](SceneWorld& world,
                           MovementSequenceRequest request,
                           std::span<const MovementPhase> phases,
                           SourceRevision revision) {
        auto prepared = MovementSequenceBuilder()
                            .phases(phases)
                            .checks(settings.checks)
                            .limits(settings.sequenceLimits)
                            .prepare(request, world, nullptr, revision, planning, memory);
        require(bool(prepared.sequence), "both host sequences are independently valid");
        return std::move(prepared.sequence);
    };
    const std::array grants{SourceRevision{4, 1}, SourceRevision{4, 2}};
    MovementExecution firstOwner(
        build(firstWorld, {firstStart, firstGoal, {1}}, firstPhases, {3, 1}),
        firstWorld,
        nullptr,
        settings.execution,
        settings.checks,
        grants[0],
        planning,
        memory);
    MovementExecution secondOwner(
        build(secondWorld, {secondStart, secondGoal, {2}}, secondPhases, {3, 2}),
        secondWorld,
        nullptr,
        settings.execution,
        settings.checks,
        grants[1],
        planning,
        memory);
    const std::array owners{&firstOwner, &secondOwner};
    std::array<std::optional<MovementCommand>, 2> commands;
    std::vector<std::byte> scratch(options.transactionBytes);
    std::uint64_t revision{};
    const auto population = [&] {
        const auto neighbor = [&](const ForceHost& host) {
            const auto observed = host.snapshot();
            const auto center =
                *Aabb::fromCorners(observed.state.position, observed.state.position);
            return NeighborObservation{observed,
                                       *outerBodyBox(center, definition.body.envelope()),
                                       NeighborKnowledge::linearVelocity,
                                       {}};
        };
        const std::array entries{neighbor(first), neighbor(second)};
        const auto clock = entries.front().observation.time;
        constexpr auto limit = std::numeric_limits<double>::max();
        const auto coverage = Aabb::fromCorners({-limit, -limit, -limit}, {limit, limit, limit});
        const auto source = NeighborPopulationBuilder().observations(entries).build(
            {{5, ++revision}, {6, 1}, clock, clock, coverage}, options.neighbors, physics, memory);
        require(bool(source.source), "capture both exact observations");
        auto result = AvoidancePopulation::prepare(source.source, options.population, physics);
        require(bool(result.population), "prepare the complete physical population");
        return std::move(result.population);
    };
    const auto propose = [&](std::size_t i, double step) {
        commands[i] = owners[i]->propose(hosts[i]->snapshot(), step).command;
        require(bool(commands[i]), "physical authority supplies the requested command");
    };
    const auto apply = [&](const AvoidancePopulation* junction, std::span<std::byte> storage) {
        const std::array entries{ForceGroupCommand{*commands[0], 0, options.trackingError},
                                 ForceGroupCommand{*commands[1], 1, options.trackingError}};
        return group.applyTimeline(entries, storage, physics, junction);
    };
    const auto acknowledge = [&](std::size_t i) {
        const auto& command = *commands[i];
        const auto receipt = hosts[i]->reconcile(command.execution(), command.sequence(), context);
        require(receipt.status == ExecutionReceiptStatus::applied && receipt.observation
                    && sameObservation(*receipt.observation, hosts[i]->snapshot())
                    && owners[i]->acknowledge(receipt).report.problem.issue == ExecutionIssue::none,
                "each authority acknowledges its own exact receipt");
    };
    const auto started = population();
    propose(0, settings.physicalStep);
    propose(1, settings.physicalStep);
    const auto departure = apply(&*started, scratch);
    if (departure.issue != ExecutionIssue::none)
        std::fprintf(stderr,
                     "timeline departure issue=%u movement=%u refusal=%u\n",
                     unsigned(departure.issue),
                     unsigned(departure.movement),
                     unsigned(departure.refusal));
    require(departure.issue == ExecutionIssue::none,
            "admit the overlapping prefix of two different phase lengths");
    acknowledge(0);
    acknowledge(1);
    while (first.snapshot().time < 1) {
        propose(0, settings.physicalStep);
        propose(1, settings.physicalStep);
        require(apply(nullptr, scratch).issue == ExecutionIssue::none,
                "advance both bodies to the first junction");
        acknowledge(0);
        acknowledge(1);
    }
    const std::array atJunction{first.snapshot(), second.snapshot()};
    require(atJunction[0].time == 1 && atJunction[1].time == 1
                && atJunction[0].state == firstJunction && atJunction[1].state != secondStart
                && atJunction[1].state.velocity != Vec3{},
            "the continuing body is in flight at the first body's junction");
    const auto junction = population();
    propose(0, settings.physicalStep);
    require(commands[0]->kind() == MovementCommandKind::transition
                && commands[1]->kind() == MovementCommandKind::advance,
            "the junction pairs one transition with a receipt-backed continuation");
    const auto unchanged = [&] {
        return sameObservation(atJunction[0], first.snapshot())
               && sameObservation(atJunction[1], second.snapshot());
    };
    if (crossing) {
        const auto atCrossing = [&](std::size_t i, double offset, SceneWorld& world) {
            const auto& command = *commands[i];
            return sampleMovement(*command.model(),
                                  command.candidate(),
                                  offset,
                                  world,
                                  settings.execution.maximumSamplingBytes,
                                  physics,
                                  memory);
        };
        const auto a = atCrossing(0, .5, firstWorld);
        const auto b = atCrossing(1, 1.5, secondWorld);
        const auto delta = a.sample.position - b.sample.position;
        const auto& envelope = definition.body.envelope();
        const auto extent = envelope.maximum() - envelope.minimum();
        require(a.status == MovementStatus::ready && b.status == MovementStatus::ready
                    && std::abs(delta.x) < extent.x && std::abs(delta.y) < extent.y
                    && std::abs(delta.z) < extent.z,
                "an independent interior sample overlaps both body envelopes");
        const auto refused = apply(&*junction, scratch);
        require(refused.movement == MovementStatus::unsupported
                    && refused.refusal == MovementRefusal::coverage && unchanged(),
                "the new phase intersects the incumbent flight before their next boundary");
        return;
    }
    if (scenario == TimelineCase::quota)
        require(apply(&*junction, {}).movement == MovementStatus::memoryLimit && unchanged(),
                "a junction scratch refusal leaves both original states and receipts live");
    require(apply(&*junction, scratch).issue == ExecutionIssue::none
                && sameObservation(atJunction[1], second.snapshot()) && first.snapshot().time == 1
                && first.snapshot().owner == grants[0],
            "only the transitioning body receives a new command at the common instant");
    const auto admitted = first.snapshot();
    require(apply(&*junction, scratch).issue == ExecutionIssue::none
                && sameObservation(admitted, first.snapshot()),
            "a replay of the exact junction does not publish twice");
    acknowledge(0);
    if (scenario == TimelineCase::clock) {
        propose(0, settings.physicalStep / 2);
        propose(1, settings.physicalStep);
        require(apply(nullptr, scratch).issue == ExecutionIssue::invalidInput
                    && sameObservation(admitted, first.snapshot())
                    && sameObservation(atJunction[1], second.snapshot()),
                "unequal physical advances fail before either local phase advances");
        return;
    }
    while (first.snapshot().time < 2) {
        propose(0, settings.physicalStep);
        propose(1, settings.physicalStep);
        require(commands[0]->begin() != commands[1]->begin()
                    && apply(nullptr, scratch).issue == ExecutionIssue::none
                    && first.snapshot().time == second.snapshot().time,
                "different local offsets advance one common physical interval");
        acknowledge(0);
        acknowledge(1);
    }
    require(firstOwner.arrival() && secondOwner.arrival() && first.snapshot().state == firstGoal
                && second.snapshot().state == secondGoal && first.snapshot().time == 2
                && !first.snapshot().owner && !second.snapshot().owner,
            "both final receipts settle under the original grants");
}

void jointMixed(JointMixedCase scenario, bool profile = false) {
    using simulation::force_detail::sameObservation;
    using Clock = std::chrono::steady_clock;
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    auto definition = defaultMixedPreview();
    auto settings = defaultMixedJourneySettings();
    auto options = defaultMixedCoordinationSettings(settings);
    const bool crossing = scenario == JointMixedCase::crossing;
    const bool holdConflict = scenario == JointMixedCase::holdConflict;
    const bool staggered = scenario == JointMixedCase::timing
                           || scenario == JointMixedCase::timingDecimal || holdConflict;
    const bool sequential = crossing || holdConflict;
    const auto secondGoalZ = sequential ? -1. : 1.;
    definition.spawn.z = -1.;
    definition.goal.z = holdConflict ? -1. : -secondGoalZ;
    options.secondSpawn = {definition.spawn.x, 0, 1};
    options.secondGoal = {holdConflict ? 15.5 : definition.goal.x, 0, secondGoalZ};
    options.simultaneous = true;
    options.maximumSlots = sequential ? 2 : 1;
    if (staggered)
        options.secondSpawn.x = .75;
    if (scenario == JointMixedCase::timingDecimal)
        settings.execution.maximumStep = settings.physicalStep = .05;
    if (scenario == JointMixedCase::transaction)
        options.transactionBytes = 1;
    const auto ports = [&](double departure, double arrival) {
        auto pair = settings.mixed->ports;
        pair.front().supported.z = pair.front().airborne.z = departure;
        pair.back().supported.z = pair.back().airborne.z = arrival;
        return pair;
    };
    options.mixedPorts = {ports(-1., definition.goal.z), ports(1., secondGoalZ)};
    QuotaResource worldMemory(std::numeric_limits<std::size_t>::max(), memory);
    QuotaResource journeyMemory(std::numeric_limits<std::size_t>::max(), memory);
    const auto worldStarted = Clock::now();
    PreviewScene scene(definition, {ground, volume}, {1, 1}, profile ? worldMemory : memory);
    const auto worldTime = Clock::now() - worldStarted;
    CoordinatedJourney journey(scene, settings, options, profile ? journeyMemory : memory);
    if (scenario == JointMixedCase::edit) {
        const auto before = journey.observations();
        // The common port loses support. Both bodies keep their own ports.
        settings.mixed->ports.front().supported = {8, 0, 0};
        PreviewScene edited(definition, {ground, volume}, {1, 2}, memory);
        require(journey.replaceScene(std::move(edited), settings) == EditIssue::none
                    && scene.revision() == SourceRevision{1, 2},
                "publish a compatible mixed revision at rest");
        const auto after = journey.observations();
        for (std::size_t member = 0; member < after.size(); ++member)
            require(after[member].state == before[member].state
                        && after[member].time == before[member].time
                        && after[member].version == before[member].version + 1,
                    "the mixed edit preserves both poses and their clock");
    }
    const auto initial = journey.observations();
    const auto planningStarted = Clock::now();
    require(journey.plan(), "request both configured mixed routes");
    for (unsigned step = 0; step < 4000 && journey.phase() == JourneyPhase::planning; ++step)
        journey.step();
    const auto planningTime = Clock::now() - planningStarted;
    const auto planned = journey.report();
    const std::array routes{journey.prepared(0), journey.prepared(1)};
    if (planned.phase != JourneyPhase::ready || !routes[0] || !routes[1]
        || planned.calendar.pathSize != (sequential ? 3 : 2))
        std::fprintf(
            stderr,
            "joint mixed phase=%u routes=%u/%u calendar=%u path=%zu status=%u refusal=%u\n",
            unsigned(planned.phase),
            unsigned(planned.routes[0].status),
            unsigned(planned.routes[1].status),
            unsigned(planned.calendar.status),
            planned.calendar.pathSize,
            unsigned(planned.execution.movement),
            unsigned(planned.execution.refusal));
    require(planned.phase == JourneyPhase::ready && routes[0] && routes[1]
                && planned.calendar.pathSize == (sequential ? 3 : 2),
            "the calendar admits the expected complete route set");
    const std::array durations{routes[0]->duration(), routes[1]->duration()};
    const std::array counts{routes[0]->phases().size(), routes[1]->phases().size()};
    const auto sameGrid = std::ranges::equal(
        routes[0]->phases(), routes[1]->phases(), [](const auto& a, const auto& b) {
            return a.begin == b.begin && a.end == b.end
                   && a.candidate.request().duration == b.candidate.request().duration;
        });
    require(sameGrid == !staggered && (!staggered || durations[0] != durations[1]),
            "the fixture isolates a geometric conflict from incompatible phase times");
    for (std::size_t member = 0; member < routes.size(); ++member) {
        const auto& pair = *options.mixedPorts[member];
        const auto hasPort = [&](const MixedPort& port) {
            return std::ranges::any_of(routes[member]->phases(), [&](const auto& phase) {
                const auto& request = phase.candidate.request();
                const auto anchor = definition.origin + port.airborne;
                return request.initial.position == anchor || request.terminal.position == anchor;
            });
        };
        require(hasPort(pair.front()) && hasPort(pair.back()),
                "each guide visits both of its own airborne ports");
    }
    if (scenario == JointMixedCase::transaction) {
        journey.step();
        const auto refused = journey.report();
        require(refused.phase == JourneyPhase::failed
                    && refused.execution.movement == MovementStatus::memoryLimit
                    && !refused.receipts[0] && !refused.receipts[1]
                    && sameObservation(initial[0], refused.observations[0])
                    && sameObservation(initial[1], refused.observations[1]),
                "the joint transaction can refuse before either authority takes effect");
        return;
    }
    bool bothAirborne = false, deferred = false, heldAfterArrival = false;
    std::array<std::uint64_t, 2> completed{};
    std::array<std::optional<SourceRevision>, 2> grants;
    const std::array goals{definition.goal, options.secondGoal};
    const auto shorter = durations[0] < durations[1] ? 0U : 1U;
    const auto longer = 1U - shorter;
    const auto& envelope = definition.body.envelope();
    const auto extent = envelope.maximum() - envelope.minimum();
    Clock::duration executionTime{}, maximumStepTime{};
    unsigned steps{};
    const auto tick = [&] {
        if (!profile) {
            journey.step();
            return;
        }
        // O(1) timestamps and counters. Keep one aggregate and the maximum
        // rather than recording a sample for every simulated step.
        const auto start = Clock::now();
        journey.step();
        const auto time = Clock::now() - start;
        executionTime += time;
        maximumStepTime = std::max(maximumStepTime, time);
        ++steps;
    };
    for (unsigned step = 0; step < 2000 && journey.phase() != JourneyPhase::arrived
                            && journey.phase() != JourneyPhase::failed;
         ++step) {
        tick();
        const auto report = journey.report();
        const auto actual = journey.observations();
        const auto delta = actual[0].state.position - actual[1].state.position;
        require(actual[0].time == actual[1].time
                    && (std::abs(delta.x) > extent.x || std::abs(delta.y) > extent.y
                        || std::abs(delta.z) > extent.z),
                "observed group shares a clock and remains separated");
        if (report.phase != JourneyPhase::executing)
            continue;
        require(sequential ? report.moving[0] != report.moving[1]
                           : report.moving[0] && report.moving[1],
                "the selected schedule advances exactly its planned members");
        if (sequential) {
            if (holdConflict && report.settledSlots == 0)
                require(report.moving[1],
                        "the later route must pass before the first body's terminal hold");
            continue;
        }
        for (std::size_t member = 0; member < actual.size(); ++member) {
            if (!grants[member])
                grants[member] = actual[member].owner;
            require(grants[member] && actual[member].owner == grants[member],
                    "both bodies keep their own authority at phase boundaries");
        }
        bothAirborne |= !actual[0].state.support && !actual[1].state.support;
        if (staggered && actual[shorter].time >= initial[shorter].time + durations[shorter]) {
            require(actual[shorter].state.support && actual[shorter].state.velocity == Vec3{}
                        && (actual[shorter].state.position - definition.origin - goals[shorter])
                                   .length()
                               <= settings.execution.positionTolerance,
                    "the earlier arrival retains a proved hold at its destination");
            heldAfterArrival |= report.completedPhases[longer] < counts[longer];
        }
        const auto firstChanged = report.completedPhases[0] != completed[0];
        const auto secondChanged = report.completedPhases[1] != completed[1];
        completed = {report.completedPhases[0], report.completedPhases[1]};
        const bool junction = staggered && firstChanged != secondChanged;
        if (!deferred && ((scenario == JointMixedCase::travel && bothAirborne) || junction)) {
            const auto member = junction && firstChanged ? 0U : 1U;
            require(journey.deferNextReceipt(member), "withhold the selected mover's receipt");
            tick();
            const auto applied = journey.observations();
            const auto pending = journey.report();
            tick();
            const auto held = journey.observations();
            require(!journey.released() && sameObservation(applied[0], held[0])
                        && sameObservation(applied[1], held[1])
                        && journey.report().completedPhases == pending.completedPhases
                        && (!junction
                            || (sameObservation(actual[1 - member], applied[1 - member])
                                && applied[member].time == actual[member].time))
                        && journey.deliverDeferredReceipt(),
                    "a withheld receipt freezes the group before the next command");
            deferred = true;
        }
    }
    const auto final = journey.report();
    const auto duration = sequential ? durations[0] + durations[1] : durations[longer];
    if (final.phase != JourneyPhase::arrived)
        std::fprintf(stderr,
                     "joint execution phase=%u issue=%u movement=%u refusal=%u time=%g\n",
                     unsigned(final.phase),
                     unsigned(final.execution.issue),
                     unsigned(final.execution.movement),
                     unsigned(final.execution.refusal),
                     final.observations[0].time);
    require(final.phase == JourneyPhase::arrived && journey.released()
                && final.settledSlots == (sequential ? 2 : 1) && bothAirborne == !sequential
                && (scenario != JointMixedCase::travel || deferred)
                && (!staggered || sequential || (heldAfterArrival && deferred))
                && std::abs(final.observations[0].time - initial[0].time - duration)
                       <= settings.execution.timeTolerance,
            "both routes reach their destinations on their certified calendar");
    double maximumError{};
    for (std::size_t member = 0; member < goals.size(); ++member) {
        const auto& arrival = final.observations[member];
        const auto& receipt = final.receipts[member];
        const auto error = (arrival.state.position - definition.origin - goals[member]).length();
        maximumError = std::max(maximumError, error);
        require(final.completedPhases[member] == counts[member] && arrival.state.support
                    && error <= settings.execution.positionTolerance && receipt
                    && receipt->observation && sameObservation(*receipt->observation, arrival)
                    && (sequential || receipt->execution == grants[member]),
                "each terminal receipt belongs to the observed destination");
    }
    if (profile) {
        const auto milliseconds = [](Clock::duration elapsed) {
            return std::chrono::duration<double, std::milli>(elapsed).count();
        };
        const auto& groundStats = scene.ground().statistics;
        const auto& volumeStats = scene.volume().statistics;
        // Corpus ceilings for this exact geometry and two staggered guides.
        // CPU and latency stay observational and do not gate CTest.
        require(groundStats.work <= 390'000 && volumeStats.work <= 8 && final.planningWork <= 72'000
                    && final.physicalWork <= 56'000 && worldMemory.peak() <= 80 * 1024
                    && worldMemory.resident() <= 1'536 && journeyMemory.peak() <= 176 * 1024
                    && final.peakWindowBytes <= 136 * 1024,
                "the measured mixed fixture stays within its deterministic work and byte ceilings");
        std::printf("mixed-profile members=%zu phases=%zu/%zu slots=%zu steps=%u simulated=%g "
                    "error=%.17g tolerance=%.17g ground_work=%llu volume_work=%llu "
                    "planning_work=%llu physical_work=%llu separation_work=%llu\n",
                    final.memberCount,
                    counts[0],
                    counts[1],
                    final.settledSlots,
                    steps,
                    duration,
                    maximumError,
                    settings.execution.positionTolerance,
                    static_cast<unsigned long long>(groundStats.work),
                    static_cast<unsigned long long>(volumeStats.work),
                    static_cast<unsigned long long>(final.planningWork),
                    static_cast<unsigned long long>(final.physicalWork),
                    static_cast<unsigned long long>(final.checkWork.separation));
        std::printf("mixed-memory ground=%zu volume=%zu ground_control=%zu volume_control=%zu "
                    "volume_descriptor=%zu world_peak=%zu world_live=%zu "
                    "journey_peak=%zu journey_live=%zu window_peak=%zu transaction_bytes=%zu\n",
                    groundStats.retainedBytes,
                    volumeStats.retainedBytes,
                    groundStats.controlBytes,
                    volumeStats.controlBytes,
                    volumeStats.descriptorBytes,
                    worldMemory.peak(),
                    worldMemory.resident(),
                    journeyMemory.peak(),
                    journeyMemory.resident(),
                    final.peakWindowBytes,
                    options.transactionBytes);
        std::printf(
            "mixed-time world_ms=%.3f planning_ms=%.3f execution_ms=%.3f max_step_ms=%.3f\n",
            milliseconds(worldTime),
            milliseconds(planningTime),
            milliseconds(executionTime),
            milliseconds(maximumStepTime));
    }
}

void mixedItineraries(MixedItinerariesCase scenario) {
    using simulation::force_detail::sameObservation;
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    auto& memory = *std::pmr::new_delete_resource();
    auto definition = defaultMixedPreview();
    auto settings = defaultMixedJourneySettings();
    auto options = defaultMixedCoordinationSettings(settings);
    definition.spawn = {2, 0, -1.5};
    definition.goal = {14, 0, -1.5};
    options.secondSpawn = {.75, 0, 1.5};
    options.secondGoal = {15, 0, 1.5};
    if (scenario == MixedItinerariesCase::reorder)
        options.secondSpawn = settings.mixed->ports.front().supported;
    if (scenario == MixedItinerariesCase::blocked) {
        definition.spawn = settings.mixed->ports.front().supported;
        options.secondSpawn = settings.mixed->ports.back().supported;
        options.secondGoal = {2, 0, 1.5};
    }
    if (scenario == MixedItinerariesCase::slots)
        options.maximumSlots = 1;
    if (scenario == MixedItinerariesCase::transaction)
        options.transactionBytes = 1;
    PreviewScene scene(definition, {ground, volume}, {1, 1}, memory);
    CoordinatedJourney journey(scene, settings, options, memory);
    const auto initial = journey.observations();
    require(journey.plan(), "request both itineraries");
    for (unsigned step = 0; step < 4000 && journey.phase() == JourneyPhase::planning; ++step)
        journey.step();
    const auto planned = journey.report();
    if (planned.phase != JourneyPhase::ready)
        std::fprintf(stderr,
                     "mixed itineraries phase=%u routes=%u/%u calendar=%u movement=%u refusal=%u\n",
                     unsigned(planned.phase),
                     unsigned(planned.routes[0].status),
                     unsigned(planned.routes[1].status),
                     unsigned(planned.calendar.status),
                     unsigned(planned.execution.movement),
                     unsigned(planned.execution.refusal));
    require(planned.routes[0].status == SearchStatus::found
                && planned.routes[1].status == SearchStatus::found,
            "both bodies have physically prepared routes");
    if (scenario == MixedItinerariesCase::blocked || scenario == MixedItinerariesCase::slots) {
        require(planned.phase == JourneyPhase::failed
                    && planned.calendar.status == SearchStatus::noPath && planned.physicalWork == 0
                    && !planned.receipts[0] && !planned.receipts[1]
                    && sameObservation(initial[0], planned.observations[0])
                    && sameObservation(initial[1], planned.observations[1]),
                "an incompatible ordering or slot cap refuses the whole calendar before effects");
        return;
    }
    require(planned.phase == JourneyPhase::ready && planned.calendar.pathSize == 3,
            "a full calendar admits two serialized itineraries");
    if (scenario == MixedItinerariesCase::transaction) {
        journey.step();
        const auto failed = journey.report();
        require(failed.phase == JourneyPhase::failed
                    && failed.execution.movement == MovementStatus::memoryLimit
                    && !failed.receipts[0] && !failed.receipts[1]
                    && sameObservation(initial[0], failed.observations[0])
                    && sameObservation(initial[1], failed.observations[1]),
                "the first transaction refuses atomically under its scratch quota");
        return;
    }
    const std::array routes{journey.prepared(0), journey.prepared(1)};
    require(routes[0] && routes[1], "both guides survive calendar preparation");
    if (scenario == MixedItinerariesCase::travel)
        require(routes[0]->duration() != routes[1]->duration(),
                "the duration regression exercises unequal itineraries");
    const std::array durations{routes[0]->duration(), routes[1]->duration()};
    const std::array phases{routes[0]->phases().size(), routes[1]->phases().size()};
    const std::array goals{definition.goal + definition.origin,
                           options.secondGoal + definition.origin};
    const auto& envelope = definition.body.envelope();
    const auto extent = envelope.maximum() - envelope.minimum();
    std::array<std::optional<SourceRevision>, 2> grants;
    std::array<std::uint8_t, 2> observedPorts{};
    std::array<std::size_t, 2> order{};
    std::size_t settled{};
    bool deferred{};
    auto boundary = initial;
    auto previousTime = boundary[0].time;
    std::optional<std::size_t> mover;
    for (unsigned step = 0;
         step < 10000
         && (journey.phase() == JourneyPhase::ready || journey.phase() == JourneyPhase::executing);
         ++step) {
        const bool defer = scenario == MixedItinerariesCase::reorder && settled == 1 && !deferred;
        if (defer)
            require(journey.deferNextReceipt(order[0]),
                    "withhold the waiting body's second-slot receipt");
        journey.step();
        const auto report = journey.report();
        const auto actual = journey.observations();
        if (defer) {
            const auto& receipt = report.receipts[order[0]];
            require(receipt && receipt->status == ExecutionReceiptStatus::unknown,
                    "the new slot has an unresolved receipt");
            journey.step();
            const auto held = journey.observations();
            require(sameObservation(held[0], actual[0]) && sameObservation(held[1], actual[1])
                        && journey.deliverDeferredReceipt(),
                    "the shared clock cannot advance before the receipt resolves");
            deferred = true;
        }
        const auto difference = actual[0].state.position - actual[1].state.position;
        require(actual[0].time == actual[1].time && actual[0].time >= previousTime
                    && (std::abs(difference.x) > extent.x || std::abs(difference.y) > extent.y
                        || std::abs(difference.z) > extent.z),
                "both bodies share the clock and stay separate");
        previousTime = actual[0].time;
        if (report.phase == JourneyPhase::executing) {
            const auto selected = report.moving[0] ? 0U : 1U;
            require(report.moving[0] != report.moving[1] && (!mover || *mover == selected),
                    "the selected body stays the mover through all its phases");
            mover = selected;
            const auto waiting = 1 - selected;
            require(actual[waiting].state == boundary[waiting].state,
                    "the other body holds at its last observed position");
            for (std::size_t member = 0; member < actual.size(); ++member) {
                if (!grants[member])
                    grants[member] = actual[member].owner;
                require(grants[member] && actual[member].owner == grants[member],
                        "each body has one authority through every phase of the slot");
            }
            for (std::size_t i = 0; i < settings.mixed->ports.size(); ++i) {
                const auto& port = settings.mixed->ports[i];
                const auto& state = actual[selected].state;
                const auto speed = port.departureVelocity * (i == 0 ? 1 : -1);
                if (!state.support
                    && (state.position - (definition.origin + port.airborne)).length()
                           <= settings.execution.positionTolerance
                    && (state.velocity - speed).length() <= settings.execution.velocityTolerance)
                    observedPorts[selected] |= static_cast<std::uint8_t>(1U << i);
            }
        }
        if (report.settledSlots != settled) {
            require(mover && settled < order.size() && report.settledSlots == settled + 1,
                    "the terminal receipt settles the current slot once");
            for (std::size_t member = 0; member < actual.size(); ++member) {
                const auto& receipt = report.receipts[member];
                require(receipt && receipt->execution == grants[member]
                            && receipt->status == ExecutionReceiptStatus::applied
                            && receipt->observation
                            && sameObservation(*receipt->observation, actual[member])
                            && !actual[member].owner,
                        "both terminal receipts release the exact observed bodies");
            }
            require(std::abs((actual[0].time - boundary[0].time) - durations[*mover])
                            <= settings.execution.timeTolerance
                        && report.completedPhases[*mover] == phases[*mover],
                    "the slot uses the mover's own duration and phase count");
            order[settled++] = *mover;
            boundary = actual;
            grants = {};
            mover.reset();
        }
    }
    const auto final = journey.report();
    if (final.phase != JourneyPhase::arrived)
        std::fprintf(
            stderr,
            "mixed itineraries stopped phase=%u issue=%u movement=%u refusal=%u slots=%zu\n",
            unsigned(final.phase),
            unsigned(final.execution.issue),
            unsigned(final.execution.movement),
            unsigned(final.execution.refusal),
            settled);
    require(final.phase == JourneyPhase::arrived && settled == order.size() && order[0] != order[1]
                && (scenario != MixedItinerariesCase::reorder || (order[0] == 1 && deferred))
                && final.physicalWork <= settings.physicalWork
                && final.planningWork <= settings.navigationWork,
            "both routes arrive under the same cumulative attempt grants");
    for (std::size_t i = 0; i < goals.size(); ++i)
        require(observedPorts[i] == 3 && final.observations[i].state.support == MovementSupport{2}
                    && (final.observations[i].state.position - goals[i]).length()
                           <= settings.execution.positionTolerance,
                "each body reaches its own destination through both declared ports");
}

struct Scene {
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    std::pmr::memory_resource& memory = *std::pmr::new_delete_resource();
    PreviewDefinition definition = [] {
        auto value = defaultVolumePreview();
        value.obstacles.clear();
        return value;
    }();
    PreviewScene scene{definition, {ground, volume}, {1, 1}, memory};
    JourneySettings profile = [] {
        auto value = defaultVolumeJourneySettings();
        value.smoothing.enabled = false;
        value.following.enabled = false;
        return value;
    }();
    CoordinatedJourneySettings settings{{8, 4, 2},
                                        {8, 4, 14},
                                        12,
                                        128 * 1024,
                                        {2, 2, 65536},
                                        {2, 100, 1, .04, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
                                        {2, 2, 65536, 12},
                                        1e-6};
};

void prepare(CoordinatedJourney& journey, bool reverse = false) {
    require(journey.plan(reverse), "an explicit plan request starts at a released boundary");
    for (unsigned i = 0; i < 1000; ++i) {
        if (journey.report().phase != JourneyPhase::planning)
            return;
        journey.step();
    }
    throw std::runtime_error("coordinated planning did not terminate");
}

bool run(CoordinatedJourney& journey) {
    bool simultaneous = false;
    for (unsigned i = 0; i < 1000; ++i) {
        const auto phase = journey.report().phase;
        if (phase != JourneyPhase::ready && phase != JourneyPhase::executing
            && phase != JourneyPhase::stopping)
            return simultaneous;
        journey.step();
        const auto report = journey.report();
        const auto& a = report.observations[0];
        const auto& b = report.observations[1];
        require(a.time == b.time && (a.state.position - b.state.position).length() > 1.55,
                "observed bodies stay synchronized and separated");
        simultaneous = simultaneous
                       || (report.moving[0] && report.moving[1] && a.state.velocity != Vec3{}
                           && b.state.velocity != Vec3{});
    }
    throw std::runtime_error("coordinated journey did not terminate");
}

struct GroundScene {
    RecastGroundBuilder ground;
    SparseVolumeBuilder volume;
    PreviewDefinition definition = defaultCoordinatedGroundPreview();
    CoordinatedJourneySettings options = defaultGroundCoordinationSettings();
    JourneySettings profile = coordinatedJourneySettings(defaultJourneySettings());
    PreviewScene scene{definition, {ground, volume}, {1, 1}, *std::pmr::new_delete_resource()};
    QuotaResource memory{8 * 1024 * 1024, *std::pmr::new_delete_resource()};
};

void groundCrossing(bool interrupt) {
    GroundScene fixture;
    CoordinatedJourney journey(fixture.scene, fixture.profile, fixture.options, fixture.memory);
    const auto initial = journey.observations();
    prepare(journey);
    auto report = journey.report();
    if (report.phase != JourneyPhase::ready)
        std::fprintf(
            stderr,
            "Ground plan phase=%u routes=%u/%u calendar=%u movement=%u refusal=%u work=%llu\n",
            static_cast<unsigned>(report.phase),
            static_cast<unsigned>(report.routes[0].status),
            static_cast<unsigned>(report.routes[1].status),
            static_cast<unsigned>(report.calendar.status),
            static_cast<unsigned>(report.execution.movement),
            static_cast<unsigned>(report.execution.refusal),
            static_cast<unsigned long long>(report.planningWork));
    require(report.phase == JourneyPhase::ready && report.calendar.status == SearchStatus::found
                && report.routes[0].status == SearchStatus::found
                && report.routes[1].status == SearchStatus::found && report.physicalWork == 0,
            "Ground routes and calendar prepare without issuing commands");
    for (std::size_t i = 0; i < initial.size(); ++i)
        require(initial[i].state.support == MovementSupport{1} && !initial[i].owner
                    && report.observations[i].state == initial[i].state,
                "planning preserves both initial supported states");

    bool sawHold = false;
    bool sawPendingStop = false;
    const auto& envelope = fixture.definition.body.envelope();
    const auto extent = envelope.maximum() - envelope.minimum();
    for (unsigned step = 0; step < 1000; ++step) {
        const auto before = report.observations;
        journey.step();
        report = journey.report();
        const auto& a = report.observations[0];
        const auto& b = report.observations[1];
        const auto delta = a.state.position - b.state.position;
        require(a.time == b.time && (std::abs(delta.x) > extent.x || std::abs(delta.z) > extent.z),
                "the observed body boxes stay synchronized and separated");
        for (std::size_t i = 0; i < report.memberCount; ++i) {
            const auto& body = report.observations[i];
            require(body.state.support == MovementSupport{1}
                        && body.state.position.y == fixture.definition.origin.y
                        && body.state.velocity.y == 0 && report.receipts[i],
                    "each observed command has a receipt and preserves the platform");
            const auto status = report.receipts[i]->status;
            if (report.phase == JourneyPhase::stopping
                && status == ExecutionReceiptStatus::unknown) {
                require(body.owner.has_value(), "an unsettled stop retains the authority");
                sawPendingStop = true;
            } else {
                require(status == ExecutionReceiptStatus::applied,
                        "each settled command has an applied receipt");
            }
        }
        if ((report.moving[0] || report.moving[1]) && a.time > before[0].time) {
            require(report.moving[0] != report.moving[1], "the serial baseline advances one body");
            const std::size_t moving = report.moving[0] ? 0 : 1;
            const auto holding = 1 - moving;
            require(report.observations[holding].state == before[holding].state,
                    "the waiting body holds its supported pose");
            if (report.observations[moving].state.velocity != Vec3{}) {
                sawHold = true;
                require(a.owner && b.owner, "both active commands own their respective bodies");
                if (interrupt && report.phase == JourneyPhase::executing)
                    journey.interrupt();
            }
        }
        if (report.phase == JourneyPhase::arrived || report.phase == JourneyPhase::stopped
            || report.phase == JourneyPhase::failed)
            break;
    }
    require(sawHold && journey.released()
                && report.phase == (interrupt ? JourneyPhase::stopped : JourneyPhase::arrived),
            "the supported motion and hold settle and release both authorities");
    for (const auto& body : std::span(report.observations).first(report.memberCount))
        require(!body.owner && body.state.velocity == Vec3{}, "both released bodies are at rest");
    if (interrupt)
        require(sawPendingStop && report.settledSlots == 1
                    && report.settledSlots + 1 < report.calendar.pathSize,
                "interruption stays pending until the current slot settles");
    else
        require(report.settledSlots + 1 == report.calendar.pathSize
                    && (report.observations[0].state.position - fixture.definition.origin
                        - fixture.definition.goal)
                               .length()
                           < fixture.profile.execution.positionTolerance
                    && (report.observations[1].state.position - fixture.definition.origin
                        - fixture.options.secondGoal)
                               .length()
                           < fixture.profile.execution.positionTolerance,
                "both physical arrivals are observed in the translated Ground scene");
    std::printf("Ground slots=%zu time=%.3f planning=%llu physical=%llu peak=%zu\n",
                report.settledSlots,
                report.observations[0].time,
                static_cast<unsigned long long>(report.planningWork),
                static_cast<unsigned long long>(report.physicalWork),
                fixture.memory.peak());
}

void horizonRefusal() {
    GroundScene fixture;
    fixture.options.maximumSlots = 2;
    fixture.options.simultaneous = true;
    CoordinatedJourney journey(fixture.scene, fixture.profile, fixture.options, fixture.memory);
    prepare(journey);
    const auto report = journey.report();
    require(report.routes[0].status == SearchStatus::found
                && report.routes[1].status == SearchStatus::found
                && report.calendar.status == SearchStatus::noPath && report.physicalWork == 0,
            "the complete-route calendar refuses the short horizon before any motion");
}

void rollingArrival(PreviewScene& scene,
                    JourneySettings profile,
                    CoordinatedJourneySettings options) {
    options.maximumSlots = 2;
    options.rolling = true;
    options.simultaneous = true;
    QuotaResource memory{8 * 1024 * 1024, *std::pmr::new_delete_resource()};
    CoordinatedJourney journey(scene, profile, options, memory);
    prepare(journey);
    require(journey.phase() == JourneyPhase::ready, "the short first window is admitted");
    const std::array routes{journey.prepared(0), journey.prepared(1)};
    const auto initial = journey.report();
    require(routes[0] && routes[1]
                && (routes[0]->phases().size() > options.maximumSlots
                    || routes[1]->phases().size() > options.maximumSlots),
            "at least one prepared route extends beyond the local horizon");
    const auto bounds = scene.definition().body.envelope();
    const auto extent = bounds.maximum() - bounds.minimum();
    bool together = false, waited = false;
    auto report = initial;
    auto calendarRevision = report.calendar.revision;
    for (unsigned step = 0; step < 10000; ++step) {
        const auto before = report;
        journey.step();
        report = journey.report();
        const auto& a = report.observations[0];
        const auto& b = report.observations[1];
        const auto gap = a.state.position - b.state.position;
        require(a.time == b.time && a.time >= before.observations[0].time
                    && (std::abs(gap.x) > extent.x || std::abs(gap.y) > extent.y
                        || std::abs(gap.z) > extent.z),
                "windows keep the physical clock monotone and the bodies separated");
        require(journey.prepared(0) == routes[0] && journey.prepared(1) == routes[1]
                    && report.planningWork >= before.planningWork
                    && report.physicalWork >= before.physicalWork,
                "window refresh borrows both routes and uses cumulative grants");
        if (before.phase == JourneyPhase::planning)
            require(a.time == before.observations[0].time
                        && report.physicalWork == before.physicalWork,
                    "refreshing the calendar publishes no motion");
        if (before.phase == JourneyPhase::planning && report.phase == JourneyPhase::ready) {
            require(report.calendar.revision.identity == calendarRevision.identity
                        && report.calendar.revision.revision > calendarRevision.revision,
                    "a copied calendar belongs to one window revision");
            calendarRevision = report.calendar.revision;
        }
        if (report.settledWindows > before.settledWindows)
            require(journey.released() && report.receipts[0] && report.receipts[1]
                        && report.receipts[0]->status == ExecutionReceiptStatus::applied
                        && report.receipts[1]->status == ExecutionReceiptStatus::applied,
                    "each new window starts after both terminal receipts");
        if (a.time > before.observations[0].time && report.phase == JourneyPhase::executing) {
            together = together || (report.moving[0] && report.moving[1]);
            waited = waited || (report.moving[0] != report.moving[1]);
        }
        if (report.phase == JourneyPhase::arrived || report.phase == JourneyPhase::failed)
            break;
    }
    const bool ground = scene.definition().domain == SceneDomain::ground;
    const auto origin = ground ? scene.definition().origin : Vec3{};
    require(
        report.phase == JourneyPhase::arrived && report.settledWindows > 1 && together
            && (!ground || waited)
            && (report.observations[0].state.position - scene.definition().goal - origin).length()
                   <= profile.execution.positionTolerance
            && (report.observations[1].state.position - options.secondGoal - origin).length()
                   <= profile.execution.positionTolerance
            && report.completedPhases[0] == routes[0]->phases().size()
            && report.completedPhases[1] == routes[1]->phases().size(),
        "both original goals are observed after concurrent advances and required waits");
    std::printf(
        "rolling %s windows=%zu slots=%zu planning=%llu physical=%llu windowPeak=%zu routes=%zu\n",
        ground ? "ground" : "volume",
        report.settledWindows,
        report.settledSlots,
        static_cast<unsigned long long>(report.planningWork),
        static_cast<unsigned long long>(report.physicalWork),
        report.peakWindowBytes,
        report.routeBytes[0] + report.routeBytes[1]);
}

void rollingBoundary() {
    enum class Outcome {
        cancel,
        stale,
        budget
    };
    for (const auto outcome : {Outcome::cancel, Outcome::stale, Outcome::budget}) {
        GroundScene fixture;
        fixture.options.maximumSlots = 2;
        fixture.options.rolling = true;
        fixture.options.simultaneous = true;
        if (outcome == Outcome::budget) {
            CoordinatedJourney reference(
                fixture.scene, fixture.profile, fixture.options, fixture.memory);
            prepare(reference);
            require(reference.phase() == JourneyPhase::ready, "measure the first window budget");
            fixture.profile.navigationWork = reference.report().planningWork;
        }
        CoordinatedJourney journey(fixture.scene, fixture.profile, fixture.options, fixture.memory);
        prepare(journey);
        require(journey.phase() == JourneyPhase::ready, "first window starts");
        for (unsigned step = 0; step < 1000; ++step) {
            if (journey.phase() != JourneyPhase::ready
                && journey.phase() != JourneyPhase::executing)
                break;
            journey.step();
        }
        const auto settled = journey.report();
        require(settled.phase == JourneyPhase::planning && settled.settledWindows == 1
                    && settled.physicalWork > 0 && journey.released(),
                "the first window settles before the next query");
        if (outcome == Outcome::cancel)
            journey.interrupt();
        else if (outcome == Outcome::stale)
            fixture.scene = PreviewScene(fixture.definition,
                                         {fixture.ground, fixture.volume},
                                         {1, 2},
                                         *std::pmr::new_delete_resource());
        for (unsigned step = 0; step < 1000 && journey.phase() == JourneyPhase::planning; ++step)
            journey.step();
        const auto refused = journey.report();
        require(refused.settledWindows == 1 && refused.physicalWork == settled.physicalWork
                    && refused.observations[0].version == settled.observations[0].version
                    && refused.observations[1].version == settled.observations[1].version,
                "no command crosses a cancelled, stale or over-budget boundary");
        if (outcome == Outcome::cancel)
            require(refused.phase == JourneyPhase::stopped
                        && refused.planningWork == settled.planningWork,
                    "interruption stops the intent without restarting the search");
        else
            require(refused.phase == JourneyPhase::failed
                        && refused.execution.movement
                               == (outcome == Outcome::stale ? MovementStatus::stale
                                                             : MovementStatus::workLimit),
                    "the refusal distinguishes stale observations from the remaining budget");
    }
}

void groundRefusals() {
    GroundScene fixture;
    for (const bool noSupport : {false, true}) {
        auto options = fixture.options;
        if (noSupport)
            options.secondGoal.y += 1;
        else
            options.secondGoal = fixture.definition.goal;
        CoordinatedJourney journey(fixture.scene, fixture.profile, options, fixture.memory);
        const auto initial = journey.observations();
        prepare(journey);
        const auto report = journey.report();
        require(report.phase == JourneyPhase::failed && report.physicalWork == 0
                    && journey.released(),
                "a failed Ground admission has no effect");
        for (std::size_t i = 0; i < initial.size(); ++i)
            require(report.observations[i].version == initial[i].version
                        && report.observations[i].state == initial[i].state && !report.receipts[i],
                    "refusal leaves both bodies and their receipts untouched");
        if (noSupport)
            require(report.execution.refusal == MovementRefusal::support,
                    "an unsupported goal retains its physical refusal");
        else
            require(report.routes[0].status == SearchStatus::found
                        && report.routes[1].status == SearchStatus::found
                        && report.calendar.status == SearchStatus::noPath,
                    "two individually valid routes cannot share an occupied endpoint");
    }
}

void groundEdits() {
    GroundScene fixture;
    const SceneBuilders builders{fixture.ground, fixture.volume};
    CoordinatedControl control(
        fixture.scene, builders, fixture.profile, fixture.options, fixture.memory);
    const auto initial = control.view();
    require(initial.observation.state.position
                    == fixture.definition.spawn + fixture.definition.origin
                && initial.companion->state.position
                       == fixture.options.secondSpawn + fixture.definition.origin,
            "the view projects both Ground bodies into the world exactly once");
    auto unsupported = fixture.definition;
    unsupported.platforms.front() = *Aabb::fromCorners({0, -1, 0}, {9, -.5, 6});
    require(control.requestEdit(unsupported, control.settings()), "stage a Ground edit");
    control.frame(0);
    require(control.editReport().phase == EditPhase::refused
                && control.editReport().issue == EditIssue::bodyState
                && fixture.scene.revision() == SourceRevision{1, 1},
            "loss of the second body's support refuses publication");
    require(control.requestEdit(fixture.definition, control.settings()), "stage a supported edit");
    control.frame(0);
    const auto published = control.view();
    require(control.editReport().phase == EditPhase::published
                && fixture.scene.revision() == SourceRevision{1, 2}
                && published.observation.state == initial.observation.state
                && published.companion->state == initial.companion->state
                && published.observation.time == initial.observation.time
                && published.companion->time == initial.companion->time,
            "publication retains the physical poses, supports and common clock");
}

enum class RecoveryCase {
    arrival,
    cancelled,
    refused,
    quota
};

void recovery(PreviewScene& scene,
              JourneySettings profile,
              const CoordinatedJourneySettings& options,
              RecoveryCase test,
              std::optional<double> physicalStep = {}) {
    QuotaResource memory{8 * 1024 * 1024, *std::pmr::new_delete_resource()};
    profile.resumeAfterDeviation = true;
    profile = coordinatedJourneySettings(std::move(profile));
    if (physicalStep) {
        profile.physicalStep = *physicalStep;
        profile.execution.maximumStep = *physicalStep;
    }
    if (test == RecoveryCase::quota) {
        CoordinatedJourney reference(scene, profile, options, memory);
        prepare(reference);
        require(reference.phase() == JourneyPhase::ready, "measure initial planning grant");
        profile.navigationWork = reference.report().planningWork;
    }
    CoordinatedJourney journey(scene, profile, options, memory);
    prepare(journey);
    require(journey.phase() == JourneyPhase::ready, "initial coordination is admitted");
    const auto beforePlan = journey.report().planningWork;
    // Execute one full slot and then one real step in the next slot.
    const auto stepLimit = 1000;
    for (int step = 0; step < stepLimit && journey.report().settledSlots == 0; ++step)
        journey.step();
    journey.step();
    journey.step();
    const auto prefix = journey.report();
    require(prefix.phase == JourneyPhase::executing && prefix.settledSlots == 1
                && (prefix.moving[0] || prefix.moving[1]) && prefix.physicalWork > 0,
            "disturb a moving body after a settled prefix");
    const std::size_t member = prefix.moving[0] ? 0 : 1;
    const auto impulse = test == RecoveryCase::refused ? Vec3{0, 0, -18} : Vec3{0, 0, .25};
    require(journey.disturb(member, impulse), "disturb the observed host without advancing time");
    const auto disturbed = journey.observations();
    require(disturbed[member].version > prefix.observations[member].version
                && disturbed[member].state.velocity
                       == prefix.observations[member].state.velocity + impulse,
            "the physical observation has changed since its last receipt");
    journey.step();
    auto report = journey.report();
    if (test == RecoveryCase::refused) {
        require(report.phase == JourneyPhase::failed && report.recovery
                    && report.recovery->phase == JourneyRecoveryPhase::refused
                    && report.execution.issue == ExecutionIssue::movementFailure
                    && (report.execution.refusal == MovementRefusal::coverage
                        || report.execution.refusal == MovementRefusal::duration)
                    && report.observations[0].owner && report.observations[1].owner
                    && report.observations[0].version == disturbed[0].version
                    && report.observations[1].version == disturbed[1].version,
                "an unproved brake neither moves nor releases either body");
        return;
    }
    if (report.phase != JourneyPhase::stopping)
        std::fprintf(stderr,
                     "recovery stop refused issue=%u movement=%u refusal=%u\n",
                     static_cast<unsigned>(report.execution.issue),
                     static_cast<unsigned>(report.execution.movement),
                     static_cast<unsigned>(report.execution.refusal));
    require(report.phase == JourneyPhase::stopping && report.recovery
                && report.recovery->phase == JourneyRecoveryPhase::braking && report.receipts[0]
                && report.receipts[1]
                && report.receipts[0]->status == ExecutionReceiptStatus::unknown
                && report.receipts[1]->status == ExecutionReceiptStatus::unknown
                && report.observations[0].owner == prefix.observations[0].owner
                && report.observations[1].owner == prefix.observations[1].owner,
            "both brakes are pending under their original owners");
    const auto& definition = scene.definition();
    const auto bounds = definition.body.envelope();
    const auto extent = bounds.maximum() - bounds.minimum();
    if (test == RecoveryCase::cancelled)
        journey.interrupt();
    bool sawRestart = false;
    for (int step = 0; step < stepLimit; ++step) {
        const auto previous = report.observations;
        journey.step();
        report = journey.report();
        const auto& first = report.observations[0];
        const auto& second = report.observations[1];
        const auto gap = first.state.position - second.state.position;
        require(first.time == second.time && first.time >= previous[0].time
                    && (std::abs(gap.x) > extent.x || std::abs(gap.y) > extent.y
                        || std::abs(gap.z) > extent.z),
                "the recovery stays synchronized and separated");
        if (report.phase == JourneyPhase::planning && !sawRestart) {
            require(report.recovery->stop
                        && (*report.recovery->stop)[member].state.position
                               != disturbed[member].state.position
                        && journey.released() && !journey.prepared(0) && !journey.prepared(1),
                    "both observations are settled before planning any replacement");
            sawRestart = true;
        }
        if (report.phase == JourneyPhase::arrived || report.phase == JourneyPhase::stopped
            || report.phase == JourneyPhase::failed)
            break;
    }
    require(journey.released() && report.recovery, "both stopped bodies release their owners");
    for (const auto& receipt : std::span(report.receipts).first(report.memberCount))
        require(receipt && receipt->status == ExecutionReceiptStatus::applied,
                "both terminal receipts are applied");
    if (test == RecoveryCase::cancelled) {
        require(report.phase == JourneyPhase::stopped
                    && report.recovery->phase == JourneyRecoveryPhase::cancelled
                    && report.planningWork == beforePlan,
                "explicit cancellation drains the brakes without starting another query");
        return;
    }
    if (test == RecoveryCase::quota) {
        require(report.phase == JourneyPhase::failed
                    && report.execution.movement == MovementStatus::workLimit
                    && report.planningWork == beforePlan && report.recovery->stop,
                "replanning reports the exhausted original budget");
        return;
    }
    const auto offset = definition.domain == SceneDomain::ground ? definition.origin : Vec3{};
    require(sawRestart && report.phase == JourneyPhase::arrived
                && report.recovery->phase == JourneyRecoveryPhase::arrived && report.recovery->stop
                && report.observations[0].state.position == definition.goal + offset
                && report.observations[1].state.position == options.secondGoal + offset
                && report.planningWork > beforePlan && report.physicalWork > prefix.physicalWork,
            "the recovered group reaches both original goals under cumulative budgets");
    for (std::size_t i = 0; i < report.memberCount; ++i)
        require(journey.prepared(i)->request().initial == (*report.recovery->stop)[i].state,
                "each replacement route starts at its confirmed stop");
    std::printf("Group recovery stop=%.3f arrival=%.3f planning=%llu physical=%llu peak=%zu\n",
                report.recovery->stop->front().time,
                report.observations.front().time,
                static_cast<unsigned long long>(report.planningWork),
                static_cast<unsigned long long>(report.physicalWork),
                memory.peak());
}

void crossing() {
    Scene scene;
    for (const bool alternate : {false, true}) {
        if (alternate) {
            scene.settings.secondSpawn = {8, 4, 14};
            scene.settings.secondGoal = {8, 4, 2};
        }
        CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
        const auto initial = journey.report();
        prepare(journey);
        const auto planned = journey.report();
        require(planned.phase == JourneyPhase::ready
                    && planned.calendar.status == SearchStatus::found
                    && planned.routes[0].status == SearchStatus::found
                    && planned.routes[1].status == SearchStatus::found && journey.prepared(0)
                    && journey.prepared(1)
                    && planned.observations[0].state == initial.observations[0].state
                    && planned.observations[1].state == initial.observations[1].state
                    && !planned.observations[0].owner && !planned.observations[1].owner,
                "provider routes and schedule are proposals without effects");
        run(journey);
        const auto arrived = journey.report();
        require(arrived.phase == JourneyPhase::arrived
                    && arrived.settledSlots + 1 == arrived.calendar.pathSize
                    && (arrived.observations[0].state.position - scene.definition.goal).length()
                           < 1e-6
                    && (arrived.observations[1].state.position - scene.settings.secondGoal).length()
                           < 1e-6
                    && !arrived.observations[0].owner && !arrived.observations[1].owner,
                "every slot settles before the physical arrivals");
        if (!alternate) {
            prepare(journey, true);
            require(journey.report().phase == JourneyPhase::ready
                        && journey.report().observations[0].time == arrived.observations[0].time
                        && journey.prepared(0)->request().initial == arrived.observations[0].state,
                    "reverse plan starts from the actual arrival at the current clock");
            run(journey);
            const auto returned = journey.report();
            require(
                returned.phase == JourneyPhase::arrived
                    && returned.observations[0].time > arrived.observations[0].time
                    && (returned.observations[0].state.position - scene.definition.spawn).length()
                           < 1e-6
                    && (returned.observations[1].state.position - scene.settings.secondSpawn)
                               .length()
                           < 1e-6,
                "a round trip settles without resetting either body or clock");
        }
    }
}

void simultaneousCrossing(bool conflict, bool reuse = true) {
    Scene scene;
    if (conflict) {
        scene.definition.spawn.z = 8;
        scene.definition.goal.z = 8;
        scene.scene =
            PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 2}, scene.memory);
    } else {
        scene.settings.secondSpawn = {2, 4, 12};
        scene.settings.secondGoal = {14, 4, 12};
    }
    auto options = scene.settings;
    options.maximumSlots = 2;
    options.reuseSlotInputs = reuse;
    for (const bool simultaneous : {false, true}) {
        options.simultaneous = simultaneous;
        QuotaResource memory{8 * 1024 * 1024, scene.memory};
        CoordinatedJourney journey(scene.scene, scene.profile, options, memory);
        prepare(journey);
        const auto planned = journey.report();
        require(planned.phase == JourneyPhase::ready && planned.physicalWork == 0,
                "planning admits both routes without physical effects");
        const bool expectedTogether = simultaneous && !conflict;
        require(run(journey) == expectedTogether,
                "only separated trajectories physically advance together");
        const auto arrived = journey.report();
        require(arrived.phase == JourneyPhase::arrived && journey.released()
                    && arrived.settledSlots == (expectedTogether ? 1 : 2)
                    && arrived.observations[0].state.position == scene.definition.goal
                    && arrived.observations[1].state.position == options.secondGoal,
                "both routes reach their goals under the physically admitted schedule");
        for (const auto& receipt : std::span(arrived.receipts).first(arrived.memberCount))
            require(receipt && receipt->status == ExecutionReceiptStatus::applied,
                    "both final physical receipts are confirmed");
        std::printf(
            "parallel=%d conflict=%d slots=%zu time=%.3f planning=%llu physical=%llu peak=%zu\n",
            simultaneous,
            conflict,
            arrived.settledSlots,
            arrived.observations[0].time,
            static_cast<unsigned long long>(arrived.planningWork),
            static_cast<unsigned long long>(arrived.physicalWork),
            memory.peak());
        std::printf("slot_work prep=%llu snapshot=%llu separation=%llu\n",
                    static_cast<unsigned long long>(arrived.checkWork.preparation),
                    static_cast<unsigned long long>(arrived.checkWork.snapshot),
                    static_cast<unsigned long long>(arrived.checkWork.separation));
    }
    options.maximumSlots = 1;
    CoordinatedJourney tight(scene.scene, scene.profile, options, scene.memory);
    prepare(tight);
    const auto report = tight.report();
    require(conflict
                ? report.phase == JourneyPhase::failed
                      && report.calendar.status == SearchStatus::noPath && report.physicalWork == 0
                : report.phase == JourneyPhase::ready && run(tight)
                      && tight.phase() == JourneyPhase::arrived,
            "a one-slot horizon distinguishes a valid joint move from a conflict");
    if (!conflict) {
        prepare(tight, true);
        require(tight.phase() == JourneyPhase::ready, "reverse from both observed arrivals");
        tight.step();
        tight.step();
        const auto moving = tight.report();
        require(moving.moving[0] && moving.moving[1] && moving.observations[0].owner
                    && moving.observations[1].owner,
                "both departures own the simultaneous return slot");
        tight.interrupt();
        tight.step();
        const auto pending = tight.report();
        require(pending.phase == JourneyPhase::stopping && pending.receipts[0]
                    && pending.receipts[1]
                    && pending.receipts[0]->status == ExecutionReceiptStatus::unknown
                    && pending.receipts[1]->status == ExecutionReceiptStatus::unknown,
                "the simultaneous interruption waits for both receipts");
        run(tight);
        require(tight.phase() == JourneyPhase::stopped && tight.released(),
                "the shared stop settles both owners");
    }
}

void threeAgents(std::string_view mode) {
    const bool ground = mode == "three-ground";
    const bool conflict = mode == "three-contention" || mode == "three-refused";
    const bool quota = mode == "three-quota";
    RecastGroundBuilder groundBuilder;
    SparseVolumeBuilder volumeBuilder;
    QuotaResource memory{8 * 1024 * 1024, *std::pmr::new_delete_resource()};
    auto definition = ground ? defaultCoordinatedGroundPreview() : defaultVolumePreview();
    auto profile = coordinatedJourneySettings(ground ? defaultJourneySettings()
                                                     : defaultVolumeJourneySettings());
    auto options = ground ? defaultGroundCoordinationSettings() : defaultCoordinationSettings();
    options.simultaneous = true;
    options.maximumSlots = mode == "three-refused" ? 1 : 12;
    options.neighbors.maximumActors = 3;
    options.neighbors.maximumLeafActors = 3;
    options.separation.maximumMembers = 3;
    options.separation.maximumNeighbors = 3;
    if (quota)
        options.transactionBytes = 1;
    if (ground) {
        definition.localBounds = *Aabb::fromCorners({-1, -2, -7}, {10, 6, 10});
        definition.platforms = {*Aabb::fromCorners({0, -1, -6}, {9, -.5, -2}),
                                *Aabb::fromCorners({0, -1, -1}, {9, -.5, 3}),
                                *Aabb::fromCorners({0, -1, 4}, {9, -.5, 8})};
        options.secondSpawn = {2, 0, -4};
        options.secondGoal = {7, 0, -4};
        options.additionalMembers = {{{2, 0, 6}, {7, 0, 6}}};
    } else {
        definition.obstacles.clear();
        if (conflict) {
            definition.spawn.z = definition.goal.z = 8;
            options.additionalMembers = {{{2, 8, 4}, {14, 8, 4}}};
        } else {
            options.secondSpawn = {2, 4, 12};
            options.secondGoal = {14, 4, 12};
            options.additionalMembers = {{{2, 4, 8}, {14, 4, 8}}};
        }
    }
    const SceneBuilders builders{groundBuilder, volumeBuilder};
    PreviewScene scene(definition, builders, {1, 1}, memory);
    const auto sceneBytes = memory.resident();
    std::optional<CoordinatedJourney> driver;
    auto& journey = driver.emplace(scene, profile, options, memory);
    const auto initial = journey.report();
    const auto same = [](const auto& left, const auto& right) {
        return left.body.value == right.body.value && left.source == right.source
               && left.version == right.version && left.time == right.time
               && left.state == right.state && left.owner == right.owner;
    };
    prepare(journey);
    auto report = journey.report();
    if (mode == "three-refused" || quota) {
        if (quota) {
            require(report.phase == JourneyPhase::ready, "prepare the three valid routes");
            journey.step();
            report = journey.report();
        }
        require(report.phase == JourneyPhase::failed && journey.released()
                    && report.execution.movement
                           == (quota ? MovementStatus::memoryLimit : MovementStatus::refused)
                    && (quota
                        || (report.calendar.status == SearchStatus::noPath
                            && report.physicalWork == 0)),
                "distinguish transaction quota from a physically inadmissible horizon");
        for (std::size_t i = 0; i < report.memberCount; ++i)
            require(same(initial.observations[i], report.observations[i]) && !report.receipts[i],
                    "refusal publishes no physical effect for any member");
        driver.reset();
        require(memory.resident() == sceneBytes, "refused pilot returns its tracked allocations");
        return;
    }
    require(report.memberCount == 3 && report.phase == JourneyPhase::ready,
            "three route proposals and their shared calendar are ready");
    bool together{}, ordered{}, delayed{};
    double slotBegin{};
    for (unsigned tick = 0; tick < 2000 && journey.phase() != JourneyPhase::arrived; ++tick) {
        const auto before = journey.report();
        if (before.phase == JourneyPhase::ready)
            slotBegin = before.observations[0].time;
        const bool withholding = conflict && !delayed && before.settledSlots > 0
                                 && before.phase == JourneyPhase::executing
                                 && before.observations[0].time + profile.physicalStep
                                        == slotBegin + profile.volume->duration;
        if (withholding)
            require(journey.deferNextReceipt(2), "delay the third member's terminal receipt");
        journey.step();
        report = journey.report();
        require(report.phase != JourneyPhase::failed, "admitted three-body step remains physical");
        const auto countMoving = std::ranges::count(report.moving, true);
        together =
            together
            || (countMoving == 3 && std::ranges::all_of(report.observations, [](const auto& actor) {
                    return actor.state.velocity != Vec3{};
                }));
        ordered = ordered || (countMoving > 0 && countMoving < 3);
        for (std::size_t i = 0; i < report.memberCount; ++i) {
            const auto& actor = report.observations[i];
            require(actor.time == report.observations[0].time
                        && (!ground || (actor.state.support && actor.state.velocity.y == 0)),
                    "all active bodies share one clock and preserve their domain");
            for (std::size_t j = 0; j < i; ++j)
                require((actor.state.position - report.observations[j].state.position).length()
                            > 1.55,
                        "every observed pair stays separated");
        }
        if (withholding) {
            require(report.receipts[2] && report.receipts[0] && report.receipts[1]
                        && report.receipts[2]->status == ExecutionReceiptStatus::unknown
                        && report.receipts[0]->status == ExecutionReceiptStatus::applied
                        && report.receipts[1]->status == ExecutionReceiptStatus::applied
                        && report.settledSlots == before.settledSlots && !journey.released(),
                    "the unknown receipt retains the confirmed prefix and prevents release");
            journey.step();
            const auto waiting = journey.report();
            require(waiting.physicalWork == report.physicalWork
                        && waiting.completedPhases == report.completedPhases,
                    "the unknown receipt prevents further work and progress");
            for (std::size_t i = 0; i < report.memberCount; ++i)
                require(same(waiting.observations[i], report.observations[i]),
                        "the unresolved transaction prevents any further body effects");
            require(journey.deliverDeferredReceipt(), "deliver the actual cached receipt once");
            journey.step();
            const auto settled = journey.report();
            require(settled.settledSlots == before.settledSlots + 1,
                    "settle the terminal slot without reapplying its effects");
            for (std::size_t i = 0; i < report.memberCount; ++i)
                require(same(settled.observations[i], waiting.observations[i]),
                        "delivery changes the receipt state without another body effect");
            delayed = true;
        }
    }
    report = journey.report();
    require(report.phase == JourneyPhase::arrived && journey.released()
                && (conflict ? ordered && delayed : together),
            "three destinations settle with the physically admitted schedule");
    const std::array goals{
        definition.goal, options.secondGoal, options.additionalMembers.front().goal};
    for (std::size_t i = 0; i < report.memberCount; ++i) {
        const auto expected = goals[i] + (ground ? definition.origin : Vec3{});
        require(!report.observations[i].owner
                    && (report.observations[i].state.position - expected).length()
                           <= profile.execution.positionTolerance
                    && report.receipts[i]
                    && report.receipts[i]->status == ExecutionReceiptStatus::applied,
                "each goal and final receipt is independently confirmed");
    }
    std::printf("three %.*s slots=%zu nav=%llu host=%llu scratch_peak=%zu peak=%zu\n",
                int(mode.size()),
                mode.data(),
                report.settledSlots,
                static_cast<unsigned long long>(report.planningWork),
                static_cast<unsigned long long>(report.physicalWork),
                report.peakWindowBytes,
                memory.peak());
    driver.reset();
    require(memory.resident() == sceneBytes, "settled pilot returns its tracked allocations");
}

void subgroupJourney(std::optional<bool> profileReuse = {}) {
    Scene fixture;
    fixture.definition.spawn = {4, 4, 8};
    fixture.definition.goal = {12, 4, 8};
    fixture.scene =
        PreviewScene(fixture.definition, {fixture.ground, fixture.volume}, {1, 2}, fixture.memory);
    fixture.profile.volume->generationDistance = 9;
    auto options = fixture.settings;
    options.secondSpawn = {8, 4, 4};
    options.secondGoal = {8, 4, 12};
    options.additionalMembers = {{{2, 8, 8}, {14, 8, 8}}};
    options.neighbors.maximumActors = 3;
    options.neighbors.maximumLeafActors = 3;
    options.separation.maximumMembers = 3;
    options.separation.maximumNeighbors = 3;
    const auto equal = [](const auto& left, const auto& right) {
        return left.body.value == right.body.value && left.source == right.source
               && left.version == right.version && left.time == right.time
               && left.state == right.state && left.owner == right.owner;
    };
    enum class Policy {
        standard,
        declared,
        automatic,
        individual,
        automaticUnshared
    };
    CoordinatedJourneyReport shared{};
    std::uint64_t sharedPlanning{};
    for (const auto policy : {Policy::standard,
                              Policy::declared,
                              Policy::automatic,
                              Policy::individual,
                              Policy::automaticUnshared}) {
        const bool automatic = policy == Policy::automatic || policy == Policy::automaticUnshared;
        if (profileReuse
            && policy != (*profileReuse ? Policy::automatic : Policy::automaticUnshared))
            continue;
        const bool subgroup = policy == Policy::declared || automatic;
        const bool individual = policy == Policy::individual;
        options.maximumSlots = individual ? 4 : 3;
        options.simultaneous = !individual;
        options.subgroups = policy == Policy::declared ? std::vector<CoordinationSubgroup>{{0b101}}
                                                       : std::vector<CoordinationSubgroup>{};
        options.maximumAutomaticSubgroups = automatic ? 3 : 0;
        options.reuseSlotInputs = policy != Policy::automaticUnshared;
        QuotaResource memory{8 * 1024 * 1024, fixture.memory};
        CoordinatedJourney journey(fixture.scene, fixture.profile, options, memory);
        prepare(journey);
        const auto planned = journey.report();
        require(planned.phase == JourneyPhase::ready && journey.prepared(0) && journey.prepared(1)
                    && journey.prepared(2) && journey.prepared(0)->phases().size() == 1
                    && journey.prepared(1)->phases().size() == 1
                    && journey.prepared(2)->phases().size() == 2,
                "two intersecting single phases and one separated two-phase route");
        bool held{}, delayed{};
        for (unsigned tick = 0; tick < 256 && journey.phase() != JourneyPhase::arrived; ++tick) {
            const auto before = journey.report();
            const bool withhold = subgroup && !delayed && !before.settledSlots
                                  && before.phase == JourneyPhase::executing;
            if (withhold)
                require(journey.deferNextReceipt(2), "delay the moving subgroup member's receipt");
            journey.step();
            const auto observed = journey.report();
            require(observed.phase != JourneyPhase::failed, "three physical traces are admitted");
            if (subgroup && !observed.settledSlots && observed.phase == JourneyPhase::executing) {
                const auto waiting = observed.moving[0] ? 1U : 0U;
                const auto moving = 1U - waiting;
                require(observed.moving[0] != observed.moving[1] && observed.moving[2]
                            && (policy != Policy::declared || waiting == 1)
                            && observed.observations[waiting].state
                                   == planned.observations[waiting].state,
                        "the subgroup advances and the omitted member holds");
                held = held
                       || (observed.observations[moving].state.velocity != Vec3{}
                           && observed.observations[2].state.velocity != Vec3{});
            }
            for (std::size_t i = 0; i < observed.memberCount; ++i) {
                require(observed.observations[i].time == observed.observations[0].time,
                        "the subgroup and the holding body share the clock");
                for (std::size_t j = 0; j < i; ++j)
                    require((observed.observations[i].state.position
                             - observed.observations[j].state.position)
                                    .length()
                                > 1.55,
                            "every observed pair stays separated");
            }
            if (withhold) {
                require(observed.receipts[2]
                            && observed.receipts[2]->status == ExecutionReceiptStatus::unknown,
                        "the subgroup receipt can be delayed independently");
                journey.step();
                const auto waiting = journey.report();
                require(waiting.physicalWork == observed.physicalWork
                            && waiting.settledSlots == observed.settledSlots
                            && journey.deliverDeferredReceipt(),
                        "the pending receipt prevents further group work");
                journey.step();
                const auto settled = journey.report();
                for (std::size_t i = 0; i < observed.memberCount; ++i)
                    require(equal(waiting.observations[i], observed.observations[i])
                                && equal(settled.observations[i], observed.observations[i]),
                            "receipt replay preserves all three observations");
                delayed = true;
            }
        }
        const auto result = journey.report();
        const auto expectedSlots = subgroup ? 2U : individual ? 4U : 3U;
        require(result.phase == JourneyPhase::arrived && journey.released()
                    && result.settledSlots == expectedSlots && (!subgroup || (held && delayed))
                    && result.observations[0].state.position == fixture.definition.goal
                    && result.observations[1].state.position == options.secondGoal
                    && result.observations[2].state.position
                           == options.additionalMembers.front().goal,
                "the policies confirm the same goals with their expected slot counts");
        if (policy == Policy::automatic) {
            shared = result;
            sharedPlanning = planned.planningWork;
        }
        if (policy == Policy::automaticUnshared && !profileReuse) {
            require(shared.planningWork < result.planningWork
                        && shared.checkWork.preparation < result.checkWork.preparation
                        && shared.checkWork.snapshot < result.checkWork.snapshot
                        && shared.checkWork.separation == result.checkWork.separation
                        && shared.physicalWork == result.physicalWork
                        && shared.peakWindowBytes <= result.peakWindowBytes,
                    "state-local sharing saves preparation without reusing group proofs");
        }
        std::printf(
            "subgroup_policy=%d slots=%zu nav=%llu host=%llu peak_search=%zu peak_window=%zu peak=%zu\n",
            static_cast<int>(policy),
            result.settledSlots,
            static_cast<unsigned long long>(result.planningWork),
            static_cast<unsigned long long>(result.physicalWork),
            result.calendar.statistics.peakBytes,
            result.peakWindowBytes,
            memory.peak());
        std::printf("slot_work prep=%llu snapshot=%llu separation=%llu\n",
                    static_cast<unsigned long long>(result.checkWork.preparation),
                    static_cast<unsigned long long>(result.checkWork.snapshot),
                    static_cast<unsigned long long>(result.checkWork.separation));
        const auto& parts = result.checkWork.separationParts;
        std::printf("separation_work root=%llu neighbors=%llu sweeps=%llu\n",
                    static_cast<unsigned long long>(parts.rootBounds),
                    static_cast<unsigned long long>(parts.neighborhood),
                    static_cast<unsigned long long>(parts.sweeps));
    }
    if (profileReuse)
        return;
    auto tightProfile = fixture.profile;
    tightProfile.navigationWork = sharedPlanning;
    for (const bool reuse : {false, true}) {
        options.reuseSlotInputs = reuse;
        CoordinatedJourney journey(fixture.scene, tightProfile, options, fixture.memory);
        prepare(journey);
        const auto result = journey.report();
        require(result.physicalWork == 0
                    && (reuse ? result.phase == JourneyPhase::ready
                              : result.phase == JourneyPhase::failed
                                    && result.execution.movement == MovementStatus::workLimit),
                "sharing respects the same grant and a quota refusal cannot publish a command");
    }
}

void largerGroups() {
    Scene fixture;
    fixture.definition.spawn = {4, 4, 8};
    fixture.definition.goal = {12, 4, 8};
    fixture.scene =
        PreviewScene(fixture.definition, {fixture.ground, fixture.volume}, {1, 2}, fixture.memory);
    fixture.profile.volume->generationDistance = 9;
    auto options = fixture.settings;
    options.secondSpawn = {8, 4, 4};
    options.secondGoal = {8, 4, 12};
    options.additionalMembers = {{{2, 8, 8}, {14, 8, 8}}, {{3, 12, 3}, {9, 12, 3}}};
    options.maximumSlots = 2;
    options.simultaneous = true;
    options.maximumAutomaticSubgroups = 3;
    const auto limits = [&](std::size_t members) {
        options.neighbors.maximumActors = members;
        options.neighbors.maximumLeafActors = members;
        options.separation.maximumMembers = members;
        options.separation.maximumNeighbors = members - 1;
    };
    for (const std::size_t members : {4, 5}) {
        if (members == 5)
            options.additionalMembers.push_back({{3, 12, 13}, {9, 12, 13}});
        limits(members);
        QuotaResource memory{8 * 1024 * 1024, fixture.memory};
        CoordinatedJourney journey(fixture.scene, fixture.profile, options, memory);
        prepare(journey);
        const auto planned = journey.report();
        if (planned.phase != JourneyPhase::ready) {
            std::fprintf(stderr,
                         "group=%zu phase=%u movement=%u calendar=%u\n",
                         members,
                         static_cast<unsigned>(planned.phase),
                         static_cast<unsigned>(planned.execution.movement),
                         static_cast<unsigned>(planned.calendar.status));
            for (std::size_t i = 0; i < planned.routes.size(); ++i)
                std::fprintf(stderr,
                             "member=%zu route=%u legs=%zu\n",
                             i,
                             static_cast<unsigned>(planned.routes[i].status),
                             journey.prepared(i) ? journey.prepared(i)->phases().size() : 0);
        }
        require(planned.phase == JourneyPhase::ready && planned.memberCount == members
                    && planned.observations.size() == members && planned.physicalWork == 0,
                "the complete larger group has a proposal before any effect");
        journey.step();
        const auto opened = journey.report();
        require(opened.phase == JourneyPhase::executing && opened.moving[0] != opened.moving[1]
                    && std::ranges::all_of(std::span(opened.moving).subspan(2),
                                           [](auto moving) { return moving != 0; }),
                "the full crossing conflicts, so one member holds while the others move");
        require(journey.deferNextReceipt(members - 1), "defer the final member's receipt");
        journey.step();
        const auto deferred = journey.report();
        require(deferred.receipts.back()
                    && deferred.receipts.back()->status == ExecutionReceiptStatus::unknown,
                "the final member's receipt is independently pending");
        const auto holding = opened.moving[0] ? 1U : 0U;
        require(deferred.observations[holding].state == planned.observations[holding].state
                    && deferred.observations.back().state.position
                           != planned.observations.back().state.position,
                "the held body stays still while the last member physically advances");
        journey.step();
        const auto waiting = journey.report();
        require(waiting.physicalWork == deferred.physicalWork && waiting.settledSlots == 0,
                "the entire group waits for the last receipt");
        require(journey.deliverDeferredReceipt(), "deliver the final member's applied receipt");
        journey.step();
        const auto settled = journey.report();
        for (std::size_t i = 0; i < members; ++i)
            require(settled.observations[i].version == deferred.observations[i].version
                        && settled.observations[i].state == deferred.observations[i].state,
                    "receipt delivery does not replay the physical effect");
        run(journey);
        const auto arrived = journey.report();
        require(arrived.phase == JourneyPhase::arrived && journey.released()
                    && arrived.settledSlots == 2,
                "all bodies arrive in the two proved slots");
        for (std::size_t i = 0; i < members; ++i) {
            const auto goal = i == 0   ? fixture.definition.goal
                              : i == 1 ? options.secondGoal
                                       : options.additionalMembers[i - 2].goal;
            require(arrived.observations[i].body.value == i + 1
                        && arrived.observations[i].state.position == goal && arrived.receipts[i]
                        && arrived.receipts[i]->status == ExecutionReceiptStatus::applied,
                    "stable member identity, observed goal and applied receipt");
        }
        std::printf(
            "group=%zu slots=%zu nav=%llu host=%llu search_peak=%zu window_peak=%zu peak=%zu\n",
            members,
            arrived.settledSlots,
            static_cast<unsigned long long>(arrived.planningWork),
            static_cast<unsigned long long>(arrived.physicalWork),
            arrived.calendar.statistics.peakBytes,
            arrived.peakWindowBytes,
            memory.peak());
    }
    options.transactionBytes = 0;
    CoordinatedJourney scratchRefused(fixture.scene, fixture.profile, options, fixture.memory);
    prepare(scratchRefused);
    const auto before = scratchRefused.report();
    scratchRefused.step();
    const auto refused = scratchRefused.report();
    require(before.phase == JourneyPhase::ready && refused.phase == JourneyPhase::failed
                && refused.execution.movement == MovementStatus::memoryLimit,
            "zero transaction bytes refuse the complete group before publication");
    for (std::size_t i = 0; i < refused.memberCount; ++i)
        require(!refused.observations[i].owner
                    && refused.observations[i].version == before.observations[i].version,
                "no member acquires ownership on quota refusal");

    auto oversizedCalendar = options;
    oversizedCalendar.maximumSlots = (std::uint64_t{1} << std::numeric_limits<double>::digits) + 1;
    CoordinatedJourney rangeRefused(
        fixture.scene, fixture.profile, oversizedCalendar, fixture.memory);
    prepare(rangeRefused);
    require(rangeRefused.report().execution.movement == MovementStatus::numericRange
                && rangeRefused.report().physicalWork == 0 && rangeRefused.released(),
            "a slot horizon outside the representable calendar refuses before effects");

    --options.separation.maximumMembers;
    CoordinatedJourney memberRefused(fixture.scene, fixture.profile, options, fixture.memory);
    require(!memberRefused.plan()
                && memberRefused.report().execution.movement == MovementStatus::phaseLimit
                && memberRefused.report().observations.empty(),
            "member quota refuses before constructing a partial group");
}

void configureGroundGroup(GroundScene& fixture) {
    auto& definition = fixture.definition;
    definition.localBounds = *Aabb::fromCorners({-1, -2, -9}, {10, 6, 13});
    definition.platforms.push_back(*Aabb::fromCorners({0, -1, -8}, {9, -.5, -4}));
    definition.platforms.push_back(*Aabb::fromCorners({0, -1, 8}, {9, -.5, 12}));
    fixture.scene = PreviewScene(
        definition, {fixture.ground, fixture.volume}, {1, 2}, *std::pmr::new_delete_resource());
    auto& options = fixture.options;
    options.additionalMembers = {{{2, 0, -6}, {7, 0, -6}}, {{2, 0, 10}, {7, 0, 10}}};
    options.maximumSlots = 18;
    options.neighbors.maximumActors = 4;
    options.neighbors.maximumLeafActors = 4;
    options.separation.maximumMembers = 4;
    options.separation.maximumNeighbors = 3;
}

void verifyGroundGroup(const GroundScene& fixture,
                       const CoordinatedJourneyReport& initial,
                       const CoordinatedJourneyReport& current) {
    const auto extent =
        fixture.definition.body.envelope().maximum() - fixture.definition.body.envelope().minimum();
    require(current.memberCount == 4 && current.observations.size() == current.memberCount,
            "observe the complete ground group");
    for (std::size_t i = 0; i < current.memberCount; ++i) {
        const auto& body = current.observations[i];
        require(body.body.value == initial.observations[i].body.value
                    && body.state.support == initial.observations[i].state.support
                    && body.state.support && body.state.position.y == fixture.definition.origin.y
                    && body.state.velocity.y == 0 && body.time == current.observations.front().time,
                "each body keeps its identity, supported height and shared clock");
        for (std::size_t peer = 0; peer < i; ++peer) {
            const auto gap = body.state.position - current.observations[peer].state.position;
            require(std::abs(gap.x) > extent.x || std::abs(gap.z) > extent.z,
                    "observed ground bodies remain separated");
        }
    }
}

void requireGroundGroupArrival(const GroundScene& fixture,
                               const CoordinatedJourney& journey,
                               const CoordinatedJourneyReport& report) {
    require(report.phase == JourneyPhase::arrived && journey.released(),
            "the ground group completes and releases all owners");
    for (std::size_t i = 0; i < report.memberCount; ++i) {
        const auto goal = i == 0   ? fixture.definition.goal
                          : i == 1 ? fixture.options.secondGoal
                                   : fixture.options.additionalMembers[i - 2].goal;
        require((report.observations[i].state.position - fixture.definition.origin - goal).length()
                        <= fixture.profile.execution.positionTolerance
                    && report.observations[i].state.velocity == Vec3{} && report.receipts[i]
                    && report.receipts[i]->status == ExecutionReceiptStatus::applied,
                "observed arrival, supported rest and applied receipt for every original goal");
    }
}

void largerGroundGroup() {
    GroundScene fixture;
    configureGroundGroup(fixture);
    std::size_t serialSlots{};
    for (const bool simultaneous : {false, true}) {
        auto options = fixture.options;
        options.simultaneous = simultaneous;
        options.maximumAutomaticSubgroups = simultaneous ? 10 : 0;
        QuotaResource memory{8 * 1024 * 1024, fixture.memory};
        CoordinatedJourney journey(fixture.scene, fixture.profile, options, memory);
        prepare(journey);
        const auto initial = journey.report();
        if (initial.phase != JourneyPhase::ready) {
            std::fprintf(stderr,
                         "ground_group joint=%d movement=%u refusal=%u calendar=%u\n",
                         simultaneous,
                         static_cast<unsigned>(initial.execution.movement),
                         static_cast<unsigned>(initial.execution.refusal),
                         static_cast<unsigned>(initial.calendar.status));
            for (std::size_t i = 0; i < initial.routes.size(); ++i)
                std::fprintf(stderr,
                             "member=%zu route=%u legs=%zu\n",
                             i,
                             static_cast<unsigned>(initial.routes[i].status),
                             journey.prepared(i) ? journey.prepared(i)->phases().size() : 0);
        }
        require(initial.phase == JourneyPhase::ready && initial.physicalWork == 0,
                "the four ground routes are prepared before effects");
        auto report = initial;
        bool sawHold{}, sawSubgroup{}, delivered{};
        for (unsigned tick = 0; tick < 1000 && report.phase != JourneyPhase::arrived; ++tick) {
            const auto previous = report;
            const bool defer =
                simultaneous && !delivered && report.phase == JourneyPhase::executing;
            if (defer)
                require(journey.deferNextReceipt(report.memberCount - 1),
                        "defer a supported member");
            journey.step();
            report = journey.report();
            verifyGroundGroup(fixture, initial, report);
            require(report.phase != JourneyPhase::failed,
                    "ground slot admits both advance and hold");
            if (report.observations.front().time > previous.observations.front().time) {
                std::size_t advancing{}, holding{};
                for (std::size_t i = 0; i < report.memberCount; ++i) {
                    const auto& body = report.observations[i];
                    if (body.state.position != previous.observations[i].state.position)
                        ++advancing;
                    else if (!previous.moving[i] && body.state == previous.observations[i].state)
                        ++holding;
                }
                sawHold = sawHold || (advancing && holding);
                sawSubgroup = sawSubgroup || (advancing > 1 && holding);
            }
            if (defer) {
                require(report.receipts.back()
                            && report.receipts.back()->status == ExecutionReceiptStatus::unknown,
                        "the last ground member has a pending receipt");
                journey.step();
                const auto waiting = journey.report();
                require(waiting.physicalWork == report.physicalWork
                            && waiting.settledSlots == report.settledSlots
                            && journey.deliverDeferredReceipt(),
                        "the group waits without replay until the receipt is available");
                journey.step();
                const auto settled = journey.report();
                for (std::size_t i = 0; i < report.memberCount; ++i)
                    require(settled.observations[i].state == report.observations[i].state
                                && settled.observations[i].version
                                       == report.observations[i].version,
                            "receipt delivery applies no physical change");
                report = settled;
                delivered = true;
            }
        }
        requireGroundGroupArrival(fixture, journey, report);
        require(sawHold
                    && (simultaneous ? sawSubgroup && delivered && report.settledSlots < serialSlots
                                     : !sawSubgroup),
                "the subgroup admits more than one moving body alongside a supported hold");
        if (!simultaneous)
            serialSlots = report.settledSlots;
        std::printf(
            "ground_group joint=%d slots=%zu navigation=%llu physical=%llu window_peak=%zu peak=%zu\n",
            simultaneous,
            report.settledSlots,
            static_cast<unsigned long long>(report.planningWork),
            static_cast<unsigned long long>(report.physicalWork),
            report.peakWindowBytes,
            memory.peak());
    }
}

void largerGroundRecovery(bool resume) {
    GroundScene fixture;
    configureGroundGroup(fixture);
    fixture.options.simultaneous = true;
    fixture.options.maximumAutomaticSubgroups = 10;
    fixture.profile.resumeAfterDeviation = true;
    CoordinatedJourney journey(fixture.scene, fixture.profile, fixture.options, fixture.memory);
    prepare(journey);
    const auto initial = journey.report();
    require(initial.phase == JourneyPhase::ready, "prepare the ground recovery corpus");
    std::optional<std::size_t> moving;
    auto report = initial;
    for (unsigned tick = 0; tick < 1000 && !moving; ++tick) {
        journey.step();
        report = journey.report();
        verifyGroundGroup(fixture, initial, report);
        if (report.phase == JourneyPhase::executing && report.settledSlots)
            for (std::size_t i = 0; i < report.memberCount; ++i)
                if (report.moving[i] && report.observations[i].state.velocity != Vec3{})
                    moving = i;
        if (report.phase == JourneyPhase::failed || report.phase == JourneyPhase::arrived)
            break;
    }
    require(moving && journey.disturb(*moving, {0, 0, .25}),
            "disturb an observed moving ground member after a settled slot");
    const auto disturbed = journey.report();
    journey.step();
    report = journey.report();
    require(report.phase == JourneyPhase::stopping && report.recovery
                && report.recovery->phase == JourneyRecoveryPhase::braking,
            "the group prepares a common brake from the disturbed observations");
    for (std::size_t i = 0; i < report.memberCount; ++i)
        require(report.receipts[i] && report.receipts[i]->status == ExecutionReceiptStatus::unknown
                    && report.observations[i].owner == disturbed.observations[i].owner,
                "braking preserves each authority while its receipt is pending");
    if (!resume)
        journey.interrupt();
    bool sawConfirmedStop{};
    for (unsigned tick = 0; tick < 1000; ++tick) {
        journey.step();
        report = journey.report();
        verifyGroundGroup(fixture, initial, report);
        if (report.phase == JourneyPhase::planning && !sawConfirmedStop) {
            require(resume && report.recovery && report.recovery->stop
                        && report.recovery->stop->size() == report.memberCount
                        && journey.released(),
                    "replacement planning waits for all supported stops");
            for (std::size_t i = 0; i < report.memberCount; ++i)
                require(!journey.prepared(i)
                            && (*report.recovery->stop)[i].state == report.observations[i].state
                            && report.observations[i].state.velocity == Vec3{} && report.receipts[i]
                            && report.receipts[i]->status == ExecutionReceiptStatus::applied,
                        "each replacement starts after an applied stop at rest");
            sawConfirmedStop = true;
        }
        if (report.phase == JourneyPhase::arrived || report.phase == JourneyPhase::stopped
            || report.phase == JourneyPhase::failed)
            break;
    }
    if (resume) {
        requireGroundGroupArrival(fixture, journey, report);
        require(sawConfirmedStop && report.recovery && report.recovery->stop
                    && report.recovery->phase == JourneyRecoveryPhase::arrived
                    && report.planningWork > initial.planningWork,
                "recovery reaches the original goals using the cumulative grant");
        for (std::size_t i = 0; i < report.memberCount; ++i)
            require(journey.prepared(i)
                        && journey.prepared(i)->request().initial
                               == (*report.recovery->stop)[i].state,
                    "the replacement route uses the observed stop of that member");
    } else {
        require(report.phase == JourneyPhase::stopped && journey.released() && !sawConfirmedStop
                    && report.recovery && report.recovery->phase == JourneyRecoveryPhase::cancelled
                    && report.planningWork == initial.planningWork,
                "cancellation settles the same brakes without replacing the routes");
        for (const auto& body : report.observations)
            require(!body.owner && body.state.velocity == Vec3{},
                    "every cancelled body releases its authority at supported rest");
    }
    std::printf("ground_recovery resume=%d navigation=%llu physical=%llu peak=%zu\n",
                resume,
                static_cast<unsigned long long>(report.planningWork),
                static_cast<unsigned long long>(report.physicalWork),
                fixture.memory.peak());
}

void largerGroundRefusals() {
    GroundScene fixture;
    configureGroundGroup(fixture);
    fixture.options.simultaneous = true;
    fixture.options.maximumAutomaticSubgroups = 10;
    const auto check = [&](CoordinatedJourneySettings options, bool rejectOnEffect) {
        CoordinatedJourney journey(
            fixture.scene, fixture.profile, std::move(options), fixture.memory);
        const auto initial = journey.report();
        prepare(journey);
        if (rejectOnEffect) {
            require(journey.phase() == JourneyPhase::ready,
                    "admit a proposal before scratch refusal");
            journey.step();
        }
        const auto refused = journey.report();
        require(refused.phase == JourneyPhase::failed && journey.released(),
                "the refusal leaves the complete group released");
        verifyGroundGroup(fixture, initial, refused);
        for (std::size_t i = 0; i < refused.memberCount; ++i)
            require(refused.observations[i].state == initial.observations[i].state
                        && refused.observations[i].version == initial.observations[i].version
                        && !refused.observations[i].owner && !refused.receipts[i],
                    "no member sees a partial effect on refusal");
        return refused;
    };
    auto shortHorizon = fixture.options;
    shortHorizon.maximumSlots = 1;
    const auto horizon = check(shortHorizon, false);
    require(horizon.calendar.status == SearchStatus::noPath && horizon.physicalWork == 0
                && std::ranges::all_of(
                    horizon.routes,
                    [](const auto& route) { return route.status == SearchStatus::found; }),
            "a short horizon refuses a calendar after all four routes succeed");
    auto shortScratch = fixture.options;
    shortScratch.transactionBytes = 0;
    const auto quota = check(shortScratch, true);
    require(quota.execution.movement == MovementStatus::memoryLimit,
            "transaction memory refusal remains distinct from a planning failure");

    fixture.definition.platforms.back() = *Aabb::fromCorners({0, -1, 8}, {3.5, -.5, 12});
    fixture.definition.platforms.push_back(*Aabb::fromCorners({5.5, -1, 8}, {9, -.5, 12}));
    fixture.scene = PreviewScene(fixture.definition,
                                 {fixture.ground, fixture.volume},
                                 {1, 3},
                                 *std::pmr::new_delete_resource());
    const auto noRoute = check(fixture.options, false);
    require(noRoute.routes.back().status == SearchStatus::noPath && noRoute.physicalWork == 0
                && noRoute.calendar.status == SearchStatus::inProgress,
            "disconnected support refuses the fourth route before the calendar");
}

void blocked(bool simultaneous = false, bool rolling = false) {
    Scene scene;
    scene.settings.simultaneous = simultaneous;
    scene.settings.rolling = rolling;
    if (rolling)
        scene.settings.maximumSlots = 1;
    scene.settings.secondSpawn = scene.definition.goal;
    scene.settings.secondGoal = scene.definition.spawn;
    CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(journey);
    const auto report = journey.report();
    require(report.phase == JourneyPhase::failed && report.calendar.status == SearchStatus::noPath
                && report.routes[0].status == SearchStatus::found
                && report.routes[1].status == SearchStatus::found && report.physicalWork == 0,
            "two valid individual routes do not imply a valid exchange");

    scene.definition.goal = scene.definition.spawn;
    scene.settings.secondSpawn = scene.definition.spawn;
    scene.settings.secondGoal = scene.definition.spawn;
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 2}, scene.memory);
    CoordinatedJourney overlapping(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(overlapping);
    require(overlapping.report().phase == JourneyPhase::failed
                && overlapping.report().physicalWork == 0,
            "overlapping bodies cannot report arrival on a zero-slot route");
}

void interruption() {
    Scene scene;
    CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(journey);
    journey.step();
    journey.step();
    const auto moving = journey.report();
    require(moving.phase == JourneyPhase::executing && moving.observations[0].owner
                && moving.observations[1].owner && (moving.moving[0] || moving.moving[1])
                && moving.receipts[0] && moving.receipts[1]
                && moving.receipts[0]->status == ExecutionReceiptStatus::applied
                && moving.receipts[1]->status == ExecutionReceiptStatus::applied,
            "first slot physically starts with a motion and hold");
    const SceneBuilders builders{scene.ground, scene.volume};
    PreviewScene safeEdit(scene.definition, builders, {1, 2}, scene.memory);
    require(!journey.plan()
                && journey.replaceScene(std::move(safeEdit), scene.profile) == EditIssue::bodyState
                && scene.scene.revision() == SourceRevision{1, 1},
            "a live group cannot be replaced by another plan or scene");
    journey.interrupt();
    run(journey);
    const auto stopped = journey.report();
    require(
        stopped.phase == JourneyPhase::stopped && stopped.settledSlots == 1
            && !stopped.observations[0].owner && !stopped.observations[1].owner
            && stopped.observations[0].state.velocity == Vec3{}
            && stopped.observations[1].state.velocity == Vec3{}
            && stopped.observations[0].time > moving.observations[0].time,
        "interruption settles at the observed common boundary and leaves later slots unapplied");

    auto obstructed = scene.definition;
    const auto position = stopped.observations[1].state.position;
    const Vec3 half{.25, .25, .25};
    obstructed.obstacles.push_back(*Aabb::fromCorners(position - half, position + half));
    PreviewScene unsafeEdit(std::move(obstructed), builders, {1, 2}, scene.memory);
    require(journey.replaceScene(std::move(unsafeEdit), scene.profile) == EditIssue::collision
                && scene.scene.revision() == SourceRevision{1, 1}
                && journey.report().settledSlots == stopped.settledSlots,
            "a collision with the second observed body refuses the whole edit");
    auto noWork = scene.profile;
    noWork.physicalWork = 0;
    require(journey.replaceScene(std::move(safeEdit), noWork) == EditIssue::workLimit
                && scene.scene.revision() == SourceRevision{1, 1},
            "the edit cannot publish with an exhausted admission grant");
    require(journey.replaceScene(std::move(safeEdit), scene.profile) == EditIssue::none,
            "the safe scene publishes once the group is released");
    const auto edited = journey.report();
    require(edited.phase == JourneyPhase::idle && !journey.prepared(0) && !journey.prepared(1),
            "scene publication retires every old proposal");
    for (std::size_t i = 0; i < edited.memberCount; ++i) {
        const auto& before = stopped.observations[i];
        const auto& after = edited.observations[i];
        require(after.body.value == before.body.value && after.state == before.state
                    && after.time == before.time && after.version == before.version + 1
                    && after.source == SourceRevision{1, 2},
                "both original hosts publish the new revision without a teleport or clock reset");
    }
    prepare(journey);
    run(journey);
    const auto resumed = journey.report();
    require(
        resumed.phase == JourneyPhase::arrived
            && resumed.observations[0].time > stopped.observations[0].time && resumed.receipts[0]
            && resumed.receipts[0]->execution.revision > stopped.receipts[0]->execution.revision,
        "an explicit replan after the edit resumes the same hosts with fresh command identities");
}

void resourcesAndRevision() {
    Scene scene;
    scene.definition.obstacles.push_back(*Aabb::fromCorners({10, 10, 10}, {11, 11, 11}));
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 1}, scene.memory);
    scene.settings.transactionBytes = 0;
    CoordinatedJourney shortScratch(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(shortScratch);
    shortScratch.step();
    const auto refused = shortScratch.report();
    require(refused.phase == JourneyPhase::failed
                && refused.execution.movement == MovementStatus::memoryLimit
                && !refused.observations[0].owner && !refused.observations[1].owner,
            "zero scratch refuses the group before either departure");
    scene.settings.transactionBytes = 128 * 1024;
    CoordinatedJourney stale(scene.scene, scene.profile, scene.settings, scene.memory);
    prepare(stale);
    require(stale.report().phase == JourneyPhase::ready, "a schedule awaits publication");
    scene.definition.obstacles.clear();
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 2}, scene.memory);
    stale.step();
    const auto expired = stale.report();
    require(expired.phase == JourneyPhase::failed
                && expired.execution.movement == MovementStatus::stale && expired.physicalWork == 0
                && !expired.observations[0].owner && !expired.observations[1].owner,
            "a scene revision invalidates a copied schedule before effects");
}

void planningSlices() {
    Scene scene;
    scene.profile.searchExpansionsPerTick = 1;
    CoordinatedJourney journey(scene.scene, scene.profile, scene.settings, scene.memory);
    const auto start = journey.report();
    const auto expansions = [](const CoordinatedJourneyReport& value) {
        return value.routes[0].statistics.expansions + value.routes[1].statistics.expansions
               + value.calendar.statistics.expansions;
    };
    journey.plan();
    require(journey.report().phase == JourneyPhase::planning && expansions(journey.report()) == 0,
            "starting a request leaves search and physics for subsequent frames");
    bool calendarAdvanced = false;
    for (unsigned i = 0; i < 1000 && journey.report().phase == JourneyPhase::planning; ++i) {
        const auto before = journey.report();
        journey.step();
        const auto after = journey.report();
        require(expansions(after) >= expansions(before)
                    && expansions(after) - expansions(before) <= 1
                    && after.planningWork >= before.planningWork && after.physicalWork == 0,
                "one step consumes at most one expansion from the same attempt");
        for (std::size_t member = 0; member < start.memberCount; ++member)
            require(after.observations[member].state == start.observations[member].state
                        && after.observations[member].version == start.observations[member].version
                        && !after.observations[member].owner,
                    "planning cannot apply a host effect");
        if (after.calendar.status == SearchStatus::inProgress
            && after.calendar.statistics.expansions)
            calendarAdvanced = true;
    }
    require(journey.report().phase == JourneyPhase::ready && calendarAdvanced,
            "the window can observe calendar progress before a complete proposal");

    const auto beginCalendar = [](CoordinatedJourney& subject) {
        subject.plan();
        for (unsigned i = 0; i < 1000 && subject.report().phase == JourneyPhase::planning
                             && subject.report().calendar.statistics.expansions == 0;
             ++i)
            subject.step();
        const auto report = subject.report();
        require(report.phase == JourneyPhase::planning
                    && report.calendar.statistics.expansions == 1,
                "a live calendar has completed its first expansion");
        return report;
    };
    CoordinatedJourney cancelled(scene.scene, scene.profile, scene.settings, scene.memory);
    const auto before = beginCalendar(cancelled);
    cancelled.interrupt();
    cancelled.step();
    const auto after = cancelled.report();
    require(after.phase == JourneyPhase::stopped && after.calendar.status == SearchStatus::cancelled
                && after.planningWork == before.planningWork && after.physicalWork == 0,
            "cancelling a live query applies no effects and spends no additional work");

    CoordinatedJourney cancelledRoute(scene.scene, scene.profile, scene.settings, scene.memory);
    cancelledRoute.plan();
    cancelledRoute.step();
    cancelledRoute.interrupt();
    require(cancelledRoute.report().phase == JourneyPhase::stopped
                && cancelledRoute.report().routes[0].status == SearchStatus::cancelled,
            "cancelling a route reports the terminal status of the active search");

    CoordinatedJourney stale(scene.scene, scene.profile, scene.settings, scene.memory);
    CoordinatedJourney staleCalendar(scene.scene, scene.profile, scene.settings, scene.memory);
    const auto oldCalendar = beginCalendar(staleCalendar);
    stale.plan();
    stale.step();
    require(stale.report().routes[0].status == SearchStatus::inProgress
                && stale.report().phase == JourneyPhase::planning,
            "first route is retained between steps");
    scene.scene =
        PreviewScene(scene.definition, {scene.ground, scene.volume}, {1, 2}, scene.memory);
    stale.step();
    staleCalendar.step();
    require(stale.report().phase == JourneyPhase::failed
                && stale.report().execution.movement == MovementStatus::stale
                && stale.report().routes[0].status == SearchStatus::stale
                && stale.report().physicalWork == 0,
            "revision fences a live provider query before the next search slice");
    const auto expired = staleCalendar.report();
    require(expired.phase == JourneyPhase::failed && expired.calendar.status == SearchStatus::stale
                && expired.planningWork == oldCalendar.planningWork && expired.physicalWork == 0,
            "revision retires a live calendar before it can reuse prepared inputs");
}

void windowControls() {
    Scene scene;
    auto authored = defaultCoordinatedPreview();
    authored.origin = {100, 200, 300};
    const SceneBuilders builders{scene.ground, scene.volume};
    scene.scene = PreviewScene(authored, builders, {1, 1}, scene.memory);
    const auto coordination = defaultCoordinationSettings();
    CoordinatedControl control(scene.scene, builders, scene.profile, coordination, scene.memory);
    const auto frame = scene.profile.physicalStep;
    require(control.request(JourneyAction::planForward) && !control.request(JourneyAction::play),
            "one inspector intent is queued per frame");
    control.frame(0);
    for (unsigned i = 0; i < 1000 && control.report().phase == JourneyPhase::planning; ++i)
        control.frame(0);
    require(
        control.report().phase == JourneyPhase::ready && control.view().companion
            && !control.view().prediction.empty() && !control.view().companionPrediction.empty()
            && control.view().observation.state.position == authored.spawn + authored.origin
            && control.view().companion->state.position
                   == coordination.secondSpawn + authored.origin,
        "the inspector borrows both proposed guides and both observed positions in display coordinates");
    require(control.request(JourneyAction::step), "step is available for a prepared group");
    control.frame(0);
    require(control.report().phase == JourneyPhase::executing && !control.report().playing
                && (control.report().coordination->moving[0]
                    || control.report().coordination->moving[1]),
            "a single inspector step opens a slot without enabling playback");
    const auto paused = control.view().observation;
    control.frame(frame);
    require(control.view().observation.version == paused.version,
            "a paused frame does not advance physical time or receipts");

    authored.obstacles.clear();
    require(control.requestEdit(authored, control.settings()),
            "inspector can queue an edit in flight");
    control.frame(frame);
    require(control.editReport().phase == EditPhase::waitingForStop
                && control.editReport().revision == SourceRevision{1, 1},
            "the staged edit waits for physical release in the old scene");
    for (unsigned i = 0; i < 1000 && control.report().pending; ++i)
        control.frame(frame);
    const auto edited = control.view();
    require(control.editReport().phase == EditPhase::published
                && control.editReport().revision == SourceRevision{1, 2}
                && control.report().phase == JourneyPhase::idle && !edited.observation.owner
                && !edited.companion->owner && edited.observation.time > paused.time
                && edited.observation.time == edited.companion->time && edited.prediction.empty()
                && edited.companionPrediction.empty(),
            "publication preserves the stopped observations and clears both old guides");
}
}

int main(int argc, char** argv) {
    try {
        const std::string_view mode = argc >= 2 ? argv[1] : "";
        if (mode == "subgroup-shared" || mode == "subgroup-unshared") {
            unsigned repetitions{};
            if (argc != 3)
                return 2;
            const std::string_view input(argv[2]);
            const auto parsed =
                std::from_chars(input.data(), input.data() + input.size(), repetitions);
            if (parsed.ec != std::errc{} || parsed.ptr != input.data() + input.size()
                || !repetitions)
                return 2;
            for (unsigned trial = 0; trial < repetitions; ++trial)
                subgroupJourney(mode == "subgroup-shared");
            return 0;
        }
        if (argc != 2)
            return 2;
        if (mode == "crossing")
            crossing();
        else if (mode == "mixed-passage")
            mixedGroup(MixedGroupCase::passage);
        else if (mode == "mixed-air-hold")
            mixedGroup(MixedGroupCase::airHold);
        else if (mode == "mixed-conflict")
            mixedGroup(MixedGroupCase::conflict);
        else if (mode == "mixed-support")
            mixedGroup(MixedGroupCase::support);
        else if (mode == "mixed-quota")
            mixedGroup(MixedGroupCase::quota);
        else if (mode == "mixed-smoothing")
            mixedGroup(MixedGroupCase::smoothing);
        else if (mode == "mixed-smoothing-conflict")
            mixedGroup(MixedGroupCase::smoothingConflict);
        else if (mode == "mixed-smoothing-quota")
            mixedGroup(MixedGroupCase::smoothingQuota);
        else if (mode == "mixed-smoothing-horizon")
            mixedGroup(MixedGroupCase::smoothingHorizon);
        else if (mode == "mixed-itineraries")
            mixedItineraries(MixedItinerariesCase::travel);
        else if (mode == "mixed-itineraries-reorder")
            mixedItineraries(MixedItinerariesCase::reorder);
        else if (mode == "mixed-itineraries-blocked")
            mixedItineraries(MixedItinerariesCase::blocked);
        else if (mode == "mixed-itineraries-slots")
            mixedItineraries(MixedItinerariesCase::slots);
        else if (mode == "mixed-itineraries-transaction")
            mixedItineraries(MixedItinerariesCase::transaction);
        else if (mode == "mixed-joint")
            jointMixed(JointMixedCase::travel);
        else if (mode == "mixed-joint-crossing")
            jointMixed(JointMixedCase::crossing);
        else if (mode == "mixed-joint-timing")
            jointMixed(JointMixedCase::timing);
        else if (mode == "mixed-joint-profile")
            jointMixed(JointMixedCase::timing, true);
        else if (mode == "mixed-joint-decimal")
            jointMixed(JointMixedCase::timingDecimal);
        else if (mode == "mixed-joint-hold-conflict")
            jointMixed(JointMixedCase::holdConflict);
        else if (mode == "mixed-joint-transaction")
            jointMixed(JointMixedCase::transaction);
        else if (mode == "mixed-joint-edit")
            jointMixed(JointMixedCase::edit);
        else if (mode == "timeline-junction")
            staggeredTimeline(TimelineCase::junction);
        else if (mode == "timeline-conflict")
            staggeredTimeline(TimelineCase::conflict);
        else if (mode == "timeline-quota")
            staggeredTimeline(TimelineCase::quota);
        else if (mode == "timeline-clock")
            staggeredTimeline(TimelineCase::clock);
        else if (mode == "blocked")
            blocked();
        else if (mode == "simultaneous-crossing")
            simultaneousCrossing(false);
        else if (mode == "simultaneous-fallback")
            simultaneousCrossing(true);
        else if (mode == "simultaneous-unshared") {
            simultaneousCrossing(false, false);
            simultaneousCrossing(true, false);
        } else if (mode == "simultaneous-blocked")
            blocked(true);
        else if (mode == "interruption")
            interruption();
        else if (mode == "resources")
            resourcesAndRevision();
        else if (mode == "planning")
            planningSlices();
        else if (mode == "controls")
            windowControls();
        else if (mode == "ground-crossing")
            groundCrossing(false);
        else if (mode == "rolling-ground") {
            horizonRefusal();
            GroundScene fixture;
            rollingArrival(fixture.scene, fixture.profile, fixture.options);
        } else if (mode == "rolling-volume") {
            Scene fixture;
            fixture.scene = PreviewScene(defaultCoordinatedPreview(),
                                         {fixture.ground, fixture.volume},
                                         {1, 2},
                                         fixture.memory);
            rollingArrival(fixture.scene,
                           coordinatedJourneySettings(fixture.profile),
                           defaultCoordinationSettings());
        } else if (mode == "rolling-boundary")
            rollingBoundary();
        else if (mode == "rolling-refused")
            blocked(true, true);
        else if (mode.starts_with("three-"))
            threeAgents(mode);
        else if (mode == "subgroup")
            subgroupJourney();
        else if (mode == "larger-groups")
            largerGroups();
        else if (mode == "larger-ground")
            largerGroundGroup();
        else if (mode == "larger-ground-recovery") {
            largerGroundRecovery(false);
            largerGroundRecovery(true);
        } else if (mode == "larger-ground-refusals")
            largerGroundRefusals();
        else if (mode == "ground-interruption")
            groundCrossing(true);
        else if (mode == "ground-refusals")
            groundRefusals();
        else if (mode == "ground-edits")
            groundEdits();
        else if (mode == "recovery-volume" || mode == "recovery-decimal") {
            Scene scene;
            recovery(scene.scene,
                     scene.profile,
                     scene.settings,
                     RecoveryCase::arrival,
                     mode == "recovery-decimal" ? std::optional{.05} : std::nullopt);
        } else if (mode == "recovery-ground" || mode == "recovery-cancelled"
                   || mode == "recovery-refused" || mode == "recovery-quota") {
            GroundScene scene;
            const auto test = mode == "recovery-cancelled" ? RecoveryCase::cancelled
                              : mode == "recovery-refused" ? RecoveryCase::refused
                              : mode == "recovery-quota"   ? RecoveryCase::quota
                                                           : RecoveryCase::arrival;
            recovery(scene.scene, scene.profile, scene.options, test);
            if (test == RecoveryCase::refused)
                recovery(scene.scene, scene.profile, scene.options, test, .05);
        } else
            return 2;
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "coordinated Studio: %s\n", error.what());
        return 1;
    }
}
