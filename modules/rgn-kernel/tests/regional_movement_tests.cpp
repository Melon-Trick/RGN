// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/regional_movement.h>
#include "support/tracking_resource.h"
#include <array>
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
    std::array<Region*, 2> live{};
    std::size_t loads{};
    bool missingSecond{}, invalidateFirst{}, badBounds{}, scratch{}, resting{};

    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        ++loads;
        if (!work.consume(1))
            return {Status::workLimit, {}};
        const auto index = (revision.identity - firstRegion.identity) % live.size();
        const bool second = index == 1;
        if (second && missingSecond)
            return {Status::missingData, {}};
        if (second && invalidateFirst && live[0])
            ++live[0]->version.revision;
        auto& slot = live[index];
        require(!slot, "test provider does not retain previous region");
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

struct Host {
    MovementObservation observed;
    SourceRevision currentWindow;

    ExecutionReceipt apply(const MovementCommand& command) {
        if (command.kind() != MovementCommandKind::interrupt
            && command.regionalRevision() != currentWindow)
            return {command.execution(),
                    command.sequence(),
                    ExecutionReceiptStatus::declined,
                    {ExecutionIssue::movementFailure, MovementStatus::stale},
                    observed};
        require(command.before().version == observed.version
                    && command.before().body.value == body.value,
                "host binds the atomic check to the observation and body");
        const auto& movement = command.candidate().request();
        if (command.kind() == MovementCommandKind::begin) {
            require(!observed.owner && observed.state == movement.initial, "fresh physical grant");
            observed.owner = command.execution();
        } else if (command.kind() == MovementCommandKind::interrupt) {
            require(observed.owner == command.execution() && !command.regionalRevision(),
                    "stop uses the current physical grant regardless of region revision");
            observed.state.velocity = {};
            observed.owner.reset();
        } else {
            require(command.kind() == MovementCommandKind::advance
                        && observed.owner == command.execution(),
                    "same physical grant");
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
            if (command.final())
                observed.owner.reset();
        }
        ++observed.version;
        return {command.execution(),
                command.sequence(),
                ExecutionReceiptStatus::applied,
                {},
                observed,
                {},
                command.regionalRevision()};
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
        else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Regional movement: %s\n", error.what());
        return 1;
    }
}
