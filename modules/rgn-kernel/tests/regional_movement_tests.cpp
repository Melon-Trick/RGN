// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/mission/robot.h>
#include <rgn/mission/robot_regional.h>
#include <rgn/motion/coordination.h>
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/coordination_permit.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/coordination_schedule.h>
#include <rgn/planning/regional_movement.h>
#include "support/tracking_resource.h"
#include "support/robot_replay.h"
#include <chrono>
#include <ctime>
#include <vector>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {
using namespace rgn;
using Status = SearchSourceStatus;
using rgn_tests::TrackingResource;
constexpr std::uint64_t credits = 10000;
constexpr std::size_t bytes = 1 << 17;
constexpr MovementBody body{1};
constexpr SourceRevision firstRegion{2, 1}, secondRegion{3, 1}, windowRevision{4, 1};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

struct Region final : MovementSource {
    SourceRevision version;
    MovementState anchor;
    Region*& slot;
    bool scratch;

    Region(SourceRevision revision, MovementState anchor, Region*& slot, bool scratch)
        : version(revision), anchor(anchor), slot(slot), scratch(scratch) {
        slot = this;
    }
    ~Region() override {
        slot = nullptr;
    }
    SourceRevision revision() const noexcept override {
        return version;
    }
    MovementNodeResult state(SearchState id, WorkContext& context) override {
        if (!context.work.consume(1))
            return {Status::workLimit, {}};
        if (scratch)
            (void)context.memory.allocate(64);
        return id.value == 0 ? MovementNodeResult{Status::ready, anchor}
                             : MovementNodeResult{Status::invalid, {}};
    }
    Status expand(SearchState id, MovementTransitionSink&, WorkContext& context) override {
        return !context.work.consume(1) ? Status::workLimit
               : id.value == 0          ? Status::ready
                                        : Status::invalid;
    }
    MovementLookup describe(SearchAction, WorkContext&) override {
        return {Status::invalid, {}};
    }
};

struct Provider final : RegionalMovementProvider {
    std::array<Region*, 4> live{};
    std::size_t loads{};
    std::optional<SourceRevision> absent;
    bool missingSecond{}, invalidateFirst{}, badBounds{}, scratch{}, resting{};

    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        ++loads;
        if (!work.consume(1))
            return {Status::workLimit, {}};
        const auto index = (revision.identity - firstRegion.identity) % 2;
        const bool second = index == 1;
        if ((second && missingSecond) || absent == revision)
            return {Status::missingData, {}};
        if (second && invalidateFirst && live[0])
            ++live[0]->version.revision;
        const auto spare = std::ranges::find(live, nullptr);
        require(spare != live.end(), "at most four live region objects");
        auto& slot = live[index] ? *spare : live[index];
        const double origin = 6 + 2 * static_cast<double>(revision.identity);
        const Vec3 local{.5, .5, .5};
        auto region = std::allocate_shared<Region>(
            std::pmr::polymorphic_allocator<Region>(&memory),
            SourceRevision{revision.identity, 1},
            MovementState{
                local, resting ? Vec3{} : Vec3{1, 0, 0}, MovementSupport{revision.identity - 1}, 7},
            slot,
            scratch);
        const auto bounds = *Aabb::fromCorners({origin, 0, 0}, {origin + 1, 1, 1});
        return {Status::ready,
                LoadedMovementRegion{std::move(region), bounds, {origin, 0, badBounds ? 3. : 0.}}};
    }
};

struct World final : MovementWorld {
    SourceRevision version{9, 1};
    std::size_t sweeps{};
    bool blocked{};
    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        if (!context.work.consume(1))
            return {MovementStatus::workLimit,
                    MovementRefusal::none,
                    MovementCoverage::endpoints,
                    revision()};
        ++sweeps;
        const auto& request = candidate.request();
        const auto bounds = trajectory.bounds(0, trajectory.duration());
        require(request.body.value == body.value
                    && request.terminal.velocity == request.initial.velocity
                    && request.initial.support && request.terminal.support
                    && request.terminal.support->value == request.initial.support->value + 1
                    && request.initial.hostState == 7 && request.terminal.hostState == 7,
                "full endpoint states and body reach the validator");
        require(bounds.status == MovementStatus::ready && bounds.bounds
                    && bounds.bounds->classify(request.initial.position + Vec3{1, 0, 0})
                           == PointRelation::inside,
                "whole crossing lies inside a trajectory enclosure");
        return {blocked ? MovementStatus::refused : MovementStatus::ready,
                blocked ? MovementRefusal::collision : MovementRefusal::none,
                MovementCoverage::wholeMovement,
                revision()};
    }
};

RegionalMovementRequest request(bool open = true) {
    auto model = MovementBuilder()
                     .kinematics({4, 4, 4, 2}, MovementMetric::spatial)
                     .objective({1, 0, 0})
                     .contacts(MovementContact::endpointSupport, EndpointSupport::any)
                     .velocityTransfer(std::nullopt)
                     .controlAcceleration(std::nullopt)
                     .build({5, 1});
    require(bool(model.model), "port model");
    return {{firstRegion, {0}},
            {secondRegion, {0}},
            open ? std::optional(RegionalMovementPort{{0}, {0}, std::move(model.model), 2})
                 : std::nullopt,
            body,
            windowRevision};
}

NavigationBuild plan(RegionalMovementWindow window,
                     MovementWorld& world,
                     WorkBudget& work,
                     std::pmr::memory_resource& memory,
                     MovementBody actor = body) {
    const NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                      {64, 256, bytes},
                                      {4096, 1e-10, 1e-10},
                                      {8, bytes, bytes},
                                      {1e-10, 1e-10, 0, 1, 4096},
                                      bytes};
    auto configuration = NavigationConfigurationBuilder()
                             .common(settings, {6, 1})
                             .requestPolicy({})
                             .resolve({7, 1}, 256);
    require(bool(configuration.configuration), "valid navigation configuration");
    SearchRegistry registry;
    return NavigationBuilder()
        .configuration(*configuration.configuration)
        .body(actor, world)
        .search(registry)
        .buildRegional(std::move(window), work, memory);
}

struct HostPermit {
    SourceRevision identity, from, to;
    MovementState frontier;
};
struct Host {
    MovementObservation observed;
    SourceRevision currentWindow;
    std::optional<HostPermit> permit;
    bool armed{};
    CoordinationPermitRegistration* registration{};
    WorkBudget* proofWork{};
    double brakingAcceleration{};

    ExecutionReceipt apply(const MovementCommand& command) {
        const auto token = command.regionalContinuation();
        const auto coordination = command.coordination();
        const bool transfer = token && command.kind() == MovementCommandKind::transition;
        if (token
            && (!permit || token != permit->identity || currentWindow != permit->from
                || (transfer && !armed)))
            return {command.execution(),
                    command.sequence(),
                    ExecutionReceiptStatus::declined,
                    {ExecutionIssue::movementFailure, MovementStatus::unsupported},
                    observed};
        if (command.kind() != MovementCommandKind::interrupt
            && command.regionalRevision() != (transfer ? permit->to : currentWindow))
            return {command.execution(),
                    command.sequence(),
                    ExecutionReceiptStatus::declined,
                    {ExecutionIssue::movementFailure, MovementStatus::stale},
                    observed};
        require(command.before().version == observed.version
                    && command.before().body.value == body.value,
                "host binds the atomic check to the observation and body");
        const auto& movement = command.candidate().request();
        if (transfer) {
            require(observed.owner == command.execution() && observed.state == permit->frontier
                        && movement.initial == observed.state,
                    "permit admits the exact moving frontier");
            if (coordination) {
                require(registration && proofWork, "the host owns the coordinated registration");
                const auto committed = registration->commit(command, observed, *proofWork);
                if (committed != MovementStatus::ready)
                    return {command.execution(),
                            command.sequence(),
                            ExecutionReceiptStatus::declined,
                            {ExecutionIssue::movementFailure, committed},
                            observed};
            }
            currentWindow = permit->to;
            armed = false;
        } else if (command.kind() == MovementCommandKind::begin) {
            require(!observed.owner && observed.state == movement.initial, "fresh physical grant");
            observed.owner = command.execution();
        } else if (command.kind() == MovementCommandKind::interrupt) {
            require(observed.owner == command.execution() && !command.regionalRevision(),
                    "stop uses the current physical grant regardless of region revision");
            if (armed) {
                require(observed.state == permit->frontier,
                        "braking starts at the confirmed moving frontier");
                // Unit-duration constant deceleration along the corridor.
                // The preflight reserves this half-unit inside the shared tile.
                observed.state.position = observed.state.position + observed.state.velocity * .5;
                observed.time += 1;
                armed = false;
            } else if (brakingAcceleration > 0) {
                const auto duration = observed.state.velocity.length() / brakingAcceleration;
                observed.state.position =
                    observed.state.position + observed.state.velocity * (duration / 2);
                observed.time += duration;
            }
            observed.state.velocity = {};
            observed.owner.reset();
        } else {
            require(command.kind() == MovementCommandKind::advance
                        && observed.owner == command.execution(),
                    "same physical grant");
            require(!coordination || (registration && registration->matches(command, observed)),
                    "coordinated advances stay within the committed phase");
            if (token) {
                const auto stop = movement.terminal.position + movement.terminal.velocity * .5;
                const auto tileEnd = std::floor(movement.terminal.position.x) + 1;
                require(command.phaseFinal() && !command.final()
                            && movement.terminal == permit->frontier
                            && movement.terminal.velocity == Vec3{1, 0, 0} && stop.x <= tileEnd
                            && movement.terminal.support,
                        "host verifies a supported braking branch before crossing the frontier");
                armed = true;
            }
            // Independent cubic integration in the fixed clock of the fixture.
            const auto u = command.end() / movement.duration;
            const auto u2 = u * u, u3 = u2 * u;
            const auto displacement = movement.terminal.position - movement.initial.position;
            const auto v0 = movement.initial.velocity, v1 = movement.terminal.velocity;
            const auto position = movement.initial.position + displacement * (3 * u2 - 2 * u3)
                                  + v0 * (movement.duration * (u3 - 2 * u2 + u))
                                  + v1 * (movement.duration * (u3 - u2));
            const auto velocity = displacement * ((6 * u - 6 * u2) / movement.duration)
                                  + v0 * (3 * u2 - 4 * u + 1) + v1 * (3 * u2 - 2 * u);
            observed.state = {position,
                              velocity,
                              command.phaseFinal() ? movement.terminal.support : std::nullopt,
                              movement.initial.hostState};
            observed.time += command.end() - command.begin();
        }
        ++observed.version;
        if (coordination && command.phaseFinal())
            require(registration->complete(command, observed, 0, 0),
                    "physically completed phase settles its coordinated registration");
        if (command.final())
            observed.owner.reset();
        return {command.execution(),
                command.sequence(),
                ExecutionReceiptStatus::applied,
                {},
                observed,
                coordination,
                command.regionalRevision(),
                token};
    }
};

