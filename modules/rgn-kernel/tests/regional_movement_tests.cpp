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
    bool missingSecond{}, invalidateFirst{}, badBounds{}, scratch{};

    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        ++loads;
        if (!work.consume(1))
            return {Status::workLimit, {}};
        const bool second = revision.identity == secondRegion.identity;
        if (second && missingSecond)
            return {Status::missingData, {}};
        if (second && invalidateFirst && live[0])
            ++live[0]->version.revision;
        auto& slot = live[second ? 1 : 0];
        require(!slot, "test provider does not retain previous region");
        const double origin = second ? 12 : 10;
        const Vec3 local{.5, .5, .5};
        auto region = std::allocate_shared<Region>(
            std::pmr::polymorphic_allocator<Region>(&memory),
            second ? secondRegion : firstRegion,
            MovementState{local, {1, 0, 0}, MovementSupport{second ? 2U : 1U}, 7},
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
        require(request.body.value == body.value && request.initial.velocity == Vec3{1, 0, 0}
                    && request.terminal.velocity == request.initial.velocity
                    && request.initial.support == MovementSupport{1}
                    && request.terminal.support == MovementSupport{2}
                    && request.initial.hostState == 7 && request.terminal.hostState == 7,
                "full endpoint states and body reach the validator");
        require(bounds.status == MovementStatus::ready && bounds.bounds
                    && bounds.bounds->classify({11.5, .5, .5}) == PointRelation::inside,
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

NavigationBuild plan(RegionalMovementWindow& window,
                     World& world,
                     WorkBudget& work,
                     std::pmr::memory_resource& memory) {
    const NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                      {64, 256, bytes},
                                      {4096, 1e-10, 1e-10},
                                      {8, bytes, bytes},
                                      {0, 0, 0, 1, 4096},
                                      bytes};
    auto configuration = NavigationConfigurationBuilder()
                             .common(settings, {6, 1})
                             .requestPolicy({})
                             .resolve({7, 1}, 256);
    require(bool(configuration.configuration), "valid navigation configuration");
    const auto& endpoint = window.endpoints();
    SearchRegistry registry;
    return NavigationBuilder()
        .configuration(*configuration.configuration)
        .body(endpoint.request.body, world)
        .search(registry)
        .source(window.source(), endpoint.initial, endpoint.terminal)
        .build(endpoint.request.initial, endpoint.request.terminal, {8, 1}, work, memory);
}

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
    auto journey = plan(window, world, work, memory);
    require(journey.plan && journey.plan->advance(32).search.status == SearchStatus::found
                && journey.plan->prepared() && journey.plan->prepared()->phases().size() == 1
                && world.sweeps >= 2,
            "physical link passes search and sequence preparation");
    world.blocked = true;
    ++world.version.revision;
    auto refused = plan(window, world, work, memory);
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
    auto journey = plan(*built.window, world, work, memory);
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
    auto journey = plan(*built.window, world, work, memory);
    require(bool(journey.plan), "plan borrows coherent window");
    ++provider.live[1]->version.revision;
    const auto report = journey.plan->advance(32);
    require(report.phase == NavigationPhase::failed
                && report.problem.issue == NavigationIssue::stale && world.sweeps == 0,
            "revision change interrupts search before physical effects");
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
        else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Regional movement: %s\n", error.what());
        return 1;
    }
}
