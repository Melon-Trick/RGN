// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/regional_movement.h>
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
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
using rgn_tests::box;
using rgn_tests::TrackingResource;
constexpr MovementBody body{1};
constexpr MovementSupport floorSupport{1};
constexpr SourceRevision worldRevision{51, 1}, modelRevision{52, 1};
constexpr Vec3 atlasOrigin{1024, -2048, 4096}, fixtureGravity{0, -8, 0};
constexpr double tileSize = 16, wallBegin = 6, wallEnd = 10, wallTop = 5;
constexpr double radius = .25, reach = 10, duration = 2, step = 1;
constexpr std::uint64_t firstRegion = 100, credits = 20'000'000;
constexpr std::size_t windowBytes = 1 << 20;
constexpr SearchState entryId{0}, exitId{1};

enum class Domain {
    ground,
    volume
};

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

std::optional<MovementSupport> support(Domain domain) noexcept {
    return domain == Domain::ground ? std::optional{floorSupport} : std::nullopt;
}
Vec3 origin(std::uint64_t tile) noexcept {
    return atlasOrigin + Vec3{tileSize * static_cast<double>(tile), 0, 0};
}
MovementState anchor(Domain domain, bool exit) noexcept {
    return {{exit ? 14. : 2., domain == Domain::ground ? radius : 3., 4}, {}, support(domain), 7};
}

struct TileGeometry final : GroundStateSampler, VolumeGeometry {
    SourceRevision version;

    explicit TileGeometry(SourceRevision revision) : version(revision) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    VolumeCheck classify(const Aabb& region, WorkContext& context) override {
        if (!context.work.consume(1))
            return {VolumeStatus::workLimit, VolumeRegion::unknown};
        const auto solid = box({wallBegin, 0, 0}, {wallEnd, tileSize, wallTop});
        return {VolumeStatus::ready,
                rgn_tests::contains(solid, region) ? VolumeRegion::blocked
                : solid.overlaps(region)           ? VolumeRegion::mixed
                                                   : VolumeRegion::free};
    }
    Status sample(const GroundMesh&,
                  std::uint32_t,
                  Vec3 local,
                  GroundStateSink& sink,
                  WorkContext& context) override {
        if (!context.work.consume(1))
            return Status::workLimit;
        local.y = radius;
        return sink.offer({local, {}, floorSupport, 7}) ? Status::ready : Status::invalid;
    }
};

constexpr std::array<Triangle, 2> floorStrip(double left, double right, double bottom) noexcept {
    const Vec3 a{left, 0, bottom}, b{left, 0, tileSize};
    const Vec3 c{right, 0, tileSize}, d{right, 0, bottom};
    return {{{a, b, c}, {a, c, d}}};
}

std::shared_ptr<const MovementModel> model(Domain domain) {
    const bool ground = domain == Domain::ground;
    auto built = MovementBuilder()
                     .kinematics({24, 48, reach, duration}, MovementMetric::spatial)
                     .objective({1, 0, 0})
                     .contacts(ground ? MovementContact::continuousSupport
                                      : MovementContact::endpointSupport,
                               ground ? EndpointSupport::required : EndpointSupport::forbidden)
                     .velocityTransfer(std::nullopt)
                     .controlAcceleration(56)
                     .build(modelRevision);
    require(bool(built.model), "declared native movement model");
    return std::move(built.model);
}

struct Tile {
    TileGeometry geometry;
    std::unique_ptr<GroundMesh> mesh;
    std::unique_ptr<Volume> volume;
    std::unique_ptr<MovementSource> source;

    explicit Tile(SourceRevision revision) : geometry(revision) {}
};

struct Atlas final : RegionalMovementProvider {
    Domain domain;
    std::shared_ptr<const MovementModel> movement;
    std::optional<std::uint64_t> absent;
    std::size_t loads{};

    explicit Atlas(Domain domain) : domain(domain), movement(model(domain)) {}

    RegionalMovementRequest request(std::uint64_t index, bool open = true) const {
        return {{{firstRegion + index, 1}, entryId},
                {{firstRegion + index + 1, 1}, entryId},
                open ? std::optional(RegionalMovementPort{exitId, entryId, movement, duration})
                     : std::nullopt,
                body,
                {53, index + 1}};
    }