void passage() {
    Provider provider;
    TrackingResource memory;
    WorkBudget work(credits);
    auto built = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
    require(built.status == Status::ready && built.window && provider.loads == 2,
            "two regions loaded exactly once");
    auto& window = *built.window;
    World world;
    require(window.endpoints().request.initial.position == Vec3{10.5, .5, .5}
                && window.endpoints().request.terminal.position == Vec3{12.5, .5, .5},
            "local IDs resolved in the common frame");
    auto journey = plan(std::move(window), world, work, memory);
    require(journey.plan && journey.plan->advance(32).search.status == SearchStatus::found
                && journey.plan->prepared() && journey.plan->prepared()->phases().size() == 1
                && world.sweeps >= 2,
            "physical link passes search and sequence preparation");
    require(!journey.plan->takeSequence(), "regional sequence cannot detach its live leases");
    const auto endpoints = journey.plan->prepared()->request();
    auto execution = journey.plan->execution({10, 1});
    require(execution && provider.live[0] && provider.live[1], "authority owns both regions");
    Host host{{body, world.revision(), 1, 0, endpoints.initial, {}}, windowRevision};
    for (int tick = 0; tick < 3; ++tick) {
        auto proposed = execution->propose(host.observed, 1);
        require(proposed.command && proposed.command->regionalRevision() == windowRevision,
                "regional command carries the guarded revision");
        auto applied = host.apply(*proposed.command);
        if (proposed.command->final()) {
            auto unresolved = applied;
            unresolved.status = ExecutionReceiptStatus::unknown;
            require(execution->acknowledge(unresolved).event == ExecutionEvent::awaitingReceipt
                        && provider.live[0] && provider.live[1] && !execution->arrival(),
                    "unknown final receipt retains authority and both regions");
            unresolved = applied;
            unresolved.regionalRevision.reset();
            require(execution->acknowledge(unresolved).event == ExecutionEvent::awaitingReceipt
                        && execution->pending() && !execution->arrival(),
                    "applied receipt without the checked region does not settle effects");
        }
        execution->acknowledge(applied);
    }
    require(execution->arrival() && execution->arrival()->state == endpoints.terminal
                && !execution->arrival()->owner && !provider.live[0] && !provider.live[1],
            "observed arrival releases the window and preserves nonzero velocity");
    world.blocked = true;
    ++world.version.revision;
    built = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
    require(bool(built.window), "blocked window loaded");
    auto refused = plan(std::move(*built.window), world, work, memory);
    require(refused.plan && refused.plan->advance(32).search.status == SearchStatus::noPath
                && !refused.plan->prepared(),
            "a declared port does not bypass physical refusal");
}

void coverage() {
    Provider provider;
    TrackingResource memory;
    WorkBudget work(credits);
    provider.missingSecond = true;
    auto built = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
    require(built.status == Status::missingData && !built.window && memory.live == 0,
            "missing destination releases loaded origin and remains distinct from closure");
    provider.missingSecond = false;
    provider.badBounds = true;
    built = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
    require(built.status == Status::invalid && !built.window && memory.live == 0,
            "mismatched world bounds refuse the selected anchor");
    provider.badBounds = false;
    built = RegionalMovementWindow::build(provider, request(false), bytes, work, memory);
    require(built.status == Status::ready && built.window, "known closed window is a valid graph");
    World world;
    auto journey = plan(std::move(*built.window), world, work, memory);
    require(journey.plan && journey.plan->advance(32).search.status == SearchStatus::noPath
                && world.sweeps == 0,
            "known closed port has no candidate and proves no path");
}

void revisions() {
    Provider provider;
    TrackingResource memory;
    WorkBudget work(credits);
    auto outdated = request();
    ++outdated.terminal.region.revision;
    auto built = RegionalMovementWindow::build(provider, outdated, bytes, work, memory);
    require(built.status == Status::stale && !built.window && memory.live == 0,
            "wrong revision returned by provider does not publish a window");
    provider.invalidateFirst = true;
    built = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
    require(built.status == Status::stale && !built.window && memory.live == 0,
            "origin changed while loading destination");
    provider.invalidateFirst = false;
    built = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
    require(built.status == Status::ready && built.window, "coherent regions loaded");
    World world;
    auto journey = plan(std::move(*built.window), world, work, memory);
    require(bool(journey.plan), "plan borrows coherent window");
    ++provider.live[1]->version.revision;
    const auto report = journey.plan->advance(32);
    require(report.phase == NavigationPhase::failed
                && report.problem.issue == NavigationIssue::stale && world.sweeps == 0,
            "revision change interrupts search before physical effects");
    require(!provider.live[0] && !provider.live[1], "stale planning releases the window");

    const auto prepare = [&] {
        auto loaded = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
        require(bool(loaded.window), "reload fresh regions");
        auto result = plan(std::move(*loaded.window), world, work, memory);
        require(result.plan && result.plan->advance(32).phase == NavigationPhase::ready,
                "new planning window prepared");
        return result;
    };
    journey = prepare();
    ++provider.live[1]->version.revision;
    require(!journey.plan->execution({10, 1})
                && journey.plan->report().problem.issue == NavigationIssue::stale
                && !provider.live[0] && !provider.live[1],
            "revision change after planning refuses admission");

    journey = prepare();
    Host host{{body, world.revision(), 1, 0, journey.plan->prepared()->request().initial, {}},
              windowRevision};
    auto execution = journey.plan->execution({10, 2});
    require(bool(execution), "new authority transferred");
    auto command = execution->propose(host.observed, 1);
    require(bool(command.command), "new begin command");
    execution->acknowledge(host.apply(*command.command));
    ++provider.live[1]->version.revision;
    ++host.currentWindow.revision;
    require(!execution->propose(host.observed, 1).command
                && execution->report().phase == ExecutionPhase::needsInterruption
                && provider.live[0] && provider.live[1],
            "stale active motion must settle the physical grant");
    command = execution->propose(host.observed, 1);
    require(command.command && command.command->kind() == MovementCommandKind::interrupt,
            "stale motion still permits interruption");
    require(execution->acknowledge(host.apply(*command.command)).event
                    == ExecutionEvent::interrupted
                && !execution->arrival() && !provider.live[0] && !provider.live[1],
            "applied stop releases the stale regions without claiming an arrival");

    journey = prepare();
    Host replacement{
        {body, world.revision(), 1, 0, journey.plan->prepared()->request().initial, {}},
        windowRevision};
    auto unsubmitted = journey.plan->execution({10, 3});
    require(bool(unsubmitted), "authority ready for host admission test");
    command = unsubmitted->propose(replacement.observed, 1);
    require(bool(command.command), "command proposed while region is current");
    ++replacement.currentWindow.revision;
    require(unsubmitted->acknowledge(replacement.apply(*command.command)).event
                    == ExecutionEvent::declined
                && replacement.observed.version == 1 && !replacement.observed.owner
                && !provider.live[0] && !provider.live[1],
            "host rejects a changed regional revision before applying effects");

    journey = prepare();
    auto unstarted = journey.plan->execution({10, 4});
    require(unstarted
                && unstarted->requestInterruption().event == ExecutionEvent::interruptionRequested
                && provider.live[0] && provider.live[1],
            "unstarted interruption does not invoke region destruction callbacks");
    require(!unstarted->propose(replacement.observed, 1).command && !provider.live[0]
                && !provider.live[1],
            "the next outer operation reclaims the cancelled window");
}

void resources() {
    Provider provider;
    provider.scratch = true;
    TrackingResource memory;
    WorkBudget work(credits);
    auto built = RegionalMovementWindow::build(provider, request(), bytes, work, memory);
    const auto used = built.statistics.work;
    const auto resident = built.statistics.residentBytes;
    require(built.status == Status::ready && built.window && used == work.used() && resident > 0
                && resident == memory.live && memory.peak <= bytes
                && built.statistics.peakBytes > resident,
            "both leases are accounted and anchor scratch is reclaimed");
    built.window.reset();
    require(memory.live == 0 && !provider.live[0] && !provider.live[1],
            "release retires both regions before their memory resource");
    WorkBudget shortWork(used - 1);
    built = RegionalMovementWindow::build(provider, request(), bytes, shortWork, memory);
    require(built.status == Status::workLimit && !built.window && memory.live == 0,
            "work refusal unwinds all allocations");
    WorkBudget ample(credits);
    built = RegionalMovementWindow::build(provider, request(), resident - 1, ample, memory);
    require(built.status == Status::memoryLimit && !built.window && memory.live == 0,
            "shared quota prevents allocating both region payloads");
    WorkBudget scratchWork(credits);
    built = RegionalMovementWindow::build(provider, request(), resident, scratchWork, memory);
    require(built.status == Status::memoryLimit && !built.window && memory.live == 0
                && built.statistics.peakBytes == resident,
            "temporary anchor lookup shares the cap and retires both regions on refusal");
}

// Match the Java declared-node fixture with the existing translated provider.
// Both integrations consume the same supported, constant-velocity crossings.
struct RelayGraph final : RegionalRouteTopology {
    std::uint64_t goal;
    RegionalMovementPort model{*request().port};
    bool closed{};
    explicit RelayGraph(std::uint64_t goal) : goal(goal) {}
    SourceRevision revision() const noexcept override {
        return {3, 1};
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        return {Status::ready, state.value == goal, 0};
    }
    Status expand(SearchState state, SearchTransitionSink& sink, WorkContext&) override {
        if (state.value < goal && !(closed && state.value == 1))
            (void)sink.offer({{state.value + 1}, {1}, 1, 0});
        return Status::ready;
    }
    RegionalRouteAnchor anchor(SearchState state, WorkContext&) override {
        return {Status::ready,
                RegionalMovementAnchor{{firstRegion.identity + state.value, 1}, {0}}};
    }
    RegionalRouteLink
    link(SearchState from, SearchState to, SearchAction action, WorkContext&) override {
        require(from.value < goal && to.value == from.value + 1 && action == SearchAction{1},
                "linear relay graph");
        return {Status::ready, model};
    }
};

