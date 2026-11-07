// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/coordination_permit.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/regional_movement.h>
#include "support/tracking_resource.h"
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
    bool missingSecond{}, invalidateFirst{}, badBounds{}, scratch{}, resting{};

    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        ++loads;
        if (!work.consume(1))
            return {Status::workLimit, {}};
        const auto index = (revision.identity - firstRegion.identity) % 2;
        const bool second = index == 1;
        if (second && missingSecond)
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
                     World& world,
                     WorkBudget& work,
                     std::pmr::memory_resource& memory) {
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
        .body(body, world)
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
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "passage")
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