    Status buildGround(Tile& tile,
                       std::span<const MovementChoice> choices,
                       WorkBudget& work,
                       std::pmr::memory_resource& memory) const {
        constexpr auto left = floorStrip(0, wallBegin, 0);
        constexpr auto passage = floorStrip(wallBegin, wallEnd, wallTop);
        constexpr auto right = floorStrip(wallEnd, tileSize, 0);
        constexpr std::array floor{left[0], left[1], passage[0], passage[1], right[0], right[1]};
        const auto revision = tile.geometry.revision();
        auto built = RecastGroundBuilder().build(
            {floor, {{}, GroundUpAxis::positiveY}, box({-1, -1, -1}, {17, 2, 17}), revision},
            {.5, .25, 1, radius, 0, 45, 1.3F, 12, 0, 0, 6, .0001},
            {windowBytes, windowBytes, 4096},
            work,
            memory);
        if (!built.mesh)
            return built.status == GroundBuildStatus::workLimit ? Status::workLimit
                                                                : Status::invalid;
        require(built.mesh->polygons().size() > 1, "Ground region has native polygon detail");
        tile.mesh = std::move(built.mesh);
        const std::array anchors{anchor(domain, false), anchor(domain, true)};
        auto source = buildGroundMovementSource(*tile.mesh,
                                                tile.geometry,
                                                choices,
                                                body,
                                                {2, .5},
                                                {256, windowBytes},
                                                revision,
                                                work,
                                                memory,
                                                anchors);
        if (source.source) {
            const auto states = source.source->states();
            require(states.size() > anchors.size() && states[entryId.value] == anchors[0]
                        && states[exitId.value] == anchors[1],
                    "Ground region retains both anchor IDs");
            tile.source = std::move(source.source);
        }
        return source.status;
    }

    Status buildVolume(Tile& tile,
                       std::span<const MovementChoice> choices,
                       WorkBudget& work,
                       std::pmr::memory_resource& memory) const {
        const auto revision = tile.geometry.revision();
        auto built =
            SparseVolumeBuilder().build(tile.geometry,
                                        {box({}, {tileSize, tileSize, tileSize}), {}, revision},
                                        VolumeSettings(3),
                                        {windowBytes, windowBytes, 4096},
                                        work,
                                        memory);
        if (!built.volume)
            return built.status == VolumeStatus::workLimit ? Status::workLimit : Status::invalid;
        require(built.statistics.branches > 1 && built.statistics.freeLeaves > 1,
                "Volume region has sparse native detail");
        tile.volume = std::move(built.volume);
        const std::array variants{VolumeMovementVariant{{}, 7}};
        auto source = buildVolumeMovementSource(*tile.volume,
                                                anchor(domain, false),
                                                anchor(domain, true),
                                                variants,
                                                choices,
                                                body,
                                                {windowBytes, windowBytes, 512},
                                                revision,
                                                work,
                                                memory);
        if (source.source) {
            require(source.initialState == entryId && source.goalState == exitId,
                    "Volume region keeps its declared anchor identities");
            tile.source = std::move(source.source);
        }
        return source.status;
    }

    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        if (revision.identity < firstRegion || revision.identity == absent)
            return {Status::missingData, {}};
        if (revision.revision != 1)
            return {Status::stale, {}};
        auto tile =
            std::allocate_shared<Tile>(std::pmr::polymorphic_allocator<Tile>(&memory), revision);
        const std::array times{duration};
        const std::array choices{MovementChoice{movement, reach, times}};
        const auto status = domain == Domain::ground ? buildGround(*tile, choices, work, memory)
                                                     : buildVolume(*tile, choices, work, memory);
        if (status != Status::ready || !tile->source)
            return {status, {}};
        ++loads;
        const auto offset = origin(revision.identity - firstRegion);
        return {Status::ready,
                LoadedMovementRegion{{tile, tile->source.get()},
                                     box(offset, offset + Vec3{tileSize, tileSize, tileSize}),
                                     offset,
                                     {},
                                     1e-10}};
    }
};