enum class StreamCase {
    ready,
    delayed,
    missing,
    closed,
    collision,
    gap,
    quota
};

struct RelayEffect {
    MovementCommandKind kind;
    SourceRevision execution, window;
    std::optional<SourceRevision> continuation;
    std::uint64_t sequence, version;
    MovementState state;
    double time;
    std::optional<SourceRevision> owner;
    friend bool operator==(const RelayEffect&, const RelayEffect&) = default;
};

struct RelayRobot final : RobotHost, MovementCommandTarget {
    std::shared_ptr<RelayGraph> graph;
    std::shared_ptr<World> world = std::make_shared<World>();
    std::shared_ptr<Provider> provider = std::make_shared<Provider>();
    Host driver;
    std::size_t requests{}, peak{}, loadLimit = bytes;
    std::vector<RelayEffect> effects;
    std::optional<MissionActionTicket> ticket;
    bool publish{};
    explicit RelayRobot(std::uint64_t count, StreamCase mode)
        : graph(std::make_shared<RelayGraph>(count)),
          driver{{body, world->revision(), 1, 0, endpoint(0), {}}, windowRevision} {
        driver.brakingAcceleration = 6;
        if (mode == StreamCase::delayed)
            provider->absent = SourceRevision{4, 1};
        if (mode == StreamCase::gap)
            provider->absent = SourceRevision{5, 1};
        if (mode == StreamCase::missing)
            provider->absent = secondRegion;
        if (mode == StreamCase::quota)
            loadLimit = 1;
        graph->closed = mode == StreamCase::closed;
        world->blocked = mode == StreamCase::collision;
    }
    MovementObservation observe(MovementBody, WorkContext&) override {
        return driver.observed;
    }
    ExecutionReceipt submit(const MovementCommand& command, WorkContext&) override {
        require(command.sequence() == effects.size() + 1
                    && command.execution() == SourceRevision{53, 1}
                    && command.regionalRevision().has_value()
                           == (command.kind() != MovementCommandKind::interrupt)
                    && command.end() - command.begin() <= .25,
                "ordered regional command");
        const auto receipt = driver.apply(command);
        require(receipt.status == ExecutionReceiptStatus::applied,
                "apply exact authorized crossing");
        const auto& o = driver.observed;
        effects.push_back({command.kind(),
                           command.execution(),
                           command.regionalRevision().value_or(SourceRevision{}),
                           command.regionalContinuation(),
                           command.sequence(),
                           o.version,
                           o.state,
                           o.time,
                           o.owner});
        return receipt;
    }
    ExecutionReceipt reconcile(SourceRevision, std::uint64_t, WorkContext&) override {
        throw std::runtime_error("unexpected lost regional receipt");
    }
    void requestRegion(const RobotRegionalDemand& demand, WorkContext&) override {
        require(ticket && *ticket == demand.ticket && demand.body.value == body.value
                    && demand.world == world->revision() && demand.topology == graph->revision()
                    && provider->absent == demand.region,
                "request exactly the absent region");
        ++requests;
        if (demand.region != SourceRevision{5, 1}) {
            publish = demand.region == SourceRevision{4, 1};
            require(!driver.observed.owner
                        && demand.priority.reason == RegionalDemandReason::brakingReserve,
                    "missing departure remains urgent");
        } else {
            require(driver.observed.owner
                        && demand.priority.reason == RegionalDemandReason::prefetch
                        && demand.priority.usefulTime > 0,
                    "moving prefetch has reserve");
        }
    }
    void restore(const RobotTraceTick& input) {
        require(input.events.empty() != publish, "publication follows the corresponding demand");
        if (publish) {
            require(input.events.size() == 1 && input.events.front() == std::byte{1},
                    "publish missing lease");
            provider->absent.reset();
            publish = false;
        }
        driver.observed = input.observation;
    }
    static MovementState endpoint(std::uint64_t index) {
        return {{10.5 + 2 * static_cast<double>(index), .5, .5},
                {1, 0, 0},
                MovementSupport{1 + index},
                7};
    }
    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        return {DecisionStatus::ready, ConditionTruth::trueValue};
    }
    RobotNavigationInput
    resolveNavigation(const MissionActionOrder& order, MovementBody, WorkContext&) override {
        require(!ticket && order.input == MissionValue{std::int64_t(graph->goal)},
                "one fixed destination");
        ticket = order.ticket;
        auto route = std::make_shared<RobotRegionalRoute>(RobotRegionalRoute{
            graph, provider, {0}, {graph->goal}, {4096, loadLimit}, 2, 1, .25, .25});
        return {DecisionStatus::ready,
                RobotNavigationRequest{world,
                                       {},
                                       driver.observed,
                                       {endpoint(0), {}},
                                       {endpoint(graph->goal), {}},
                                       {windowRevision, graph->revision(), {64, 1}},
                                       53,
                                       {},
                                       route}};
    }
    bool permitRegional(const RobotRegionalHandoff& handoff,
                        RobotRegionalPermit& reply,
                        WorkContext&) override {
        reply = {handoff, {60, handoff.successor.revision}};
        driver.permit =
            HostPermit{reply.identity, handoff.current, handoff.successor, handoff.frontier};
        return true;
    }
};

using Clock = std::chrono::steady_clock;
struct RelayResult {
    std::vector<RelayEffect> effects;
    std::size_t peak{}, loads{}, demands{};
    std::uint64_t planningWork{}, executionWork{};
    NavigationProblem problem{};
    void emit(std::uint64_t count, const char* family) const {
        for (const auto& e : effects) {
            const auto* kind = e.kind == MovementCommandKind::interrupt    ? "INTERRUPT"
                               : e.kind == MovementCommandKind::begin      ? "BEGIN"
                               : e.kind == MovementCommandKind::transition ? "TRANSITION"
                                                                           : "ADVANCE";
            std::printf(
                "%s %llu %s %llu %llu %llu %llu %llu %.6f %.6f %.6f %llu %d\n",
                family,
                static_cast<unsigned long long>(count),
                kind,
                static_cast<unsigned long long>(e.sequence),
                static_cast<unsigned long long>(e.execution.identity),
                static_cast<unsigned long long>(e.window.revision),
                static_cast<unsigned long long>(e.continuation ? e.continuation->revision : 0),
                static_cast<unsigned long long>(e.version),
                e.time,
                e.state.position.x,
                e.state.velocity.x,
                static_cast<unsigned long long>(e.state.support ? e.state.support->value : 0),
                int(!e.owner));
        }
    }
};

enum class Pilot {
    automatic,
    explicitDriver,
    replay
};

RelayResult streamRun(std::uint64_t count,
                      StreamCase mode,
                      Pilot pilot,
                      std::span<std::byte> storage,
                      std::size_t& length,
                      bool measure = false) {
    auto host = std::make_shared<RelayRobot>(count, mode);
    TrackingResource resource;
    WorkBudget grant(1 << 24), physicalGrant(1 << 24);
    WorkContext context{grant, resource}, physical{physicalGrant, resource};
    const auto cpu = std::clock();
    const auto start = Clock::now();
    auto first = start, motion = start;
    RobotJourneyLimits limits{
        {{2, 65536, 65536, 0, 0}, 1 << 25, 1, 65536, 1 << 24, 1 << 24, 4096}, 16384, 32768, 8192};
    const NavigationSettings settings{std::string(searchAlgorithms::dijkstra),
                                      {2048, 2048, 1 << 21},
                                      {4096, .001, .001},
                                      {8, 65536, 65536},
                                      {.001, .001, .001, .25, 4096},
                                      4096};
    auto profile = NavigationConfigurationBuilder()
                       .common(settings, {6, 1})
                       .requestPolicy({})
                       .resolve({7, 1}, 256);
    require(profile.configuration.has_value(), "resolved relay profile");
    auto opened = RobotBuilder(51, body)
                      .usingProfile({*profile.configuration, {}})
                      .regional(std::make_shared<SearchRegistry>())
                      .host(host)
                      .navigateTo(std::int64_t(count), limits, context);
    auto& journey = opened.journey.value();

    const std::string geometry =
        "unit tiles x=10+2i region=2+i y=z=.5 anchor=0 count=" + std::to_string(count) + " stream="
        + std::to_string(static_cast<unsigned>(mode)) + " cap=" + std::to_string(host->loadLimit);
    constexpr std::string_view config =
        "Dijkstra 2048 2048 2097152 L=4096 step=.25 retries=2 supported v=1 duration=2 model=5/1 owner=53";
    const RobotTraceScenario scene{{5, 1},
                                   {7, 1},
                                   host->world->revision(),
                                   body,
                                   1,
                                   1,
                                   std::as_bytes(std::span(config)),
                                   std::as_bytes(std::span(geometry))};
    const auto& observation = host->driver.observed;
    if (pilot == Pilot::replay) {
        RobotReplay replay(storage.first(length), storage.size());
        const auto& input = replay.scenario();
        require(input.schema == scene.schema && input.profile == scene.profile
                    && input.body.value == body.value && input.world == scene.world
                    && input.metresPerUnit == 1 && input.secondsPerTimeUnit == 1
                    && std::ranges::equal(input.configuration, scene.configuration)
                    && std::ranges::equal(input.geometry, scene.geometry),
                "replay the recorded regional scene");
        const auto summary = rgn_tests::verifyJourney(
            replay, journey, context, [&](const RobotTraceTick& tick) { host->restore(tick); });
        require(replay.status() == RobotTraceStatus::complete && host->effects.empty()
                    && summary.receipts
                           == (journey.arrival()         ? 9 * count
                               : mode == StreamCase::gap ? 11
                                                         : 0),
                "offline replay without actuator");
    } else {
        std::optional<RobotTraceWriter> writer;
        if (pilot == Pilot::explicitDriver)
            writer.emplace(storage, scene);
        constexpr std::byte published{1};
        for (int tick = 0; tick < 512 && !journey.finished(); ++tick) {
            RobotTraceTick input{MissionTime{tick}, observation, .25, grant.limit() - grant.used()};
            if (host->publish)
                input.events = {&published, 1};
            host->restore(input);
            if (writer) {
                const auto next = journey.tick(input.now, input.observation, input.step, context);
                writer->tick(input, next, journey.problem());
                if (next.command) {
                    const auto receipt = host->submit(*next.command, physical);
                    const auto available = grant.limit() - grant.used();
                    const auto update = journey.receiveMovement(receipt, grant);
                    writer->receipt({receipt, available}, update);
                    require(update.status == DecisionStatus::ready,
                            "one receipt per crossing command");
                }
            } else {
                const auto step = journey.tick(
                    input.now, input.observation, input.step, context, *host, physical);
                require(!step.command, "automatic pilot owns delivery");
            }
            if (first == start && !host->effects.empty())
                first = Clock::now();
            if (motion == start && observation.time > 0)
                motion = Clock::now();
            const auto state = journey.navigation();
            if (state && state->regional) {
                const auto resident = state->regional->residentBytes;
                require(resident <= host->loadLimit,
                        "active and incoming windows share one ceiling");
                host->peak = std::max(host->peak, resident);
            }
        }
        if (writer) {
            require(writer->finish(journey) == RobotTraceStatus::complete,
                    "bounded stream recording");
            length = writer->bytes().size();
        }
    }
    const auto end = Clock::now();
    const auto state = journey.navigation();
    require(journey.finished() && !journey.pendingMovement() && state && state->regional
                && state->ticket == host->ticket && state->regional->residentBytes == 0
                && std::ranges::all_of(host->provider->live, [](auto* region) { return !region; }),
            "terminal releases regional detail");
    const auto& progress = *state->regional;
    const auto problem = journey.problem();
    if (mode == StreamCase::ready || mode == StreamCase::delayed) {
        require(journey.arrival() && journey.arrival()->state == RelayRobot::endpoint(count)
                    && progress.confirmedTransfers == count - 1
                    && host->requests == (mode == StreamCase::delayed ? 1 : 0),
                "observed global arrival after all transfers");
        if (pilot != Pilot::replay)
            require(host->effects.size() == 9 * count && !observation.owner && host->peak > 0,
                    "ordered regional effects");
    } else if (mode == StreamCase::gap) {
        require(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                    && journey.stopped() && problem.source == Status::missingData
                    && host->requests == 1 && progress.confirmedTransfers == 1 && !observation.owner
                    && observation.state.velocity == Vec3{} && observation.state.position.x > 12.5
                    && observation.state.position.x < 13
                    && (pilot == Pilot::replay || host->effects.size() == 11),
                "missing successor after transfer stops within the confirmed tile");
    } else {
        require(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                    && host->effects.empty() && observation.version == 1 && !observation.owner,
                "no departure on refusal");
        if (mode == StreamCase::missing)
            require(problem.source == Status::missingData && host->requests == 2,
                    "absent lease has bounded retries");
        else if (mode == StreamCase::quota)
            require(problem.source == Status::memoryLimit && !host->requests,
                    "detail quota is not a cache miss");
        else
            require(problem.issue == NavigationIssue::noPath && !host->requests
                        && (mode == StreamCase::closed ? host->provider->loads == 0
                                                       : host->world->sweeps > 0),
                    "completed search cannot cross");
    }
    if (measure) {
        const auto us = [&](auto point) {
            return std::chrono::duration<double, std::micro>(point - start).count();
        };
        std::printf("sample %u %u %.3f %.3f %.3f %.3f %zu %zu %zu %zu %llu %llu %zu\n",
                    unsigned(mode),
                    unsigned(pilot),
                    us(first),
                    us(motion),
                    us(end),
                    1e6 * double(std::clock() - cpu) / CLOCKS_PER_SEC,
                    resource.allocations,
                    resource.peak,
                    host->peak,
                    host->provider->loads,
                    static_cast<unsigned long long>(progress.planningWork),
                    static_cast<unsigned long long>(progress.executionWork),
                    host->effects.size());
    }
    return {std::move(host->effects),
            host->peak,
            host->provider->loads,
            host->requests,
            progress.planningWork,
            progress.executionWork,
            problem};
}

void streamContracts(unsigned rounds) {
    std::vector<std::byte> storage(1 << 18);
    std::size_t length{};
    for (unsigned round = 0; round < rounds; ++round) {
        std::size_t peak{};
        for (const auto& [count, mode] : {std::pair{3u, StreamCase::ready},
                                          {8u, StreamCase::delayed},
                                          {24u, StreamCase::ready},
                                          {3u, StreamCase::missing},
                                          {3u, StreamCase::closed},
                                          {3u, StreamCase::collision},
                                          {4u, StreamCase::gap},
                                          {3u, StreamCase::quota}}) {
            const auto automatic =
                streamRun(count, mode, Pilot::automatic, storage, length, rounds > 1);
            const auto manual =
                streamRun(count, mode, Pilot::explicitDriver, storage, length, rounds > 1);
            const auto replay = streamRun(count, mode, Pilot::replay, storage, length);
            for (const auto* other : {&automatic, &replay})
                require(other->planningWork == manual.planningWork
                            && other->executionWork == manual.executionWork
                            && other->loads == manual.loads && other->demands == manual.demands
                            && other->problem.issue == manual.problem.issue
                            && other->problem.source == manual.problem.source,
                        "same regional outcome and work");
            require(manual.effects == automatic.effects && automatic.peak == manual.peak,
                    "same effects and residency");
            if (!manual.effects.empty()) {
                if (!peak)
                    peak = manual.peak;
                require(peak == manual.peak, "constant detail residence across route lengths");
            }
            if (rounds == 1) {
                std::printf("stream %u %u %zu %zu %zu %zu\n",
                            count,
                            unsigned(mode),
                            manual.loads,
                            manual.demands,
                            manual.peak,
                            length);
                manual.emit(count, "rgn-stream");
            }
        }
    }
}

struct RollingMetrics {
    std::size_t peak;
    std::uint64_t work;
};

RollingMetrics runWindows(std::uint64_t count) {
    Provider provider;
    provider.resting = true;
    TrackingResource memory;
    WorkBudget work(credits);
    World world;
    auto input = request();
    std::optional<MovementObservation> arrival;
    for (std::uint64_t i = 0; i < count; ++i) {
        input.initial.region.revision = input.terminal.region.revision = 1;
        input.initial.region.identity = firstRegion.identity + i;
        input.terminal.region.identity = secondRegion.identity + i;
        input.revision.revision = i + 1;
        auto built = RegionalMovementWindow::build(provider, input, bytes, work, memory);
        require(bool(built.window), "next window loaded");
        const auto request = built.window->endpoints().request;
        if (!arrival)
            arrival = MovementObservation{body, world.revision(), 1, 0, request.initial, {}};
        require(arrival->state == request.initial && arrival->state.velocity == Vec3{}
                    && !arrival->owner,
                "restart at the observed supported rest state with no projection");
        Host host{*arrival, input.revision};
        {
            auto journey = plan(std::move(*built.window), world, work, memory);
            require(journey.plan && journey.plan->advance(32).phase == NavigationPhase::ready,
                    "only this window is refined");
            std::optional<MovementExecution> execution;
            require(journey.plan->execution(execution, {10, i + 1}), "next exclusive authority");
            for (int tick = 0; tick < 3; ++tick) {
                auto proposed = execution->propose(host.observed, 1);
                require(bool(proposed.command),
                        "regional body follows independently integrated path");
                execution->acknowledge(host.apply(*proposed.command));
            }
            arrival = execution->arrival();
            require(
                arrival && arrival->state == request.terminal && !provider.live[0]
                    && !provider.live[1],
                "resolved receipt releases both region leases while execution remains inspectable");
        }
        require(memory.live == 0, "query and sequence memory are also retired between windows");
    }
    require(arrival && arrival->time == 2 * static_cast<double>(count)
                && provider.loads == 2 * count,
            "actual progress traverses each requested region pair");
    std::printf("regional rolling windows=%llu work=%llu peak=%zu\n",
                static_cast<unsigned long long>(count),
                static_cast<unsigned long long>(work.used()),
                memory.peak);
    return {memory.peak, work.used()};
}

void rolling() {
    const auto shortRoute = runWindows(4);
    const auto longRoute = runWindows(12);
    require(longRoute.peak == shortRoute.peak && longRoute.work == 3 * shortRoute.work,
            "fixed window caps query residency as total route length grows");
}

struct HandoffFixture {
    Provider provider;
    TrackingResource memory;
    WorkBudget work{credits};
    World world;

    RegionalMovementRequest input(std::uint64_t index) const {
        auto value = request();
        value.initial.region.identity += index;
        value.terminal.region.identity += index;
        value.revision.revision += index;
        return value;
    }
    NavigationBuild prepare(std::uint64_t index, std::size_t cap = bytes) {
        auto window = RegionalMovementWindow::build(provider, input(index), cap, work, memory);
        require(window.status == Status::ready && window.window, "moving window loaded");
        auto result = plan(std::move(*window.window), world, work, memory);
        require(result.plan && result.plan->advance(32).phase == NavigationPhase::ready,
                "moving window prepared");
        return result;
    }
    Host host(const NavigationPlan& start) const {
        return {{body, world.revision(), 1, 0, start.prepared()->request().initial, {}},
                windowRevision};
    }
    std::ptrdiff_t residentRegions() const {
        return std::ranges::count_if(provider.live, [](auto* region) { return region != nullptr; });
    }
};

MovementCommand command(MovementExecution& execution, const Host& host, MovementCommandKind kind) {
    auto next = execution.propose(host.observed, 1);
    require(next.command && next.command->kind() == kind, "expected physical command issued");
    return *next.command;
}