struct PhysicalWorld final : MovementWorld {
    Domain domain;
    bool blockedPort;

    PhysicalWorld(Domain domain, bool blocked = false) : domain(domain), blockedPort(blocked) {}
    SourceRevision revision() const noexcept override {
        return worldRevision;
    }
    Vec3 gravity() const noexcept override {
        return fixtureGravity;
    }
    bool inSection(Vec3 p) const noexcept {
        return p.x >= 0 && p.y >= radius && p.y <= tileSize - radius && p.z >= radius
               && p.z <= tileSize - radius && (domain != Domain::ground || p.y == radius);
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory&,
                               WorkContext& context) override {
        const auto answer = [](MovementStatus status,
                               MovementRefusal refusal = MovementRefusal::none) {
            return MovementBodyCheck{
                status, refusal, MovementCoverage::wholeMovement, worldRevision};
        };
        const auto& request = candidate.request();
        const auto expected = support(domain);
        if (candidate.modelRevision() != modelRevision || request.body.value != body.value
            || request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{}
            || request.initial.support != expected || request.terminal.support != expected
            || request.initial.hostState != 7 || request.terminal.hostState != 7)
            return answer(MovementStatus::unsupported, MovementRefusal::capability);
        auto a = request.initial.position - atlasOrigin,
             b = request.terminal.position - atlasOrigin;
        if (!inSection(a) || !inSection(b))
            return answer(MovementStatus::refused, MovementRefusal::collision);
        if (b.x < a.x)
            std::swap(a, b);
        if (blockedPort && a.x < tileSize && b.x >= tileSize)
            return answer(MovementStatus::refused, MovementRefusal::collision);
        // Rest-to-rest cubic follows the segment monotonically. Intersect its
        // X interval with each touched expanded wall, then bound Z on that
        // interval. Full-height walls and a convex cross-section remove any
        // other escape direction. O(K) work/O(1) scratch for K touched strips.
        const auto first = std::floor((a.x - radius) / tileSize);
        const auto last = std::floor((b.x + radius) / tileSize);
        for (auto tile = first; tile <= last; ++tile) {
            if (!context.work.consume(1))
                return answer(MovementStatus::workLimit);
            const auto lo = std::max(a.x, tile * tileSize + wallBegin - radius);
            const auto hi = std::min(b.x, tile * tileSize + wallEnd + radius);
            if (lo > hi)
                continue;
            const auto z = [&](double x) { return a.z + (b.z - a.z) * ((x - a.x) / (b.x - a.x)); };
            const auto clearance = a.x == b.x ? std::min(a.z, b.z) : std::min(z(lo), z(hi));
            if (clearance <= wallTop + radius)
                return answer(MovementStatus::refused, MovementRefusal::collision);
        }
        return answer(MovementStatus::ready);
    }
};

NavigationBuild plan(RegionalMovementWindow window,
                     PhysicalWorld& world,
                     WorkBudget& work,
                     std::pmr::memory_resource& memory) {
    const NavigationSettings settings{std::string(searchAlgorithms::aStar),
                                      {2048, 8192, windowBytes},
                                      {4096, 1e-7, 1e-7},
                                      {64, windowBytes, windowBytes},
                                      {1e-7, 1e-7, 0, step, 4096},
                                      windowBytes};
    const auto config = NavigationConfigurationBuilder()
                            .common(settings, {54, 1})
                            .requestPolicy({})
                            .resolve({55, 1}, 256);
    require(bool(config.configuration), "native window planning configuration");
    SearchRegistry registry;
    return NavigationBuilder()
        .body(body, world)
        .configuration(*config.configuration)
        .search(registry)
        .buildRegional(std::move(window), work, memory);
}

void hold(MovementObservation& observation, const PhysicalWorld& world) {
    require(!observation.owner && observation.state.velocity == Vec3{}
                && observation.state.support == support(world.domain)
                && world.inSection(observation.state.position - atlasOrigin),
            "port is an observed rest state in the declared physical domain");
    // Unit-mass analytic host: the floor reaction or active hover thrust
    // cancels uniform gravity. The test clocks this hold as a physical step.
    const Vec3 reaction{0, 8, 0};
    const auto acceleration = world.gravity() + reaction;
    observation.state.position = observation.state.position + observation.state.velocity * step
                                 + acceleration * (.5 * step * step);
    observation.state.velocity = observation.state.velocity + acceleration * step;
    observation.time += step;
    ++observation.version;
}