void handoff() {
    HandoffFixture fixture;
    auto first = fixture.prepare(0);
    auto host = fixture.host(*first.plan);
    auto execution = first.plan->execution({16, 1});
    require(bool(execution), "initial owner installed");
    const auto resident = execution->regionalResidentBytes();
    auto begin = command(*execution, host, MovementCommandKind::begin);
    execution->acknowledge(host.apply(begin));
    auto lastSequence = begin.sequence();
    for (std::uint64_t index = 0; index < 3; ++index) {
        const auto issue = [&](MovementCommandKind kind) {
            auto result = command(*execution, host, kind);
            require(result.execution() == begin.execution() && result.sequence() == ++lastSequence,
                    "single owner and strictly ordered commands across windows");
            return result;
        };
        auto middle = issue(MovementCommandKind::advance);
        execution->acknowledge(host.apply(middle));
        if (index < 2) {
            auto next =
                fixture.prepare(index + 1, 2 * resident - execution->regionalResidentBytes());
            const SourceRevision permit{17, index + 1};
            host.permit = HostPermit{permit,
                                     fixture.input(index).revision,
                                     fixture.input(index + 1).revision,
                                     next.plan->prepared()->request().initial};
            require(
                next.plan->stageRegional(*execution, permit, 2 * resident) == MovementStatus::ready
                    && !next.plan->prepared() && execution->regionalResidentBytes() == 2 * resident
                    && fixture.residentRegions() == 4,
                "only the next prepared window is staged");
        }
        const auto last = issue(MovementCommandKind::advance);
        require(last.phaseFinal() && last.final() == (index == 2),
                "moving frontier keeps the grant");
        const auto lastReceipt = host.apply(last);
        if (index == 0) {
            auto unresolved = lastReceipt;
            unresolved.status = ExecutionReceiptStatus::unknown;
            require(execution->acknowledge(unresolved).event == ExecutionEvent::awaitingReceipt
                        && !execution->propose(host.observed, 1).command
                        && fixture.residentRegions() == 4,
                    "unknown frontier cannot issue the transfer or retire either window");
        }
        execution->acknowledge(lastReceipt);
        if (index == 2)
            break;
        require(host.observed.owner == begin.execution()
                    && host.observed.state.velocity == Vec3{1, 0, 0}
                    && execution->regionalResidentBytes() == 2 * resident,
                "nonzero observed velocity preserved at the old frontier");
        const auto transition = issue(MovementCommandKind::transition);
        const auto receipt = host.apply(transition);
        auto unknown = receipt;
        unknown.status = ExecutionReceiptStatus::unknown;
        require(execution->acknowledge(unknown).event == ExecutionEvent::awaitingReceipt
                    && fixture.residentRegions() == 4 && !execution->arrival(),
                "unresolved transition retains both windows");
        auto incomplete = receipt;
        incomplete.regionalContinuation.reset();
        require(execution->acknowledge(incomplete).event == ExecutionEvent::awaitingReceipt
                    && execution->regionalResidentBytes() == 2 * resident,
                "missing applied permit echo cannot retire the old window");
        require(execution->acknowledge(receipt).event == ExecutionEvent::began
                    && fixture.residentRegions() == 2
                    && execution->regionalResidentBytes() == resident
                    && execution->report().elapsed == 2 * static_cast<double>(index + 1),
                "applied transfer retires the previous window and keeps global time");
    }
    const auto arrival = execution->arrival();
    require(arrival && arrival->state.position.x == 16.5 && arrival->state.velocity == Vec3{1, 0, 0}
                && arrival->time == 6 && !arrival->owner && fixture.residentRegions() == 0,
            "three windows executed without stopping or renewing authority");
}

enum class CoordinatedTransfer {
    applied,
    renewed,
    unknown,
    omitted,
    staleProof,
    staleWindow,
    revoked
};

void coordinatedTransfer(CoordinatedTransfer scenario) {
    HandoffFixture fixture;
    auto first = fixture.prepare(0);
    auto host = fixture.host(*first.plan);
    auto execution = first.plan->execution({16, 1});
    require(bool(execution), "initial owner for coordinated transfer");
    const auto resident = execution->regionalResidentBytes();
    auto next = fixture.prepare(1, resident);
    const auto duration = next.plan->prepared()->phases().front().candidate.request().duration;
    host.permit = HostPermit{{17, 1},
                             windowRevision,
                             fixture.input(1).revision,
                             next.plan->prepared()->request().initial};
    require(next.plan->stageCoordinatedRegional(*execution, host.permit->identity, 2 * resident)
                == MovementStatus::ready,
            "stage a successor which requires a second proof");
    execution->acknowledge(host.apply(command(*execution, host, MovementCommandKind::begin)));
    for (int tick = 0; tick < 2; ++tick)
        execution->acknowledge(host.apply(command(*execution, host, MovementCommandKind::advance)));
    require(host.armed && host.observed.owner == execution->executionRevision()
                && fixture.residentRegions() == 4,
            "outgoing window has an observed moving frontier and a reserved stop");

    const auto stopAtFrontier = [&] {
        require(host.armed && execution->report().interruptionRequested
                    && fixture.residentRegions() == 4 && !execution->arrival(),
                "failed admission keeps the outgoing stop and both leases");
        const auto stop = command(*execution, host, MovementCommandKind::interrupt);
        require(execution->acknowledge(host.apply(stop)).event == ExecutionEvent::interrupted
                    && execution->stopped() && !host.observed.owner
                    && host.observed.state.position.x == 13 && host.observed.time == 3
                    && fixture.residentRegions() == 0,
                "only an applied brake releases the regional owner and leases");
    };
    if (scenario == CoordinatedTransfer::omitted) {
        require(!execution->propose(host.observed, 1).command
                    && execution->report().problem.movement == MovementStatus::refused,
                "ordinary proposal cannot bypass mandatory coordinated admission");
        stopAtFrontier();
        return;
    }

    std::optional<SourceRevision> renewedPermit;
    if (scenario == CoordinatedTransfer::renewed) {
        // A lateral displacement leaves the monotone brake inside the tile.
        // Bind both offers to the actual changed observation.
        host.observed.state.position.z += .125;
        ++host.observed.version;
        ++host.permit->identity.revision;
        host.permit->frontier = host.observed.state;
        renewedPermit = host.permit->identity;
    }
    constexpr SourceRevision coordinationRevision{18, 1};
    WorkBudget proofWork{credits};
    CoordinationPermitRegistration registration(coordinationRevision.identity);
    host.registration = &registration;
    host.proofWork = &proofWork;
    MovementPhasePermit proof{coordinationRevision,
                              {19, 1},
                              {20, 1},
                              body,
                              host.observed.version,
                              host.observed.time,
                              duration,
                              {}};
    require(registration.offer(proof, host.observed) == MovementStatus::ready,
            "the host offers a permit for this observed boundary");
    if (scenario == CoordinatedTransfer::staleProof)
        --proof.observationVersion;
    if (scenario == CoordinatedTransfer::staleWindow)
        ++fixture.provider.live[3]->version.revision;
    auto proposed =
        execution->proposeCoordinatedRegionalContinuation(host.observed, proof, renewedPermit);
    if (scenario == CoordinatedTransfer::staleProof
        || scenario == CoordinatedTransfer::staleWindow) {
        require(!proposed.command
                    && proposed.update.report.problem.movement == MovementStatus::stale
                    && proofWork.used() == 0,
                "stale proof or stale window emits no command");
        stopAtFrontier();
        return;
    }
    require(proposed.command && proposed.command->kind() == MovementCommandKind::transition
                && proposed.command->coordination() == coordinationRevision
                && proposed.command->regionalContinuation() == host.permit->identity
                && proposed.command->regionalRevision() == host.permit->to
                && proposed.command->candidate().request().initial == host.observed.state
                && proposed.command->execution() == execution->executionRevision(),
            "one command carries both permits under the existing authority");
    const auto before = host.observed;
    if (scenario == CoordinatedTransfer::revoked)
        require(registration.revoke(coordinationRevision) == MovementStatus::ready,
                "withdraw the coordinated offer after the command is prepared");
    const auto applied = host.apply(*proposed.command);
    if (scenario == CoordinatedTransfer::revoked) {
        require(applied.status == ExecutionReceiptStatus::declined
                    && execution->acknowledge(applied).event == ExecutionEvent::declined
                    && host.observed.version == before.version
                    && host.observed.state == before.state,
                "an atomically refused transfer preserves the physical observation");
        stopAtFrontier();
        return;
    }
    require(applied.status == ExecutionReceiptStatus::applied && proofWork.used() == 1
                && registration.state() == CoordinationPermitState::committed,
            "successful host transaction commits the existing registration");
    if (scenario == CoordinatedTransfer::unknown) {
        require(execution
                        ->acknowledge(
                            {applied.execution, applied.sequence, ExecutionReceiptStatus::unknown})
                        .event
                    == ExecutionEvent::awaitingReceipt,
                "unknown host outcome leaves transfer pending");
        for (const bool regional : {false, true}) {
            auto wrong = applied;
            (regional ? wrong.regionalContinuation : wrong.coordination).reset();
            require(execution->acknowledge(wrong).event == ExecutionEvent::awaitingReceipt
                        && fixture.residentRegions() == 4
                        && !execution->propose(host.observed, 1).command
                        && !execution->proposeCoordinatedRegionalContinuation(host.observed, proof)
                                .command,
                    "either missing echo retains both windows and prevents a second command");
        }
        auto conflicting = proof;
        ++conflicting.revision.revision;
        conflicting.observationVersion = host.observed.version;
        require(registration.offer(conflicting, host.observed) == MovementStatus::refused,
                "committed protection remains active while the outcome is unknown");
    }
    require(execution->acknowledge(applied).event == ExecutionEvent::began
                && fixture.residentRegions() == 2 && host.observed.owner == before.owner,
            "both exact echoes retire only the outgoing window and preserve authority");
    for (int tick = 0; tick < 2; ++tick) {
        const auto advance = command(*execution, host, MovementCommandKind::advance);
        require(advance.coordination() == coordinationRevision,
                "all advances of the incoming phase carry the same coordination stamp");
        execution->acknowledge(host.apply(advance));
    }
    require(execution->arrival() && execution->arrival()->state == host.observed.state
                && registration.state() == CoordinationPermitState::idle && !host.observed.owner
                && fixture.residentRegions() == 0,
            "physical arrival settles protection and releases both resources");
    std::printf("coordinated-regional proof-work=%llu resident=%zu registration=%zu\n",
                static_cast<unsigned long long>(proofWork.used()),
                2 * resident,
                sizeof(CoordinationPermitRegistration));
}

constexpr std::size_t passageMembers = 2;
constexpr double passageDuration = 4, passageSpeedBound = 8, bodyHalf = .125;
constexpr SourceRevision passageFrame{41, 1}, passageWorldRevision{42, 1};
const MovementChecks passageChecks{4096, 1e-10, 1e-10};

struct CrossingLane {
    std::array<MovementState, 3> anchors;
    Aabb bounds;
};

Aabb passageBox(Vec3 minimum, Vec3 maximum) {
    return *Aabb::fromCorners(minimum, maximum);
}

std::array<CrossingLane, passageMembers> crossingLanes(bool swapped) {
    const auto point = [](double x, double z) { return MovementState{{x, .5, z}, {}, {}, 7}; };
    std::array lanes{CrossingLane{{point(-3, 0), point(-2, 0), point(.25, 0)},
                                  passageBox({-3.5, 0, -.5}, {.75, 1, .5})},
                     CrossingLane{{point(0, -9), point(0, -8), point(0, 1)},
                                  passageBox({-.5, 0, -9.5}, {.5, 1, 1.5})}};
    if (swapped)
        std::swap(lanes[0], lanes[1]);
    return lanes;
}