struct Metrics {
    std::uint64_t work{}, loadWork{};
    std::size_t peak{}, loadPeak{}, phases{};
};

Metrics run(Domain domain, std::uint64_t count) {
    Atlas atlas(domain);
    PhysicalWorld world(domain);
    TrackingResource memory;
    WorkBudget work(credits);
    auto initial = anchor(domain, false);
    initial.position = initial.position + origin(0);
    MovementObservation observed{body, world.revision(), 1, 0, initial, {}};
    Metrics result;
    for (std::uint64_t index = 0; index < count; ++index) {
        const auto request = atlas.request(index);
        auto loaded = RegionalMovementWindow::build(atlas, request, windowBytes, work, memory);
        require(loaded.status == Status::ready && loaded.window
                    && loaded.statistics.residentBytes > 0,
                "real native window loaded under quota");
        result.loadWork += loaded.statistics.work;
        result.loadPeak = std::max(result.loadPeak, loaded.statistics.peakBytes);
        const auto endpoints = loaded.window->endpoints().request;
        require(observed.state == endpoints.initial && !observed.owner,
                "next window starts from maintained physical observation without projection");
        {
            auto built = plan(std::move(*loaded.window), world, work, memory);
            require(bool(built.plan), "native planning starts from both anchors");
            const auto report = built.plan->advance(4096);
            if (report.phase != NavigationPhase::ready)
                std::fprintf(stderr,
                             "native refinement phase=%d search=%d issue=%d source=%d\n",
                             int(report.phase),
                             int(report.search.status),
                             int(report.problem.issue),
                             int(report.problem.source));
            require(report.phase == NavigationPhase::ready,
                    "native path prepared around the obstacle");
            const auto phases = built.plan->prepared()->phases().size();
            require(phases >= 3, "route detours locally before the explicit port");
            result.phases += phases;
            auto execution = built.plan->execution({56, index + 1});
            require(bool(execution), "single passage authority");
            const auto gate = origin(index).x + (wallBegin + wallEnd) / 2;
            bool crossed = false;
            for (std::size_t tick = 0; tick < 3 * phases; ++tick) {
                const auto proposed = execution->propose(observed, step);
                require(proposed.command && proposed.command->regionalRevision() == request.revision
                            && proposed.command->before().version == observed.version,
                        "host checks current regional stamp and observation before effects");
                const auto& command = *proposed.command;
                const auto& movement = command.candidate().request();
                if (command.kind() == MovementCommandKind::advance) {
                    require(observed.owner == command.execution(),
                            "moving under the existing grant");
                    const auto before = observed.state.position;
                    const auto u = command.end() / movement.duration;
                    const auto delta = movement.terminal.position - movement.initial.position;
                    // Independent closed-form position/velocity, with fixed endpoints at rest.
                    observed.state.position =
                        movement.initial.position + delta * (u * u * (3 - 2 * u));
                    observed.state.velocity = delta * (6 * u * (1 - u) / movement.duration);
                    observed.time += command.end() - command.begin();
                    const auto after = observed.state.position;
                    if (before.x < gate && after.x >= gate) {
                        const auto z =
                            before.z
                            + (after.z - before.z) * ((gate - before.x) / (after.x - before.x));
                        require(z > atlasOrigin.z + wallTop + radius,
                                "observed body passes through the opening");
                        crossed = true;
                    }
                    if (command.final())
                        observed.owner.reset();
                } else {
                    const bool begin = command.kind() == MovementCommandKind::begin;
                    require(
                        (begin || command.kind() == MovementCommandKind::transition)
                            && observed.state == movement.initial
                            && (begin ? !observed.owner : observed.owner == command.execution()),
                        "physical handoff keeps state and exclusive owner");
                    observed.owner = command.execution();
                }
                ++observed.version;
                const auto beforeReceipt = memory.live;
                execution->acknowledge({command.execution(),
                                        command.sequence(),
                                        ExecutionReceiptStatus::applied,
                                        {},
                                        observed,
                                        {},
                                        request.revision});
                if (command.final())
                    require(
                        memory.live + loaded.statistics.residentBytes == beforeReceipt,
                        "final receipt returns both native leases while authority remains inspectable");
            }
            require(crossed && execution->arrival()
                        && execution->arrival()->state == endpoints.terminal
                        && observed.state == endpoints.terminal && !observed.owner,
                    "independently observed arrival past the port");
        }
        require(memory.live == 0, "no retained native geometry or search after this passage");
        if (index + 1 < count)
            hold(observed, world);
    }
    require(atlas.loads == 2 * count && observed.state.position.x == origin(count).x + 2
                && observed.time
                       == static_cast<double>(result.phases) * duration
                              + static_cast<double>(count - 1) * step,
            "all regions loaded on demand and all inter-window holds clocked");
    result.peak = memory.peak;
    result.work = work.used();
    std::printf(
        "native-regional domain=%s windows=%llu work=%llu load-work=%llu peak=%zu load-peak=%zu phases=%zu\n",
        domain == Domain::ground ? "ground" : "volume",
        static_cast<unsigned long long>(count),
        static_cast<unsigned long long>(result.work),
        static_cast<unsigned long long>(result.loadWork),
        result.peak,
        result.loadPeak,
        result.phases);
    return result;
}