class PassageWorld final : public MovementWorld {
public:
    explicit PassageWorld(bool swapped) : lanes(crossingLanes(swapped)) {}
    const std::array<CrossingLane, passageMembers> lanes;
    SourceRevision revision() const noexcept override {
        return passageWorldRevision;
    }
    Vec3 gravity() const noexcept override {
        return {};
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        const auto finish = [&](MovementStatus status, MovementRefusal refusal) {
            return MovementBodyCheck{status, refusal, MovementCoverage::wholeMovement, revision()};
        };
        if (!context.work.consume(1))
            return finish(MovementStatus::workLimit, MovementRefusal::none);
        const auto& request = candidate.request();
        if (!request.body.value || request.body.value > lanes.size() || request.initial.support
            || request.terminal.support)
            return finish(MovementStatus::unsupported, MovementRefusal::capability);
        const auto swept = trajectory.bounds(0, trajectory.duration());
        if (swept.status != MovementStatus::ready)
            return finish(swept.status, MovementRefusal::none);
        constexpr Vec3 half{bodyHalf, bodyHalf, bodyHalf};
        const auto& lane = lanes[request.body.value - 1].bounds;
        return swept.bounds
                       && lane.classify(swept.bounds->minimum() - half) == PointRelation::inside
                       && lane.classify(swept.bounds->maximum() + half) == PointRelation::inside
                   ? finish(MovementStatus::ready, MovementRefusal::none)
                   : finish(MovementStatus::refused, MovementRefusal::collision);
    }
};

class PassageRegions final : public RegionalMovementProvider {
public:
    explicit PassageRegions(const PassageWorld& world) : world_(world) {}
    static SourceRevision region(std::size_t member, std::size_t anchorIndex) noexcept {
        return {50 + member * 3 + anchorIndex, 1};
    }
    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        if (!work.consume(1))
            return {Status::workLimit, {}};
        const auto index = revision.identity - region(0, 0).identity;
        if (index >= world_.lanes.size() * 3 || revision.revision != 1)
            return {Status::stale, {}};
        const auto& lane = world_.lanes[index / 3];
        auto slot = std::ranges::find(live_, nullptr);
        require(slot != live_.end(), "only two windows per crossing body");
        auto source = std::allocate_shared<Region>(std::pmr::polymorphic_allocator<Region>(&memory),
                                                   revision,
                                                   lane.anchors[index % 3],
                                                   *slot,
                                                   false);
        return {Status::ready, LoadedMovementRegion{std::move(source), lane.bounds}};
    }

private:
    const PassageWorld& world_;
    std::array<Region*, passageMembers * 4> live_{};
};

struct PassageTrace final : MovementTrajectory {
    const MovementModel& model;
    const MovementCandidate& candidate;
    WorkContext& context;
    PassageTrace(const MovementModel& model,
                 const MovementCandidate& candidate,
                 WorkContext& context)
        : model(model), candidate(candidate), context(context) {}
    double duration() const noexcept override {
        return candidate.request().duration;
    }
    MovementSampleResult sample(double time) override {
        return model.sample(candidate, time, context);
    }
    MovementBoundsResult bounds(double begin, double end) override {
        return model.bounds(candidate, begin, end, context);
    }
};

using PassageObservations = std::array<MovementObservation, passageMembers>;
using PassageCandidates = std::array<const MovementCandidate*, passageMembers>;

struct PassageProof {
    PassageWorld& world;
    const MovementModel& model;

    MovementPreparation hold(const MovementObservation& before, WorkContext& context) const {
        require(before.state.velocity == Vec3{}, "the declared hold starts at rest");
        return prepareMovement(model,
                               {before.state, before.state, before.body, passageDuration},
                               world,
                               passageChecks,
                               context.work,
                               context.memory);
    }

    MovementBodyCheck verify(const PassageObservations& before,
                             const PassageCandidates& candidates,
                             SourceRevision snapshot,
                             WorkContext& context,
                             double coverage = 64,
                             CoordinationProofWork* measured = nullptr) const {
        constexpr Vec3 half{bodyHalf, bodyHalf, bodyHalf};
        const auto observation = [&](std::size_t member) {
            const auto center = before[member].state.position;
            return NeighborObservation{before[member],
                                       passageBox(center - half, center + half),
                                       NeighborKnowledge::linearVelocity,
                                       {}};
        };
        const std::array neighbors{observation(0), observation(1)};
        const double time = before.front().time;
        auto source = NeighborPopulationBuilder().observations(neighbors).build(
            {snapshot,
             passageFrame,
             time,
             time,
             passageBox({-coverage, -coverage, -coverage}, {coverage, coverage, coverage})},
            {passageMembers, passageMembers, bytes},
            context.work,
            context.memory);
        require(source.status == NeighborStatus::ready, "complete observed pair is published");
        auto population = AvoidancePopulation::prepare(
            source.source,
            {passageDuration, passageSpeedBound, .25, .125, {0, 1, 0}, 1e-10, 1e-5, 1e-9},
            context.work);
        require(population.population.has_value(), "prepare bounded pair");
        PassageTrace first(model, *candidates[0], context), second(model, *candidates[1], context);
        const std::array phases{CoordinatedPhase{0, before[0], *candidates[0], first, 1e-9},
                                CoordinatedPhase{1, before[1], *candidates[1], second, 1e-9}};
        const CoordinationLimits limits{2, 1, bytes, 12};
        return measured ? verifyCoordinatedPhases(
                              *population.population, phases, limits, context, *measured)
                        : verifyCoordinatedPhases(*population.population, phases, limits, context);
    }
};

class PassageSchedule final : public CoordinationScheduleWorld {
public:
    PassageSchedule(const PassageProof& proof, PassageCandidates programs)
        : proof_(proof), programs_(programs) {}
    SourceRevision revision() const noexcept override {
        return {61, 1};
    }
    Status exhaustionStatus() const noexcept override {
        return Status::ready;
    }
    CoordinationSlotCheck check(const CoordinationSlot& slot, WorkContext& context) override {
        PassageObservations before;
        PassageCandidates candidates;
        std::array<std::optional<MovementCandidate>, passageMembers> holds;
        for (std::size_t member = 0; member < passageMembers; ++member) {
            const auto& request = programs_[member]->request();
            before[member] = {request.body,
                              proof_.world.revision(),
                              1,
                              slot.begin,
                              slot.progress[member] ? request.terminal : request.initial,
                              {}};
            if (slot.moves(member)) {
                candidates[member] = programs_[member];
                continue;
            }
            auto hold = proof_.hold(before[member], context);
            require(hold.status == MovementStatus::ready && hold.candidate,
                    "verify the waiting actor's complete slot");
            holds[member] = std::move(hold.candidate);
            candidates[member] = &*holds[member];
        }
        const auto result = proof_.verify(before, candidates, {62, ++samples_}, context);
        if (result.status == MovementStatus::refused
            || (result.status == MovementStatus::unsupported
                && result.refusal == MovementRefusal::coverage))
            return {Status::ready, false};
        require(result.status == MovementStatus::ready, "serial slot proof has complete inputs");
        return {Status::ready, true};
    }

private:
    const PassageProof& proof_;
    PassageCandidates programs_;
    std::uint64_t samples_{};
};

struct PassageMember {
    std::optional<MovementExecution> execution;
    std::optional<MovementCandidate> incoming;
    CoordinationPermitRegistration registration;
    MovementObservation observed;
    const SourceRevision owner, regionalPermit, incomingWindow;

    PassageMember(std::size_t index, MovementState spawn)
        : registration(70 + index), observed{{index + 1}, passageWorldRevision, 1, 0, spawn, {}},
          owner{72 + index, 1}, regionalPermit{74 + index, 1}, incomingWindow{76 + index, 2} {}
};

enum class PassageOutcome {
    nominal,
    unknown,
    revoked
};

class PassageRun {
public:
    explicit PassageRun(bool swapped)
        : world_(swapped), regions_(world_), model_(movement()), proof_{world_, *model_},
          actors_{PassageMember(0, world_.lanes[0].anchors.front()),
                  PassageMember(1, world_.lanes[1].anchors.front())} {
        for (std::size_t i = 0; i < actors_.size(); ++i) {
            auto& actor = actors_[i];
            auto outgoing = prepare(i, 0);
            auto incoming = prepare(i, 1);
            actor.incoming = incoming->prepared()->phases().front().candidate;
            require(outgoing->execution(actor.execution, actor.owner)
                        && incoming->stageCoordinatedRegional(
                               *actor.execution, actor.regionalPermit, bytes)
                               == MovementStatus::ready,
                    "compose both regional plans with the public builder");
        }
        resident_ = residence();
    }

    void measureCoverage() {
        WorkBudget work(credits);
        WorkContext context{work, proofMemory_};
        const PassageObservations before{actors_[0].observed, actors_[1].observed};
        const auto first = proof_.hold(before[0], context);
        const auto second = proof_.hold(before[1], context);
        require(first.candidate && second.candidate, "prepare two stationary proof traces");
        const PassageCandidates candidates{&*first.candidate, &*second.candidate};
        for (const auto coverage : {64., 10.}) {
            CoordinationProofWork measured;
            const auto result =
                proof_.verify(before, candidates, {65, 1}, context, coverage, &measured);
            const bool complete = coverage == 64.;
            require(measured.rootBounds && measured.neighborhood
                        && (complete ? result.status == MovementStatus::ready && measured.sweeps
                                     : result.status == MovementStatus::unsupported
                                           && result.refusal == MovementRefusal::coverage
                                           && !measured.sweeps),
                    "coverage refusal precedes subdivision even when both traces are known");
            std::printf("proof_coverage=%g root=%llu neighbors=%llu sweeps=%llu\n",
                        coverage,
                        static_cast<unsigned long long>(measured.rootBounds),
                        static_cast<unsigned long long>(measured.neighborhood),
                        static_cast<unsigned long long>(measured.sweeps));
        }
    }

    void run(std::size_t expectedFirst, PassageOutcome outcome) {
        const auto order = chooseOrder();
        require(order[0] == expectedFirst && order[1] != expectedFirst,
                "geometry, not insertion order, chooses the only viable pair of slots");
        for (const auto member : order) {
            require(admissionAvailable(),
                    "only settled passages can advance the next schedule slot");
            drive(member, member == order[0] ? outcome : PassageOutcome::nominal);
        }
        double settledAt = 0;
        for (const auto member : order) {
            const auto& actor = actors_[member];
            if (member == order[0] && outcome == PassageOutcome::revoked) {
                settledAt += passageDuration;
                const auto stop = actor.execution->stopped();
                require(stop && stop->time == settledAt
                            && stop->state == world_.lanes[member].anchors[1]
                            && actor.observed.state == stop->state,
                        "revoked passage settles at the already verified resting frontier");
            } else {
                settledAt += 2 * passageDuration;
                const auto arrival = actor.execution->arrival();
                require(arrival && arrival->time == settledAt
                            && arrival->state == world_.lanes[member].anchors.back()
                            && actor.observed.state == arrival->state,
                        "arrival is physically observed at the declared destination");
            }
            require(!actor.observed.owner, "no host owner survives settlement");
        }
        require(residence() == 0 && proofMemory_.live == 0 && slotMemory_.live == 0,
                "all windows and proof workspaces have been returned");
        std::printf(
            "regional-passage first=%zu outcome=%u selection=%llu proof=%llu registry=%llu "
            "windows=%zu proof-peak=%zu slot-peak=%zu registration=%zu navigation=%llu physical=%llu\n",
            order[0],
            static_cast<unsigned>(outcome),
            static_cast<unsigned long long>(slotWork_.used()),
            static_cast<unsigned long long>(proofWork_.used()),
            static_cast<unsigned long long>(registrationWork_.used()),
            resident_,
            proofMemory_.peak,
            slotMemory_.peak,
            actors_.size() * sizeof(CoordinationPermitRegistration),
            static_cast<unsigned long long>(navigationWork_.used()),
            static_cast<unsigned long long>(physicalWork_.used()));
    }

private:
    static std::shared_ptr<const MovementModel> movement() {
        auto built =
            MovementBuilder()
                .kinematics({passageSpeedBound, 8, 10, passageDuration}, MovementMetric::spatial)
                .objective({1, 0, 0})
                .contacts(MovementContact::endpointSupport, EndpointSupport::forbidden)
                .velocityTransfer(std::nullopt)
                .controlAcceleration(std::nullopt)
                .build({64, 1});
        require(bool(built.model), "host defines its force-free motion and hold");
        return std::move(built.model);
    }

    std::unique_ptr<NavigationPlan> prepare(std::size_t member, std::size_t leg) {
        const auto& actor = actors_[member];
        const RegionalMovementRequest request{
            {regions_.region(member, leg), {0}},
            {regions_.region(member, leg + 1), {0}},
            RegionalMovementPort{{0}, {0}, model_, passageDuration},
            actor.observed.body,
            {actor.incomingWindow.identity, leg + 1}};
        auto loaded = RegionalMovementWindow::build(
            regions_, request, bytes, navigationWork_, navigationMemory_);
        require(loaded.status == Status::ready && loaded.window, "load both declared regions");
        auto built = plan(std::move(*loaded.window),
                          world_,
                          navigationWork_,
                          navigationMemory_,
                          actor.observed.body);
        require(built.plan && built.plan->advance(32).phase == NavigationPhase::ready
                    && built.plan->prepared()->phases().size() == 1,
                "regional plan has one actually prepared port phase");
        return std::move(built.plan);
    }

    PassageObservations observe() const {
        return {actors_[0].observed, actors_[1].observed};
    }
    bool admissionAvailable() const {
        return std::ranges::none_of(actors_, [](const auto& actor) {
            return actor.execution->pending() || actor.registration.protectedUntil();
        });
    }
    std::size_t residence() const {
        return actors_[0].execution->regionalResidentBytes()
               + actors_[1].execution->regionalResidentBytes();
    }

    std::array<std::size_t, passageMembers> chooseOrder() {
        const PassageCandidates programs{&*actors_[0].incoming, &*actors_[1].incoming};
        auto before = observe();
        for (std::size_t i = 0; i < passageMembers; ++i)
            before[i].state = programs[i]->request().initial;
        WorkContext context{slotWork_, slotMemory_};
        const auto conflict = proof_.verify(before, programs, {65, 1}, context);
        require(conflict.status == MovementStatus::refused
                    || (conflict.status == MovementStatus::unsupported
                        && conflict.refusal == MovementRefusal::coverage),
                "simultaneous movements fail continuous separation");
        const auto first = model_->sample(*programs[0], passageDuration * .8, context);
        const auto second = model_->sample(*programs[1], passageDuration * .8, context);
        require(first.status == MovementStatus::ready && second.status == MovementStatus::ready
                    && (first.sample.position - second.sample.position).length() < 2 * bodyHalf,
                "independent sample lies strictly inside the combined body envelope");
        PassageSchedule view(proof_, programs);
        constexpr std::array<std::uint64_t, passageMembers> legs{1, 1};
        auto schedule = CoordinationSchedule::build(
            view, legs, {0, passageDuration, 0, 2, 2}, {66, 1}, slotWork_);
        require(schedule.schedule.has_value(), "bounded two-slot coordination view");
        SearchRegistry registry;
        auto search = registry.create(searchAlgorithms::aStar,
                                      *schedule.schedule,
                                      {0},
                                      slotWork_,
                                      {32, 64, bytes},
                                      slotMemory_);
        require(bool(search.query), "select slots with common search");
        const auto report = search.query->advance(32);
        std::array<SearchPathStep, passageMembers + 1> path;
        require(report.status == SearchStatus::found && report.pathSize == path.size()
                    && search.query->copyPath(path) == SearchCopyStatus::copied,
                "physical order found under the explicit horizon");
        std::array<std::size_t, passageMembers> order;
        std::array<std::uint64_t, passageMembers> progress;
        for (std::size_t i = 0; i < order.size(); ++i) {
            auto slot = schedule.schedule->readSlot(report, path, i, progress, slotWork_);
            require(slot.status == Status::ready && slot.slot && slot.slot->movingMember(),
                    "replay a selected non-idle slot");
            order[i] = *slot.slot->movingMember();
        }
        return order;
    }

    void drive(std::size_t member, PassageOutcome outcome);
    void phase(std::size_t member,
               const MovementCommand& begin,
               SourceRevision snapshot,
               PassageOutcome outcome);
    void applySample(PassageMember&, const MovementCandidate&, double time, double step);

    PassageWorld world_;
    PassageRegions regions_;
    std::shared_ptr<const MovementModel> model_;
    PassageProof proof_;
    TrackingResource navigationMemory_, proofMemory_, slotMemory_;
    WorkBudget navigationWork_{credits}, proofWork_{credits}, slotWork_{credits},
        registrationWork_{credits}, physicalWork_{credits};
    std::array<PassageMember, passageMembers> actors_;
    std::size_t resident_{};
    std::uint64_t snapshots_{};
};

void PassageRun::drive(std::size_t member, PassageOutcome outcome) {
    auto& actor = actors_[member];
    auto begin = actor.execution->propose(actor.observed, 1);
    require(begin.command && begin.command->kind() == MovementCommandKind::begin,
            "start only the member selected by the settled calendar");
    phase(member, *begin.command, {67, ++snapshots_}, PassageOutcome::nominal);

    const SourceRevision snapshot{67, ++snapshots_};
    const MovementPhasePermit permit{{70 + member, 1},
                                     snapshot,
                                     passageFrame,
                                     actor.observed.body,
                                     actor.observed.version,
                                     actor.observed.time,
                                     passageDuration,
                                     {}};
    require(actor.registration.offer(permit, actor.observed) == MovementStatus::ready,
            "offer a transfer at the actual observed clock");
    auto crossing = actor.execution->proposeCoordinatedRegionalContinuation(actor.observed, permit);
    require(crossing.command && crossing.command->kind() == MovementCommandKind::transition
                && crossing.command->coordination() == permit.revision
                && crossing.command->regionalContinuation() == actor.regionalPermit,
            "transfer uses both proofs on the same movement authority");
    phase(member, *crossing.command, snapshot, outcome);
}

void PassageRun::applySample(PassageMember& member,
                             const MovementCandidate& candidate,
                             double time,
                             double step) {
    const auto sampled = sampleMovement(*model_,
                                        candidate,
                                        time,
                                        world_,
                                        passageChecks.maximumBytes,
                                        physicalWork_,
                                        navigationMemory_);
    require(sampled.status == MovementStatus::ready, "host integrates the admitted program");
    member.observed.state = {sampled.sample.position,
                             sampled.sample.velocity,
                             sampled.sample.contact ? sampled.sample.contact->support
                                                    : std::nullopt,
                             sampled.sample.hostState};
    member.observed.time += step;
    ++member.observed.version;
}