void rolling(Domain domain) {
    const auto shortRoute = run(domain, 4), longRoute = run(domain, 12);
    require(shortRoute.peak == longRoute.peak && shortRoute.loadPeak == longRoute.loadPeak
                && longRoute.work == 3 * shortRoute.work
                && longRoute.loadWork == 3 * shortRoute.loadWork
                && longRoute.phases == 3 * shortRoute.phases,
            "same peak native residency as route length grows at fixed resolution");
}

void coverage() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        Atlas atlas(domain);
        TrackingResource memory;
        WorkBudget work(credits);
        atlas.absent = firstRegion + 1;
        auto missing =
            RegionalMovementWindow::build(atlas, atlas.request(0), windowBytes, work, memory);
        require(missing.status == Status::missingData && !missing.window && memory.live == 0,
                "unavailable destination retires the loaded origin");
        atlas.absent.reset();
        auto staleRequest = atlas.request(0);
        ++staleRequest.terminal.region.revision;
        auto stale = RegionalMovementWindow::build(atlas, staleRequest, windowBytes, work, memory);
        require(stale.status == Status::stale && !stale.window && memory.live == 0,
                "outdated native window is distinct from unknown coverage");
        for (const bool open : {false, true}) {
            PhysicalWorld world(domain, open);
            auto loaded = RegionalMovementWindow::build(
                atlas, atlas.request(0, open), windowBytes, work, memory);
            require(bool(loaded.window), "known boundary data loaded");
            auto built = plan(std::move(*loaded.window), world, work, memory);
            require(built.plan && built.plan->advance(4096).search.status == SearchStatus::noPath
                        && !built.plan->prepared() && memory.live == 0,
                    "declared closure or physical blockage has no executable crossing");
        }
    }
}

void resources() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        Atlas atlas(domain);
        TrackingResource memory;
        WorkBudget work(credits), limited(8);
        auto memoryRefusal =
            RegionalMovementWindow::build(atlas, atlas.request(0), 512, work, memory);
        require(memoryRefusal.status == Status::memoryLimit && !memoryRefusal.window
                    && memory.live == 0,
                "native geometry allocations obey the window byte grant");
        auto workRefusal =
            RegionalMovementWindow::build(atlas, atlas.request(0), windowBytes, limited, memory);
        require(workRefusal.status == Status::workLimit && !workRefusal.window && memory.live == 0,
                "native geometry construction obeys the window work grant");
    }
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "ground")
            rolling(Domain::ground);
        else if (category == "volume")
            rolling(Domain::volume);
        else if (category == "coverage")
            coverage();
        else if (category == "resources")
            resources();
        else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Native regional movement: %s\n", error.what());
        return 1;
    }
}