void PassageRun::phase(std::size_t member,
                       const MovementCommand& begin,
                       SourceRevision snapshot,
                       PassageOutcome outcome) {
    auto& actor = actors_[member];
    const std::size_t peerIndex = 1 - member;
    auto& peer = actors_[peerIndex];
    const auto before = observe();
    const auto& movement = begin.candidate().request();
    require(begin.execution() == actor.owner && begin.before().version == before[member].version
                && begin.before().state == before[member].state
                && begin.before().time == before[member].time
                && movement.initial == before[member].state
                && movement.body.value == before[member].body.value && !peer.observed.owner,
            "the submitted command and the waiting peer match fresh observations");
    WorkContext context{proofWork_, proofMemory_};
    auto hold = proof_.hold(peer.observed, context);
    require(hold.status == MovementStatus::ready && hold.candidate,
            "the delayed actor supplies a physically valid hold");
    PassageCandidates candidates;
    candidates[member] = &begin.candidate();
    candidates[peerIndex] = &*hold.candidate;
    require(proof_.verify(before, candidates, snapshot, context).status == MovementStatus::ready,
            "prove the exact outgoing or incoming phase against the hold before effects");
    const bool transfer = begin.kind() == MovementCommandKind::transition;
    const auto expectedWindow =
        transfer ? actor.incomingWindow : SourceRevision{actor.incomingWindow.identity, 1};
    require(begin.regionalRevision() == expectedWindow
                && (transfer ? begin.regionalContinuation() == actor.regionalPermit
                             : !begin.regionalContinuation()),
            "host enforces the active revision and the staged port");
    if (transfer) {
        if (outcome == PassageOutcome::revoked)
            require(actor.registration.revoke(*begin.coordination()) == MovementStatus::ready,
                    "withdraw the offered permission after preparation and proof");
        const auto committed = actor.registration.commit(begin, actor.observed, registrationWork_);
        if (outcome == PassageOutcome::revoked) {
            require(committed == MovementStatus::stale
                        && actor.execution
                                   ->acknowledge({actor.owner,
                                                  begin.sequence(),
                                                  ExecutionReceiptStatus::declined,
                                                  {ExecutionIssue::movementFailure, committed},
                                                  actor.observed})
                                   .event
                               == ExecutionEvent::declined
                        && actor.observed.version == before[member].version
                        && actor.execution->regionalResidentBytes() > 0,
                    "revocation refuses publication and retains both windows");
            const auto stop = actor.execution->propose(actor.observed, 1);
            require(stop.command && stop.command->kind() == MovementCommandKind::interrupt
                        && actor.observed.state.velocity == Vec3{}
                        && actor.observed.owner == actor.owner,
                    "the old authority stops at the physically reached rest state");
            actor.observed.owner.reset();
            ++actor.observed.version;
            require(actor.execution
                            ->acknowledge({actor.owner,
                                           stop.command->sequence(),
                                           ExecutionReceiptStatus::applied,
                                           {},
                                           actor.observed})
                            .event
                        == ExecutionEvent::interrupted,
                    "confirm the stop and only then release the regional leases");
            return;
        }
        require(committed == MovementStatus::ready,
                "commit both permits in the effect transaction");
    }
    actor.observed.owner = actor.owner;
    ++actor.observed.version;
    const ExecutionReceipt start{actor.owner,
                                 begin.sequence(),
                                 ExecutionReceiptStatus::applied,
                                 {},
                                 actor.observed,
                                 begin.coordination(),
                                 begin.regionalRevision(),
                                 begin.regionalContinuation()};
    if (outcome == PassageOutcome::unknown) {
        const auto retained = residence();
        require(actor.execution
                            ->acknowledge(
                                {actor.owner, begin.sequence(), ExecutionReceiptStatus::unknown})
                            .event
                        == ExecutionEvent::awaitingReceipt
                    && !admissionAvailable() && residence() == retained
                    && !actor.execution->propose(actor.observed, 1).command
                    && peer.observed.version == before[peerIndex].version
                    && actor.registration.protectedUntil(),
                "uncertain outcome retains windows and prevents the competing slot");
    }
    require(actor.execution->acknowledge(start).event == ExecutionEvent::began,
            "settle the begin or transfer from the observed physical effect");
    for (std::size_t tick = 0; tick < static_cast<std::size_t>(passageDuration); ++tick) {
        auto advance = actor.execution->propose(actor.observed, 1);
        require(advance.command && advance.command->kind() == MovementCommandKind::advance,
                "advance the same phase without replacing either body");
        const auto& command = *advance.command;
        require(command.regionalRevision() == expectedWindow
                    && command.coordination() == begin.coordination()
                    && (!transfer || actor.registration.matches(command, actor.observed)),
                "every physical step stays under the admitted protections");
        const auto step = command.end() - command.begin();
        applySample(actor, command.candidate(), command.end(), step);
        applySample(peer, *hold.candidate, command.end(), step);
        require(peer.observed.state == before[peerIndex].state
                    && actor.observed.time == peer.observed.time,
                "the peer physically holds under the same clock and trace");
        if (command.phaseFinal()) {
            if (transfer)
                require(actor.registration.complete(command, actor.observed, 0, 0),
                        "verified terminal observation settles the coordinated permit");
            else
                require(command.regionalContinuation() == actor.regionalPermit
                            && actor.observed.state == world_.lanes[member].anchors[1]
                            && actor.observed.state.velocity == Vec3{},
                        "physical frontier keeps the declared rest fallback");
        }
        if (command.final())
            actor.observed.owner.reset();
        const auto event = actor.execution->acknowledge({actor.owner,
                                                         command.sequence(),
                                                         ExecutionReceiptStatus::applied,
                                                         {},
                                                         actor.observed,
                                                         command.coordination(),
                                                         command.regionalRevision(),
                                                         command.regionalContinuation()});
        require(event.event
                    == (command.final() ? ExecutionEvent::completed : ExecutionEvent::advanced),
                "resolve each physical receipt under its actual protection");
    }
}

void handoffRefusals() {
    for (const bool crossFirst : {false, true}) {
        HandoffFixture fixture;
        auto first = fixture.prepare(0);
        auto host = fixture.host(*first.plan);
        auto execution = first.plan->execution({16, 1});
        require(bool(execution), "initial owner for refusal case");
        const auto resident = execution->regionalResidentBytes();
        auto next = fixture.prepare(1, resident);
        host.permit = HostPermit{{17, 1},
                                 windowRevision,
                                 fixture.input(1).revision,
                                 next.plan->prepared()->request().initial};
        require(next.plan->stageRegional(*execution, host.permit->identity, 2 * resident)
                    == MovementStatus::ready,
                "continuation staged before epoch change");
        execution->acknowledge(host.apply(command(*execution, host, MovementCommandKind::begin)));
        execution->acknowledge(host.apply(command(*execution, host, MovementCommandKind::advance)));
        if (crossFirst)
            execution->acknowledge(
                host.apply(command(*execution, host, MovementCommandKind::advance)));
        ++fixture.provider.live[3]->version.revision;
        require(!execution->propose(host.observed, 1).command
                    && execution->report().phase == ExecutionPhase::needsInterruption
                    && execution->report().problem.movement == MovementStatus::stale
                    && fixture.residentRegions() == 4,
                "stale next window cannot enter the host");
        auto stop = command(*execution, host, MovementCommandKind::interrupt);
        require(execution->acknowledge(host.apply(stop)).event == ExecutionEvent::interrupted
                    && !execution->arrival() && !host.observed.owner
                    && host.observed.state.velocity == Vec3{} && fixture.residentRegions() == 0,
                "same owner settles interruption before freeing both windows");
        if (crossFirst)
            require(host.observed.state.position.x == 13 && host.observed.time == 3,
                    "reserved branch physically brakes from the observed moving frontier");
    }
    HandoffFixture fixture;
    auto first = fixture.prepare(0);
    auto host = fixture.host(*first.plan);
    auto execution = first.plan->execution({16, 1});
    require(bool(execution), "initial owner for missing host permit");
    const auto resident = execution->regionalResidentBytes();
    auto next = fixture.prepare(1, resident);
    require(next.plan->stageRegional(*execution, {17, 1}, 2 * resident) == MovementStatus::ready,
            "host will decide whether the supplied permit is backed by its physics");
    execution->acknowledge(host.apply(command(*execution, host, MovementCommandKind::begin)));
    execution->acknowledge(host.apply(command(*execution, host, MovementCommandKind::advance)));
    const auto before = host.observed;
    const auto frontier = command(*execution, host, MovementCommandKind::advance);
    require(execution->acknowledge(host.apply(frontier)).event == ExecutionEvent::declined
                && host.observed.state == before.state && host.observed.time == before.time
                && host.observed.owner == before.owner && fixture.residentRegions() == 4,
            "unverified host permit refuses the frontier before any effect");
    auto stop = command(*execution, host, MovementCommandKind::interrupt);
    require(execution->acknowledge(host.apply(stop)).event == ExecutionEvent::interrupted
                && fixture.residentRegions() == 0,
            "refused frontier reconciles through the old owner");
}

void handoffBudget() {
    HandoffFixture fixture;
    auto first = fixture.prepare(0);
    auto execution = first.plan->execution({16, 1});
    require(bool(execution), "active window retained under its original grant");
    const auto resident = execution->regionalResidentBytes();
    auto limited = RegionalMovementWindow::build(
        fixture.provider, fixture.input(1), resident - 1, fixture.work, fixture.memory);
    require(limited.status == Status::memoryLimit && !limited.window
                && fixture.residentRegions() == 2,
            "load with remaining bytes fails without touching active regions");
    auto wrong = fixture.prepare(2, resident);
    require(wrong.plan->stageRegional(*execution, {17, 1}, 2 * resident)
                    == MovementStatus::invalidInput
                && wrong.plan->prepared(),
            "different canonical boundary is refused atomically");
    wrong.plan.reset();
    auto next = fixture.prepare(1, resident);
    require(next.plan->stageRegional(*execution, {17, 1}, 2 * resident - 1)
                    == MovementStatus::memoryLimit
                && next.plan->prepared() && execution->regionalResidentBytes() == resident,
            "aggregate admission cap preserves both input owners on refusal");
    require(next.plan->stageRegional(*execution, {17, 1}, 2 * resident) == MovementStatus::ready,
            "exact aggregate allowance admits the successor");
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 3 && std::string_view(argv[1]) == "measure-stream") {
            streamContracts(std::stoul(argv[2]));
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "robot-stream")
            streamContracts(1);
        else if (category == "robot-parity") {
            std::size_t length{};
            for (auto count : {1u, 2u, 3u})
                streamRun(count, StreamCase::ready, Pilot::automatic, {}, length)
                    .emit(count, "rgn-regional");
        } else if (category == "passage")
            passage();
        else if (category == "coverage")
            coverage();
        else if (category == "revisions")
            revisions();
        else if (category == "resources")
            resources();
        else if (category == "rolling")
            rolling();
        else if (category == "handoff")
            handoff();
        else if (category == "handoff-refusals")
            handoffRefusals();
        else if (category == "handoff-budget")
            handoffBudget();
        else if (category == "coordinated-handoff") {
            coordinatedTransfer(CoordinatedTransfer::applied);
            coordinatedTransfer(CoordinatedTransfer::renewed);
        } else if (category == "coordinated-pending")
            coordinatedTransfer(CoordinatedTransfer::unknown);
        else if (category == "passage-order") {
            PassageRun(false).measureCoverage();
            PassageRun(false).run(1, PassageOutcome::nominal);
            PassageRun(true).run(0, PassageOutcome::nominal);
        } else if (category == "passage-pending")
            PassageRun(false).run(1, PassageOutcome::unknown);
        else if (category == "passage-revoked")
            PassageRun(true).run(0, PassageOutcome::revoked);
        else if (category == "coordinated-refusals") {
            for (const auto scenario : {CoordinatedTransfer::omitted,
                                        CoordinatedTransfer::staleProof,
                                        CoordinatedTransfer::staleWindow,
                                        CoordinatedTransfer::revoked})
                coordinatedTransfer(scenario);
        } else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Regional movement: %s\n", error.what());
        return 1;
    }
}
