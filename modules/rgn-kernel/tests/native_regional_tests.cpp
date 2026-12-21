// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_builder.h>
#include <rgn/mission/robot.h>
#include <rgn/mission/robot_regional.h>
#include <rgn/navigation/navigation.h>
#include <rgn/navigation/regional_route.h>
#include <rgn/planning/joined_movement.h>
#include <rgn/planning/regional_geometry_cache.h>
#include <rgn/planning/regional_geometry_streaming.h>
#include <rgn/planning/regional_movement.h>
#include <rgn/planning/regional_route.h>
#include <rgn/planning/regional_route_search.h>
#include <rgn/support/quota_resource.h>
#include "support/geometry_executor.h"
#include "support/regional_probe.h"
#include "support/tracking_resource.h"
#include "support/volume_scene.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <latch>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {
using namespace rgn;
using Status = SearchSourceStatus;
using rgn_tests::box;
using rgn_tests::FixtureGeometryExecutor;
using rgn_tests::TrackingResource;
using rgn_tests::RegionalProbe;
constexpr MovementBody body{1};
constexpr MovementSupport floorSupport{1};
constexpr SourceRevision worldRevision{51, 1}, modelRevision{52, 1};
constexpr SourceRevision constrainedPortRevision{52, 2};
constexpr Vec3 atlasOrigin{1024, -2048, 4096}, fixtureGravity{0, -8, 0};
constexpr double tileSize = 16, wallBegin = 6, wallEnd = 10, wallTop = 5;
constexpr double radius = .25, reach = 10, duration = 2, step = 1;
constexpr Vec3 portVelocity{1, 0, 0};
constexpr unsigned sweepDepth = 8;
constexpr std::uint64_t firstRegion = 100, credits = 20'000'000;
constexpr std::size_t windowBytes = 1 << 20;
constexpr RegionalGeometryReservation fixtureDetailReservation{windowBytes, 1024};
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
Vec3 origin(std::uint64_t tile, Vec3 translation = atlasOrigin) noexcept {
    return translation + Vec3{tileSize * static_cast<double>(tile), 0, 0};
}
MovementState anchor(Domain domain, bool exit, bool moving = false) noexcept {
    return {{exit ? 14. : 2., domain == Domain::ground ? radius : 3., 4},
            moving && !exit ? portVelocity : Vec3{},
            support(domain),
            7};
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

std::shared_ptr<const MovementModel>
model(Domain domain, double maximumRange = reach, SourceRevision revision = modelRevision) {
    const bool ground = domain == Domain::ground;
    auto built = MovementBuilder()
                     .kinematics({24, 48, maximumRange, duration}, MovementMetric::spatial)
                     .objective({1, 0, 0})
                     .contacts(ground ? MovementContact::continuousSupport
                                      : MovementContact::endpointSupport,
                               ground ? EndpointSupport::required : EndpointSupport::forbidden)
                     .velocityTransfer(std::nullopt)
                     .controlAcceleration(56)
                     .build(revision);
    require(bool(built.model), "declared native movement model");
    return std::move(built.model);
}

struct TileDetail {
    TileGeometry geometry;
    std::unique_ptr<GroundMesh> mesh;
    std::unique_ptr<Volume> volume;

    explicit TileDetail(SourceRevision revision) : geometry(revision) {}
};

struct Tile : TileDetail {
    using TileDetail::TileDetail;
    std::unique_ptr<MovementSource> source;
};

struct SharedTile {
    std::shared_ptr<TileDetail> detail;
    std::unique_ptr<MovementSource> source;
};

struct SharedDetails {
    QuotaResource memory;
    std::span<std::weak_ptr<TileDetail>> slots;
    std::size_t builds{}, hits{};

    SharedDetails(std::size_t limit,
                  std::pmr::memory_resource& upstream,
                  std::span<std::weak_ptr<TileDetail>> slots)
        : memory(limit, upstream), slots(slots) {}

    ~SharedDetails() {
        for (auto& slot : slots)
            slot.reset();
    }
};

struct RegionalTiming {
    std::chrono::nanoseconds provider{}, preparation{};
};

struct Atlas final : RegionalMovementProvider, RegionalGeometryBuilder {
    Domain domain;
    bool moving;
    Vec3 translation;
    double roundTripError;
    std::shared_ptr<const MovementModel> movement;
    std::optional<std::uint64_t> absent;
    std::optional<std::pair<SourceRevision, MovementState>> revisedEntry;
    std::size_t loads{};
    std::size_t delayLoad{};
    std::uint64_t loadWork{}, retainedBuildWork{};
    MovementBody actor = body;
    SharedDetails* shared{};
    RegionalGeometryCache* cache{};
    bool streaming{};
    std::size_t retainedBuilds{}, retainedHits{};
    RegionalTiming* timing{};
    bool catalogued{};
    bool substituteSelection{};

    explicit Atlas(Domain domain,
                   bool moving = false,
                   Vec3 translation = atlasOrigin,
                   double roundTripError = 1e-10)
        : domain(domain), moving(moving), translation(translation), roundTripError(roundTripError),
          movement(model(domain)) {}

    RegionalMovementRequest request(std::uint64_t index, bool open = true) const {
        return {{{firstRegion + index, 1}, entryId},
                {{firstRegion + index + 1, 1}, entryId},
                open ? std::optional(RegionalMovementPort{exitId, entryId, movement, duration})
                     : std::nullopt,
                actor,
                {53, index + 1}};
    }

    RegionalMovementRequest localRequest(std::uint64_t index) const {
        const SourceRevision region{firstRegion + index, 1};
        return {{region, entryId}, {region, exitId}, {}, actor, {53, index + 1}};
    }

    MovementState entry(SourceRevision region) const {
        return revisedEntry && revisedEntry->first == region ? revisedEntry->second
                                                             : anchor(domain, false, moving);
    }

    Status
    buildGroundDetail(TileDetail& tile, WorkBudget& work, std::pmr::memory_resource& memory) const {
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
        return Status::ready;
    }

    Status buildGroundSource(TileDetail& tile,
                             std::unique_ptr<MovementSource>& result,
                             std::span<const MovementChoice> choices,
                             WorkBudget& work,
                             std::pmr::memory_resource& memory) const {
        const std::array anchors{entry(tile.geometry.revision()), anchor(domain, true, moving)};
        auto source = buildGroundMovementSource(*tile.mesh,
                                                tile.geometry,
                                                choices,
                                                actor,
                                                {2, .5},
                                                {256, windowBytes},
                                                tile.geometry.revision(),
                                                work,
                                                memory,
                                                anchors);
        if (source.source) {
            const auto states = source.source->states();
            require(states.size() > anchors.size() && states[entryId.value] == anchors[0]
                        && states[exitId.value] == anchors[1],
                    "Ground region retains both anchor IDs");
            result = std::move(source.source);
        }
        return source.status;
    }

    Status
    buildVolumeDetail(TileDetail& tile, WorkBudget& work, std::pmr::memory_resource& memory) const {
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
        return Status::ready;
    }

    Status buildVolumeSource(TileDetail& tile,
                             std::unique_ptr<MovementSource>& result,
                             std::span<const MovementChoice> choices,
                             WorkBudget& work,
                             std::pmr::memory_resource& memory) const {
        const std::array variants{VolumeMovementVariant{{}, 7}};
        auto source = buildVolumeMovementSource(*tile.volume,
                                                entry(tile.geometry.revision()),
                                                anchor(domain, true, moving),
                                                variants,
                                                choices,
                                                actor,
                                                {windowBytes, windowBytes, 512},
                                                tile.geometry.revision(),
                                                work,
                                                memory);
        if (source.source) {
            require(source.initialState == entryId && source.goalState == exitId,
                    "Volume region keeps its declared anchor identities");
            result = std::move(source.source);
        }
        return source.status;
    }

    Status buildDetail(TileDetail& tile, WorkBudget& work, std::pmr::memory_resource& memory) {
        return domain == Domain::ground ? buildGroundDetail(tile, work, memory)
                                        : buildVolumeDetail(tile, work, memory);
    }

    NavigationSourceDomain sourceDomain() const noexcept {
        return domain == Domain::ground ? NavigationSourceDomain::ground
                                        : NavigationSourceDomain::volume;
    }

    RegionalGeometryKey detailKey(SourceRevision region) const noexcept {
        return {worldRevision, region, {93, 1}, sourceDomain()};
    }

    RegionalGeometryProduct build(const RegionalGeometryKey& key,
                                  RegionalGeometryReservation reservation,
                                  WorkBudget& work,
                                  std::pmr::memory_resource& memory) override {
        ++retainedBuilds;
        if (key.domain != sourceDomain())
            return {Status::unsupported, {}};
        if (reservation.maximumExternalBytes < fixtureDetailReservation.maximumExternalBytes)
            return {Status::memoryLimit, {}};
        TileDetail tile(key.region);
        const auto before = work.used();
        const auto status = buildDetail(tile, work, memory);
        retainedBuildWork += work.used() - before;
        if (status != Status::ready)
            return {status, {}};
        if (domain == Domain::ground)
            return {Status::ready, std::move(tile.mesh)};
        return {Status::ready, std::move(tile.volume)};
    }

    RegionalMovementLoad loadedRegion(std::shared_ptr<MovementSource> source,
                                      SourceRevision revision) {
        ++loads;
        if (loads == delayLoad)
            std::this_thread::sleep_for(std::chrono::milliseconds{40});
        const auto offset = origin(revision.identity - firstRegion, translation);
        return {Status::ready,
                LoadedMovementRegion{std::move(source),
                                     box(offset, offset + Vec3{tileSize, tileSize, tileSize}),
                                     offset,
                                     {},
                                     roundTripError,
                                     {},
                                     sourceDomain()}};
    }

    RegionalMovementLoad loadResident(SourceRevision revision,
                                      std::span<const MovementChoice> choices,
                                      WorkBudget& work,
                                      std::pmr::memory_resource& memory) {
        auto acquired =
            streaming ? cache->lookup(detailKey(revision), work)
                      : cache->acquire(detailKey(revision), fixtureDetailReservation, *this, work);
        if (acquired.status != Status::ready)
            return {acquired.status, {}};
        retainedHits += acquired.reused;
        const auto start = entry(revision);
        const auto exit = anchor(domain, true, moving);
        const auto prepare = [&] {
            if (domain == Domain::ground) {
                TileGeometry sampler(revision);
                const std::array anchors{start, exit};
                return buildRegionalGroundSource(std::move(acquired.geometry),
                                                 sampler,
                                                 anchors,
                                                 choices,
                                                 actor,
                                                 {2, .5},
                                                 {256, windowBytes},
                                                 revision,
                                                 work,
                                                 memory);
            }
            const std::array variants{VolumeMovementVariant{{}, 7}};
            return buildRegionalVolumeSource(std::move(acquired.geometry),
                                             start,
                                             exit,
                                             variants,
                                             choices,
                                             actor,
                                             {windowBytes, windowBytes, 512},
                                             revision,
                                             work,
                                             memory);
        };
        auto built = prepare();
        if (!built.source)
            return {built.status, {}};
        return loadedRegion(std::move(built.source), revision);
    }

    RegionalMovementLoad loadTile(SourceRevision revision,
                                  std::span<const MovementChoice> choices,
                                  WorkBudget& work,
                                  std::pmr::memory_resource& memory) {
        if (cache)
            return loadResident(revision, choices, work, memory);
        const auto finish = [&](auto owner, TileDetail& tile) -> RegionalMovementLoad {
            const auto status = domain == Domain::ground
                                    ? buildGroundSource(tile, owner->source, choices, work, memory)
                                    : buildVolumeSource(tile, owner->source, choices, work, memory);
            if (status != Status::ready || !owner->source)
                return {status, {}};
            auto* source = owner->source.get();
            return loadedRegion({std::move(owner), source}, revision);
        };
        if (!shared) {
            auto tile = std::allocate_shared<Tile>(std::pmr::polymorphic_allocator<Tile>(&memory),
                                                   revision);
            if (const auto status = buildDetail(*tile, work, memory); status != Status::ready)
                return {status, {}};
            return finish(tile, *tile);
        }

        const auto index = revision.identity - firstRegion;
        if (index >= shared->slots.size())
            return {Status::missingData, {}};
        // One indexed lookup and one lease per region and body. A hit does
        // O(1) work and allocates no detail. A miss pays the normal build,
        // once, under the shared quota. The weak slot retains only the fixed
        // allocate_shared control allocation after the last lease.
        auto& slot = shared->slots[index];
        auto detail = slot.lock();
        if (detail) {
            ++shared->hits;
        } else {
            slot.reset();
            try {
                detail = std::allocate_shared<TileDetail>(
                    std::pmr::polymorphic_allocator<TileDetail>(&shared->memory), revision);
            } catch (const std::bad_alloc&) {
                return {shared->memory.allocationFailed() ? Status::allocationFailure
                                                          : Status::memoryLimit,
                        {}};
            }
            if (const auto status = buildDetail(*detail, work, shared->memory);
                status != Status::ready)
                return {shared->memory.exhausted() && !shared->memory.allocationFailed()
                            ? Status::memoryLimit
                            : status,
                        {}};
            slot = detail;
            ++shared->builds;
        }
        auto owner =
            std::allocate_shared<SharedTile>(std::pmr::polymorphic_allocator<SharedTile>(&memory));
        owner->detail = detail;
        return finish(std::move(owner), *detail);
    }

    RegionalMovementLoad
    load(SourceRevision revision, WorkBudget& work, std::pmr::memory_resource& memory) override {
        const std::array times{duration};
        const std::array choices{MovementChoice{movement, reach, times}};
        return loadWithChoices(revision, choices, work, memory);
    }

    RegionalMovementLoad loadSelected(SourceRevision revision,
                                      const NavigationConfiguration& selection,
                                      WorkBudget& work,
                                      std::pmr::memory_resource& memory) override {
        if (!catalogued)
            return RegionalMovementProvider::loadSelected(revision, selection, work, memory);
        if (substituteSelection)
            return load(revision, work, memory);
        return loadWithChoices(revision, selection.movementChoices(), work, memory);
    }

    RegionalMovementLoad loadWithChoices(SourceRevision revision,
                                         std::span<const MovementChoice> choices,
                                         WorkBudget& work,
                                         std::pmr::memory_resource& memory) {
        const auto acquire = [&]() -> RegionalMovementLoad {
            if (revision.identity < firstRegion || revision.identity == absent)
                return {Status::missingData, {}};
            if (revision.revision != 1 && !streaming)
                return {Status::stale, {}};
            const auto before = work.used();
            auto loaded = loadTile(revision, choices, work, memory);
            loadWork += work.used() - before;
            return loaded;
        };
        if (!timing)
            return acquire();
        const auto start = std::chrono::steady_clock::now();
        auto loaded = acquire();
        timing->provider += std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now() - start);
        return loaded;
    }
};

enum class LookupFault {
    none,
    unavailable,
    missingPort,
    invalidDuration,
    changedRevision,
    scratch
};

struct AtlasTopology final : RegionalRouteTopology {
    static constexpr SearchAction preferred{1}, alternate{2}, local{3};
    const Atlas& atlas;
    const std::uint64_t destination;
    SourceRevision version{58, 1};
    bool preferredClosed{}, allClosed{}, partial{};
    std::optional<SourceRevision> revisedRegion;
    std::optional<SearchState> missingFrom;
    std::optional<SearchState> constrainedFrom;
    std::shared_ptr<const MovementModel> constrained;
    LookupFault fault{};
    std::size_t anchorCalls{}, linkCalls{};

    AtlasTopology(const Atlas& atlas, std::uint64_t windows) : atlas(atlas), destination(windows) {}

    SourceRevision revision() const noexcept override {
        return version;
    }
    Status exhaustionStatus() const noexcept override {
        return partial ? Status::missingData : Status::ready;
    }
    SearchEvaluation evaluate(SearchState state, WorkContext&) override {
        if (state.value > destination)
            return {Status::invalid, false, 0};
        return {Status::ready,
                state.value == destination,
                static_cast<double>(destination - state.value)};
    }
    Status expand(SearchState from, SearchTransitionSink& sink, WorkContext&) override {
        if (from.value >= destination)
            return from.value == destination ? Status::ready : Status::invalid;
        if (from == missingFrom)
            return Status::ready; // The snapshot can enumerate only its known arcs.
        const SearchState target{from.value + 1};
        if (target.value == destination) {
            (void)sink.offer({target, local, 2, 0});
        } else if (!allClosed) {
            if (!preferredClosed && !sink.offer({target, preferred, 1, 0}))
                return Status::ready;
            (void)sink.offer({target, alternate, 3, 0});
        }
        return Status::ready;
    }
    RegionalRouteAnchor anchor(SearchState state, WorkContext&) override {
        ++anchorCalls;
        if (state.value > destination)
            return {Status::invalid, {}};
        const auto region = firstRegion + std::min(state.value, destination - 1);
        const auto revision = revisedRegion && revisedRegion->identity == region
                                  ? *revisedRegion
                                  : SourceRevision{region, 1};
        return {Status::ready,
                RegionalMovementAnchor{revision, state.value == destination ? exitId : entryId}};
    }
    RegionalRouteLink
    link(SearchState from, SearchState target, SearchAction action, WorkContext& context) override {
        ++linkCalls;
        if (from.value >= destination || target.value != from.value + 1)
            return {Status::invalid, {}};
        if (from == missingFrom)
            return {Status::missingData, {}};
        if (target.value == destination)
            return {action == local ? Status::ready : Status::invalid, {}};
        if (allClosed || (action != alternate && (action != preferred || preferredClosed)))
            return {Status::invalid, {}};
        if (fault == LookupFault::unavailable)
            return {Status::missingData, {}};
        if (fault == LookupFault::missingPort)
            return {Status::ready, {}};
        if (fault == LookupFault::changedRevision)
            ++version.revision;
        if (fault == LookupFault::scratch)
            (void)context.memory.allocate(32); // Scratch is reclaimed by the resolver.
        const auto portTime = action == preferred ? duration : duration - step;
        const auto& movement =
            action == preferred && from == constrainedFrom ? constrained : atlas.movement;
        return {
            Status::ready,
            RegionalMovementPort{
                exitId, entryId, movement, fault == LookupFault::invalidDuration ? 0 : portTime}};
    }
};

SearchReport selectRoute(RegionalRouteTopology& topology,
                         SearchState start,
                         std::string_view strategy,
                         SearchLimits limits,
                         WorkBudget& work,
                         TrackingResource& memory,
                         std::pmr::vector<SearchPathStep>& path) {
    SearchRegistry registry;
    auto search = registry.create(strategy, topology, start, work, limits, memory);
    require(search.status == SearchCreationStatus::ready && search.query,
            "abstract route uses the common static registry");
    const auto report = search.query->advance(4096);
    if (report.status == SearchStatus::found) {
        require(report.pathSize <= limits.maximumStates
                    && report.pathSize <= windowBytes / sizeof(SearchPathStep),
                "copy the compact path under the fixture's explicit output cap");
        path.resize(report.pathSize);
        require(search.query->copyPath(path) == SearchCopyStatus::copied,
                "copy the selected states and directed actions");
    }
    return report;
}

struct PhysicalWorld final : MovementWorld {
    std::optional<MovementState> unavailableDeparture{};
    Domain domain;
    bool blockedPort;
    Vec3 translation;
    SourceRevision version = worldRevision;
    MovementBody actor = body;

    PhysicalWorld(Domain domain, bool blocked = false, Vec3 translation = atlasOrigin)
        : domain(domain), blockedPort(blocked), translation(translation) {}
    SourceRevision revision() const noexcept override {
        return version;
    }
    Vec3 gravity() const noexcept override {
        return fixtureGravity;
    }
    MovementBodyCheck
    wholeMovement(MovementStatus status,
                  MovementRefusal refusal = MovementRefusal::none) const noexcept {
        return {status, refusal, MovementCoverage::wholeMovement, version};
    }
    bool inSection(Vec3 p) const noexcept {
        return p.x >= 0 && p.y >= radius && p.y <= tileSize - radius && p.z >= radius
               && p.z <= tileSize - radius && (domain != Domain::ground || p.y == radius);
    }
    MovementStatus sweep(MovementTrajectory& trajectory,
                         double begin,
                         double end,
                         unsigned depth,
                         WorkContext& context) const {
        const auto bounds = trajectory.bounds(begin, end);
        if (bounds.status != MovementStatus::ready)
            return bounds.status;
        if (!bounds.bounds)
            return MovementStatus::unsupported;
        const auto low = bounds.bounds->minimum() - translation;
        const auto high = bounds.bounds->maximum() - translation;
        // Ground Y is constant by the cubic endpoint conditions checked below.
        // All walls span the permitted Y range, so only X/Z separate them.
        const bool inBounds =
            low.x >= 0 && low.z >= radius && high.z <= tileSize - radius
            && (domain == Domain::ground || (low.y >= radius && high.y <= tileSize - radius));
        if (inBounds) {
            const auto first = std::floor((low.x - radius) / tileSize);
            const auto last = std::floor((high.x + radius) / tileSize);
            bool clear = true;
            for (auto tile = first; tile <= last; ++tile) {
                if (!context.work.consume(1))
                    return MovementStatus::workLimit;
                if (low.x <= tile * tileSize + wallEnd + radius
                    && high.x >= tile * tileSize + wallBegin - radius
                    && low.z <= wallTop + radius) {
                    clear = false;
                    break;
                }
            }
            if (clear)
                return MovementStatus::ready;
        }
        if (depth == 0)
            return MovementStatus::refused;
        // At most O(K * 2^D) work and O(D) stack for K strips per bound and
        // depth D. Outward model bounds certify each interval, including all
        // unsampled times. Ambiguity at the depth limit never admits motion.
        const auto middle = begin + (end - begin) * .5;
        const auto left = sweep(trajectory, begin, middle, depth - 1, context);
        return left == MovementStatus::ready ? sweep(trajectory, middle, end, depth - 1, context)
                                             : left;
    }
    MovementBodyCheck validate(const MovementCandidate& candidate,
                               MovementTrajectory& trajectory,
                               WorkContext& context) override {
        const auto& request = candidate.request();
        if (unavailableDeparture == request.initial)
            return wholeMovement(MovementStatus::missingData);
        const auto expected = support(domain);
        if (candidate.modelRevision() != modelRevision || request.body.value != actor.value
            || (domain == Domain::ground
                && (request.initial.velocity.y != 0 || request.terminal.velocity.y != 0))
            || request.initial.support != expected || request.terminal.support != expected
            || request.initial.hostState != 7 || request.terminal.hostState != 7)
            return wholeMovement(MovementStatus::unsupported, MovementRefusal::capability);
        auto a = request.initial.position - translation,
             b = request.terminal.position - translation;
        if (!inSection(a) || !inSection(b))
            return wholeMovement(MovementStatus::refused, MovementRefusal::collision);
        if (b.x < a.x)
            std::swap(a, b);
        if (blockedPort && a.x < tileSize && b.x >= tileSize)
            return wholeMovement(MovementStatus::refused, MovementRefusal::collision);
        if (request.initial.velocity != Vec3{} || request.terminal.velocity != Vec3{}) {
            const auto status = sweep(trajectory, 0, request.duration, sweepDepth, context);
            return wholeMovement(status,
                                 status == MovementStatus::refused ? MovementRefusal::collision
                                                                   : MovementRefusal::none);
        }
        // Rest-to-rest cubic follows the segment monotonically. Intersect its
        // X interval with each touched expanded wall, then bound Z on that
        // interval. Full-height walls and a convex cross-section remove any
        // other escape direction. O(K) work/O(1) scratch for K touched strips.
        const auto first = std::floor((a.x - radius) / tileSize);
        const auto last = std::floor((b.x + radius) / tileSize);
        for (auto tile = first; tile <= last; ++tile) {
            if (!context.work.consume(1))
                return wholeMovement(MovementStatus::workLimit);
            const auto lo = std::max(a.x, tile * tileSize + wallBegin - radius);
            const auto hi = std::min(b.x, tile * tileSize + wallEnd + radius);
            if (lo > hi)
                continue;
            const auto z = [&](double x) { return a.z + (b.z - a.z) * ((x - a.x) / (b.x - a.x)); };
            const auto clearance = a.x == b.x ? std::min(a.z, b.z) : std::min(z(lo), z(hi));
            if (clearance <= wallTop + radius)
                return wholeMovement(MovementStatus::refused, MovementRefusal::collision);
        }
        return wholeMovement(MovementStatus::ready);
    }
};

NavigationConfiguration
fixtureConfiguration(NavigationRoutingDomains domains = NavigationRoutingDomains::groundAndVolume,
                     std::string_view strategy = searchAlgorithms::aStar,
                     std::optional<NavigationRecoverySettings> recovery = {}) {
    NavigationSettings settings{std::string(strategy),
                                {2048, 8192, windowBytes},
                                {4096, 1e-7, 1e-7},
                                {64, windowBytes, windowBytes},
                                {1e-7, 1e-7, 0, step, 4096},
                                windowBytes};
    settings.routingDomains = domains;
    settings.execution.recovery = recovery;
    auto config = NavigationConfigurationBuilder()
                      .common(settings, {54, 1})
                      .requestPolicy({})
                      .resolve({55, 1}, 256);
    require(bool(config.configuration), "native window planning configuration");
    return std::move(*config.configuration);
}

NavigationBuild plan(RegionalMovementWindow window,
                     PhysicalWorld& world,
                     WorkBudget& work,
                     std::pmr::memory_resource& memory,
                     NavigationRoutingDomains domains = NavigationRoutingDomains::groundAndVolume) {
    const auto config = fixtureConfiguration(domains);
    SearchRegistry registry;
    return NavigationBuilder()
        .body(world.actor, world)
        .configuration(config)
        .search(registry)
        .buildRegional(std::move(window), work, memory);
}

void regionalDomainPolicies() {
    using enum NavigationRoutingDomains;
    Atlas atlas(Domain::ground);
    PhysicalWorld world(Domain::ground);
    TrackingResource memory;
    WorkBudget work(credits);
    const auto load = [&](std::uint64_t index, NavigationRoutingDomains policy) {
        return RegionalMovementWindow::build(
            atlas, atlas.request(index), windowBytes, work, memory, policy);
    };
    auto rejected = load(0, volume);
    require(rejected.status == Status::unsupported && !rejected.window && atlas.loads == 1
                && memory.live == 0,
            "the first excluded region stops window acquisition and releases its payload");
    auto preloaded = load(0, groundAndVolume);
    require(bool(preloaded.window), "load a typed window before selecting a profile");
    auto first = plan(std::move(*preloaded.window), world, work, memory, ground);
    require(first.plan && first.plan->advance(4096).phase == NavigationPhase::ready,
            "a preloaded Ground window accepts the Ground-only profile");
    auto execution = first.plan->execution({56, 1});
    require(bool(execution), "admit the restricted regional authority");
    auto broad = load(1, groundAndVolume);
    require(bool(broad.window), "load an unrestricted successor");
    auto wrong = plan(std::move(*broad.window), world, work, memory);
    require(wrong.plan && wrong.plan->advance(4096).phase == NavigationPhase::ready,
            "the mismatched successor is independently valid");
    const auto before = work.used();
    require(wrong.plan->stageRegional(*execution, {60, 1}, 2 * windowBytes)
                    == MovementStatus::unsupported
                && work.used() == before && wrong.plan->report().phase == NavigationPhase::ready,
            "a staged window cannot change the authority's routing domains");
    auto next = load(1, ground);
    require(bool(next.window), "load a matching successor");
    auto matching = plan(std::move(*next.window), world, work, memory, ground);
    require(matching.plan && matching.plan->advance(4096).phase == NavigationPhase::ready
                && matching.plan->stageRegional(*execution, {60, 1}, 2 * windowBytes)
                       == MovementStatus::ready,
            "the same authority accepts the next window with the same policy");
}

void regionalCataloguePolicies() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        Atlas atlas(domain);
        PhysicalWorld world(domain);
        TrackingResource memory;
        WorkBudget work(credits);
        const std::array times{duration};
        const std::array aliasTimes{duration + step};
        const std::array<MovementCatalogueInput, 2> entries{{
            {"regional", atlas.movement->revision(), atlas.movement, {reach, times}},
            {"alias", atlas.movement->revision(), atlas.movement, {reach, aliasTimes}},
        }};
        constexpr MovementCatalogueLimits catalogueLimits{2, 32, 4, windowBytes};
        const auto catalogue = MovementCatalogueBuilder().entries(entries).build(
            {70, 1}, catalogueLimits, work, memory);
        require(bool(catalogue.catalogue), "native regional movement catalogue");
        const auto named = catalogue.catalogue->find("regional");
        const auto alias = catalogue.catalogue->find("alias");
        WorkBudget durationWork(2);
        require(named && alias && named->choice().model == alias->choice().model
                    && checkRegionalMovementDuration(*named, aliasTimes.front(), durationWork)
                           == Status::unsupported
                    && checkRegionalMovementDuration(*alias, aliasTimes.front(), durationWork)
                           == Status::ready
                    && durationWork.used() == 2,
                "one model may have different duration permissions under different keys");
        constexpr std::array<std::string_view, 1> selected{"regional"};
        const auto settings = fixtureConfiguration();
        const auto resolve = [&](SourceRevision revision) {
            auto result = NavigationConfigurationBuilder()
                              .common(settings.values(), {54, 1})
                              .movements(*catalogue.catalogue, selected, {71, revision.revision})
                              .requestPolicy({})
                              .movementRequestPolicy({})
                              .resolve(revision, {256, catalogueLimits}, work, memory);
            require(bool(result.configuration), "resolved regional model selection");
            return std::move(*result.configuration);
        };
        const auto config = resolve({55, 1});
        const SearchRegistry registry;
        const auto builder =
            NavigationBuilder().body(body, world).configuration(config).search(registry);
        RegionalMovementStatistics statistics;
        const auto build = [&](const RegionalMovementRequest& request) {
            return builder.buildRegional(atlas, request, windowBytes, work, memory, statistics);
        };
        auto legacy = build(atlas.localRequest(0));
        require(!legacy.plan && legacy.problem.source == Status::unsupported && atlas.loads == 0,
                "legacy providers cannot supply selected movements");
        atlas.catalogued = true;
        auto wrongPort = atlas.request(0);
        wrongPort.port->model = model(domain);
        auto rejected = build(wrongPort);
        require(!rejected.plan && rejected.problem.source == Status::unsupported
                    && atlas.loads == 0,
                "a second model with the same revision is not authorized");
        wrongPort.port->model = atlas.movement;
        wrongPort.port->duration = duration + step;
        rejected = build(wrongPort);
        require(!rejected.plan && rejected.problem.source == Status::unsupported
                    && atlas.loads == 0,
                "an unauthorized duration refuses before acquiring regions");

        auto initial = build(atlas.request(0));
        require(initial.plan && initial.plan->advance(4096).phase == NavigationPhase::ready,
                "the catalogue drives local proposals and the explicit port in both domains");
        auto execution = initial.plan->execution({56, 1});
        require(bool(execution), "admit the selected regional plan");
        const auto other = resolve({55, 2});
        auto changed =
            NavigationBuilder()
                .body(body, world)
                .configuration(other)
                .search(registry)
                .buildRegional(atlas, atlas.request(1), windowBytes, work, memory, statistics);
        require(changed.plan && changed.plan->advance(4096).phase == NavigationPhase::ready,
                "a new selected profile can form an independent plan");
        const auto before = work.used();
        require(changed.plan->stageRegional(*execution, {60, 1}, 2 * windowBytes)
                        == MovementStatus::unsupported
                    && work.used() == before,
                "an existing authority refuses a different movement selection");
        auto next = build(atlas.request(1));
        require(next.plan && next.plan->advance(4096).phase == NavigationPhase::ready
                    && next.plan->stageRegional(*execution, {60, 1}, 2 * windowBytes)
                           == MovementStatus::ready,
                "an existing authority accepts another window of the same selection");

        AtlasTopology topology(atlas, 2);
        RegionalRouteRepair repair(topology, world, body, config, {69, 1}, {}, work);
        std::pmr::vector<SearchPathStep> path(&memory);
        const auto guide = selectRoute(
            repair, {0}, searchAlgorithms::aStar, {64, 128, windowBytes}, work, memory, path);
        auto refined = builder.refineRegional(
            repair, guide, path, 0, atlas, {53, 3}, {windowBytes, windowBytes}, memory);
        require(guide.status == SearchStatus::found
                    && refined.advance(4096).phase == NavigationPhase::ready,
                "repair refines with the original catalogue selection");

        atlas.substituteSelection = true;
        atlas.movement = model(domain);
        auto substituted = build(atlas.localRequest(2));
        require(substituted.plan
                    && substituted.plan->advance(4096).problem.source == Status::unsupported,
                "a provider cannot publish a selected path using a different local model");
    }
}

void hold(MovementObservation& observation, const PhysicalWorld& world) {
    require(!observation.owner && observation.state.velocity == Vec3{}
                && observation.state.support == support(world.domain)
                && world.inSection(observation.state.position - world.translation),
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

MovementState integrate(const MovementRequest& movement, double time) {
    const auto u = time / movement.duration;
    const auto u2 = u * u, u3 = u2 * u;
    const auto delta = movement.terminal.position - movement.initial.position;
    const auto v0 = movement.initial.velocity, v1 = movement.terminal.velocity;
    // Evaluate in Hermite form independently of the model's Bernstein form.
    return {movement.initial.position + delta * (3 * u2 - 2 * u3)
                + v0 * (movement.duration * (u3 - 2 * u2 + u))
                + v1 * (movement.duration * (u3 - u2)),
            delta * ((6 * u - 6 * u2) / movement.duration) + v0 * (3 * u2 - 4 * u + 1)
                + v1 * (3 * u2 - 2 * u),
            movement.initial.support,
            movement.initial.hostState};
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
                    observed.state = integrate(movement, command.end());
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
                const auto update = execution->acknowledge({command.execution(),
                                                            command.sequence(),
                                                            ExecutionReceiptStatus::applied,
                                                            {},
                                                            observed,
                                                            {},
                                                            request.revision});
                if (command.final())
                    require(
                        update.event == ExecutionEvent::completed && memory.live == 0
                            && execution->regionalResidentBytes() == 0,
                        "final receipt returns the guide and both native leases before teardown");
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

struct PortPermit {
    SourceRevision id, from, to;
    MovementState frontier;
    bool available = true;
};

struct MovingHost {
    const PhysicalWorld& world;
    MovementObservation observed;
    SourceRevision region;
    std::optional<PortPermit> permit;
    std::optional<MovementState> brakingReserved{};
    RegionalProbe* probe{};

    MovementState brake(const MovementState& state, double time) const {
        require(state.velocity == portVelocity && state.support == support(world.domain),
                "supported or hovering frontier with declared velocity");
        // Unit-mass host applies horizontal deceleration and cancels gravity
        // with floor reaction or thrust. The reserved branch is monotone in X.
        const auto acceleration = world.gravity() + Vec3{-1, 8, 0};
        auto result = state;
        result.position =
            state.position + state.velocity * time + acceleration * (.5 * time * time);
        result.velocity = state.velocity + acceleration * time;
        return result;
    }

    void reserveBrake(const MovementState& frontier) {
        const auto start = frontier.position - world.translation;
        const auto stop = brake(frontier, step).position - world.translation;
        const auto tile = std::floor(start.x / tileSize);
        require(world.inSection(start) && world.inSection(stop)
                    && start.x >= tile * tileSize + radius
                    && stop.x < tile * tileSize + wallBegin - radius,
                "the entire monotone brake fits before the first wall of the shared tile");
        brakingReserved = frontier;
    }

    ExecutionReceipt apply(const MovementCommand& command) {
        if (probe)
            probe->submit(command);
        const auto token = command.regionalContinuation();
        const auto kind = command.kind();
        const auto& movement = command.candidate().request();
        require(movement.body.value == observed.body.value
                    && (kind == MovementCommandKind::interrupt
                        || (command.before().version == observed.version
                            && command.before().state == observed.state
                            && command.before().owner == observed.owner
                            && command.before().source == observed.source
                            && command.before().time == observed.time)),
                "the host receives its current observation and body");
        if (token) {
            require(permit && token == permit->id && region == permit->from,
                    "host verifies permit and outgoing revision");
            if (!permit->available)
                return {command.execution(),
                        command.sequence(),
                        ExecutionReceiptStatus::declined,
                        {ExecutionIssue::movementFailure, MovementStatus::stale},
                        observed};
        }
        const bool transfer = token && kind == MovementCommandKind::transition;
        if (kind != MovementCommandKind::interrupt)
            require(command.regionalRevision() == (transfer ? permit->to : region),
                    "host verifies incoming or active revision");
        if (kind == MovementCommandKind::begin || kind == MovementCommandKind::transition) {
            require(observed.state == movement.initial
                        && (kind == MovementCommandKind::begin
                                ? !observed.owner
                                : observed.owner == command.execution()),
                    "new phase starts from the actual state, preserving the current grant");
            observed.owner = command.execution();
            if (transfer) {
                require(brakingReserved == observed.state && observed.state == permit->frontier,
                        "regional transfer starts at the permitted moving frontier");
                if (probe)
                    ++probe->transfers;
                region = permit->to;
                brakingReserved.reset();
                permit.reset();
            }
        } else if (kind == MovementCommandKind::advance) {
            require(observed.owner == command.execution(), "advance uses the same physical grant");
            if (token) {
                const auto& frontier = permit->frontier;
                require(command.phaseFinal() && !command.final() && frontier == movement.terminal,
                        "the permit applies at the canonical endpoint of the outgoing phase");
                reserveBrake(frontier);
            }
            observed.state = integrate(movement, command.end());
            observed.time += command.end() - command.begin();
            if (probe)
                probe->moved(command.before().state.position, observed.state.position);
            if (command.final())
                observed.owner.reset();
        } else {
            require(kind == MovementCommandKind::interrupt && !command.regionalRevision() && !token
                        && brakingReserved == observed.state
                        && observed.owner == command.execution(),
                    "interruption uses the prechecked brake under the original grant");
            observed.state = brake(observed.state, step);
            observed.time += step;
            observed.owner.reset();
            brakingReserved.reset();
        }
        ++observed.version;
        return {command.execution(),
                command.sequence(),
                ExecutionReceiptStatus::applied,
                {},
                observed,
                {},
                command.regionalRevision(),
                token};
    }
};

struct MovingMetrics {
    std::uint64_t work{};
    std::uint64_t selection{}, load{}, preparation{}, execution{}, replan{};
    std::uint64_t renewal{};
    std::size_t peak{}, jointResidence{}, phases{}, summaryPeak{}, pathBytes{};
};

struct InterleavedRoute {
    Atlas atlas;
    AtlasTopology topology;
    PhysicalWorld world;
    QuotaResource memory;
    TrackingResource summaryMemory;
    std::pmr::vector<SearchPathStep> path{&summaryMemory};
    WorkBudget work{credits};
    SearchReport route;
    std::optional<MovingHost> host;
    std::optional<MovementExecution> execution;
    SourceRevision owner;
    std::uint64_t sequence{};
    std::size_t phaseCount{}, nextPhaseCount{};

    InterleavedRoute(Domain domain,
                     std::uint64_t start,
                     std::uint64_t length,
                     MovementBody actor,
                     SharedDetails* details,
                     std::pmr::memory_resource& upstream)
        : atlas(domain, true), topology(atlas, start + length), world(domain),
          memory(windowBytes, upstream), owner{70 + actor.value, 1} {
        atlas.actor = actor;
        atlas.shared = details;
        world.actor = actor;
        route = selectRoute(topology,
                            {start},
                            domain == Domain::ground ? searchAlgorithms::aStar
                                                     : searchAlgorithms::dijkstra,
                            {64, 128, windowBytes},
                            work,
                            summaryMemory,
                            path);
        require(route.status == SearchStatus::found && route.pathSize == length + 1,
                "each body selects its own complete itinerary");
    }

    SourceRevision revision(std::size_t index) const noexcept {
        return {owner.identity, index + 1};
    }

    std::unique_ptr<NavigationPlan> prepare(std::size_t index) {
        auto resolved = resolveRegionalStep(
            topology, route, path, index, atlas.actor, revision(index), windowBytes, work, memory);
        require(resolved.status == Status::ready && resolved.request,
                "resolve the body's current route step");
        auto loaded =
            RegionalMovementWindow::build(atlas, *resolved.request, windowBytes, work, memory);
        require(loaded.status == Status::ready && loaded.window, "acquire native window leases");
        auto built = plan(std::move(*loaded.window), world, work, memory);
        require(built.plan && built.plan->advance(4096).phase == NavigationPhase::ready,
                "prepare and validate each body's native movement independently");
        return std::move(built.plan);
    }

    void start() {
        auto first = prepare(0);
        phaseCount = first->prepared()->phases().size();
        host.emplace(MovingHost{
            world,
            {atlas.actor, world.revision(), 1, 0, first->prepared()->request().initial, {}},
            revision(0),
            {}});
        require(first->execution(execution, owner), "one execution authority per body");
    }

    void stage(std::size_t index) {
        auto next = prepare(index);
        nextPhaseCount = next->prepared()->phases().size();
        host->permit = PortPermit{{owner.identity + 2, index},
                                  revision(index - 1),
                                  revision(index),
                                  next->prepared()->request().initial};
        require(next->stageRegional(*execution, host->permit->id, windowBytes)
                    == MovementStatus::ready,
                "stage the next native window while other bodies retain their leases");
    }

    MovementCommand propose() {
        auto result = execution->propose(host->observed, step);
        require(result.command && result.command->execution() == owner
                    && result.command->sequence() == ++sequence,
                "ordered commands remain under the body's own authority");
        return *result.command;
    }

    void traverse(bool revoke) {
        for (std::size_t tick = 0; tick < 3 * phaseCount; ++tick) {
            const auto command = propose();
            auto receipt = host->apply(command);
            require(receipt.status == ExecutionReceiptStatus::applied,
                    "analytic host applies movement for the correct body");
            execution->acknowledge(receipt);
            if (command.final()) {
                const auto arrival = execution->arrival();
                auto expected = anchor(atlas.domain, true, true);
                expected.position = expected.position + origin(topology.destination - 1);
                require(arrival && arrival->state == expected && host->observed.state == expected
                            && !host->observed.owner && execution->regionalResidentBytes() == 0,
                        "arrival at this body's actual destination releases its leases");
                return;
            }
            if (!command.regionalContinuation())
                continue;
            host->permit->available = !revoke;
            const auto transition = propose();
            const auto transferred = execution->acknowledge(host->apply(transition));
            if (revoke) {
                require(transferred.event == ExecutionEvent::declined && host->observed.owner
                            && execution->regionalResidentBytes() > 0,
                        "revocation retains the original authority until the stop receipt");
                const auto stop = propose();
                const auto stopped = execution->acknowledge(host->apply(stop));
                require(stopped.event == ExecutionEvent::interrupted && execution->stopped()
                            && !execution->arrival() && !host->observed.owner
                            && host->observed.state.velocity == Vec3{}
                            && execution->regionalResidentBytes() == 0,
                        "only the affected body stops and releases its windows");
            } else {
                require(transferred.event == ExecutionEvent::began && host->observed.owner == owner,
                        "valid transfer retains the body's authority");
                phaseCount = nextPhaseCount;
            }
            return;
        }
        throw std::runtime_error("regional traversal did not reach a frontier");
    }
};

struct SharedMetrics {
    std::uint64_t work{}, load{};
    std::size_t jointPeak{}, detailPeak{}, leaderPeak{}, followerPeak{}, builds{}, hits{};
    std::size_t summaryPeak{};
};

SharedMetrics sharedRoutes(Domain domain,
                           bool share,
                           bool revoke = false,
                           RegionalGeometryCache* cache = nullptr) {
    constexpr std::size_t length = 12;
    TrackingResource joint;
    std::array<std::weak_ptr<TileDetail>, length + 1> slots;
    SharedDetails shared(windowBytes, joint, slots);
    InterleavedRoute leader(domain, 1, length, {2}, share ? &shared : nullptr, joint);
    InterleavedRoute follower(domain, 0, length, body, share ? &shared : nullptr, joint);
    leader.atlas.cache = follower.atlas.cache = cache;
    leader.start();
    follower.start();
    for (std::size_t index = 0; index < length; ++index) {
        const bool followerActive = !revoke || index == 0;
        if (index + 1 < length) {
            leader.stage(index + 1);
            if (followerActive)
                follower.stage(index + 1);
        }
        // The lead body is one region ahead. Both have resident leases
        // before either advances. Advancing the leader first keeps the
        // two fixture paths separated; this is not joint admission.
        leader.traverse(false);
        if (followerActive)
            follower.traverse(revoke);
        require(leader.host->observed.state.position.x - follower.host->observed.state.position.x
                    >= (revoke ? 2 * radius : tileSize),
                "the lead body retains spatial separation through every fixture leg");
    }
    require(
        leader.execution->arrival()
            && (revoke ? bool(follower.execution->stopped()) : bool(follower.execution->arrival())),
        "the unaffected route arrives even if the other route loses its permit");
    leader.execution.reset();
    follower.execution.reset();
    require(leader.memory.resident() == 0 && follower.memory.resident() == 0
                && std::ranges::all_of(slots, [](const auto& slot) { return slot.expired(); }),
            "both private guides and all shared geometry payload have been released");
    for (auto& slot : slots)
        slot.reset();
    require(joint.live == 0 && shared.memory.resident() == 0,
            "the shared slot controls also return their allocations");
    return {leader.work.used() + follower.work.used(),
            leader.atlas.loadWork + follower.atlas.loadWork,
            joint.peak,
            shared.memory.peak(),
            leader.memory.peak(),
            follower.memory.peak(),
            share || cache
                ? shared.builds + leader.atlas.retainedBuilds + follower.atlas.retainedBuilds
                : leader.atlas.loads + follower.atlas.loads,
            shared.hits + leader.atlas.retainedHits + follower.atlas.retainedHits,
            leader.summaryMemory.peak + follower.summaryMemory.peak};
}

void sharedComparison(Domain domain) {
    const auto isolated = sharedRoutes(domain, false);
    const auto shared = sharedRoutes(domain, true);
    require(shared.builds == 13 && shared.hits == 33 && shared.jointPeak < isolated.jointPeak
                && shared.leaderPeak < isolated.leaderPeak
                && shared.followerPeak < isolated.followerPeak && shared.load < isolated.load
                && shared.work - shared.load == isolated.work - isolated.load
                && shared.summaryPeak == isolated.summaryPeak,
            "sharing only reduces native detail allocation and construction work");
    std::printf("shared-regional domain=%s private-mode peak=%zu work=%llu load=%llu "
                "shared-mode peak=%zu detail=%zu leader=%zu follower=%zu work=%llu load=%llu "
                "builds=%zu hits=%zu summary-peaks=%zu\n",
                domain == Domain::ground ? "ground" : "volume",
                isolated.jointPeak,
                static_cast<unsigned long long>(isolated.work),
                static_cast<unsigned long long>(isolated.load),
                shared.jointPeak,
                shared.detailPeak,
                shared.leaderPeak,
                shared.followerPeak,
                static_cast<unsigned long long>(shared.work),
                static_cast<unsigned long long>(shared.load),
                shared.builds,
                shared.hits,
                shared.summaryPeak);
}

void sharedRefusals(Domain domain) {
    sharedRoutes(domain, true, true);
    TrackingResource privateMemory, upstream;
    std::array<std::weak_ptr<TileDetail>, 2> slots;
    Atlas atlas(domain, true);
    WorkBudget work(credits);
    const auto load = [&](SharedDetails& shared, SourceRevision revision) {
        atlas.shared = &shared;
        return atlas.load(revision, work, privateMemory);
    };
    const SourceRevision initial{firstRegion, 1}, next{firstRegion + 1, 1};
    std::size_t oneBuildPeak{};
    {
        SharedDetails calibration(windowBytes, upstream, slots);
        require(load(calibration, initial).region.has_value(), "calibrate one native detail");
        oneBuildPeak = calibration.memory.peak();
        slots.front().reset();
    }
    SharedDetails capped(oneBuildPeak, upstream, slots);
    auto active = load(capped, initial);
    require(active.status == Status::ready && active.region, "first detail fits the shared cap");
    const auto resident = capped.memory.resident();
    const auto rejected = RegionalMovementWindow::build(
        atlas, atlas.localRequest(1), windowBytes, work, privateMemory);
    require(rejected.status == Status::memoryLimit && !rejected.window
                && capped.memory.resident() == resident && capped.builds == 1
                && !slots.front().expired() && slots.back().expired(),
            "second detail exceeds the shared cap without evicting an active lease");
    require(load(capped, {initial.identity, 2}).status == Status::stale
                && capped.memory.resident() == resident,
            "a different revision cannot borrow active detail");
    auto stillActive = load(capped, initial);
    require(stillActive.region && capped.hits == 1, "an active detail remains usable at the cap");
    stillActive.region.reset();
    active.region.reset();
    slots.front().reset();
    require(load(capped, next).region.has_value() && capped.builds == 2,
            "the next detail fits after the old lease has been released");
    slots.back().reset();
    require(upstream.live == 0 && privateMemory.live == 0, "quota refusal leaves no live data");
}

void residentIdentity() {
    TrackingResource upstream;
    auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 8);
    Atlas ground(Domain::ground), volume(Domain::volume);
    WorkBudget work(credits);
    const auto key = ground.detailKey({firstRegion, 1});
    const auto first = cache.acquire(key, fixtureDetailReservation, ground, work);
    const auto repeated = cache.acquire(key, fixtureDetailReservation, ground, work);
    require(first.status == Status::ready && repeated.reused && ground.retainedBuilds == 1
                && first.geometry.ground() == repeated.geometry.ground(),
            "compatible requests acquire the same geometry without another construction");
    for (const auto& changed :
         {RegionalGeometryKey{{52, 1}, key.region, key.construction, key.domain},
          RegionalGeometryKey{key.world, {firstRegion, 2}, key.construction, key.domain},
          RegionalGeometryKey{key.world, key.region, {93, 2}, key.domain}}) {
        const auto rebuilt = cache.acquire(changed, fixtureDetailReservation, ground, work);
        require(rebuilt.status == Status::ready && !rebuilt.reused && rebuilt.geometry.ground()
                    && rebuilt.geometry.ground() != first.geometry.ground()
                    && rebuilt.geometry.ground()->revision() == changed.region,
                "world, region revision and construction each separate cached geometry");
    }
    const auto otherDomain =
        cache.acquire(volume.detailKey(key.region), fixtureDetailReservation, volume, work);
    require(otherDomain.status == Status::ready && !otherDomain.reused
                && otherDomain.geometry.volume(),
            "a Volume key never borrows the matching Ground region");
}

void residentPressure() {
    TrackingResource upstream;
    auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    Atlas atlas(Domain::volume);
    const auto firstKey = atlas.detailKey({firstRegion, 1});
    const auto secondKey = atlas.detailKey({firstRegion + 1, 1});
    WorkBudget work(credits);
    RegionalGeometryLease survivor;
    {
        RegionalGeometryCache cache(quota, 1);
        auto first = cache.acquire(firstKey, fixtureDetailReservation, atlas, work);
        require(first.status == Status::ready && first.geometry.volume(),
                "one resident slot is available");
        const auto resident = cache.residence().residentBytes;
        require(cache.acquire(secondKey, fixtureDetailReservation, atlas, work).status
                        == Status::memoryLimit
                    && atlas.retainedBuilds == 1 && cache.residence().residentBytes == resident,
                "a pinned slot cannot be evicted and the producer is never called");
        first.geometry = {};
        WorkBudget insufficient(3);
        require(cache.acquire(secondKey, fixtureDetailReservation, atlas, insufficient).status
                        == Status::workLimit
                    && cache.acquire(firstKey, fixtureDetailReservation, atlas, work).reused,
                "pressure preflight preserves the incumbent when the grant is exhausted");
        auto next = cache.acquire(secondKey, fixtureDetailReservation, atlas, work);
        require(next.status == Status::ready && !next.reused && atlas.retainedBuilds == 2
                    && cache.residence().peakBytes <= quota->limit(),
                "releasing the last borrow permits deterministic replacement within the cap");
        survivor = std::move(next.geometry);
    }
    quota.reset();
    require(survivor.volume()->revision() == secondKey.region && upstream.live > 0,
            "an outstanding lease owns the resource and geometry after cache destruction");
    survivor = {};
    require(upstream.live == 0, "the last lease releases payload and allocator controls");

    auto bytes = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    RegionalGeometryCache byteCapped(bytes, 2);
    const auto control = byteCapped.residence().residentBytes;
    auto original = byteCapped.acquire(firstKey, fixtureDetailReservation, atlas, work);
    const auto external = fixtureDetailReservation.maximumExternalBytes;
    const RegionalGeometryReservation allAvailable{bytes->limit() - control - external, external};
    const auto pinned = byteCapped.residence().residentBytes;
    const auto builds = atlas.retainedBuilds;
    require(original.status == Status::ready
                && byteCapped.acquire(secondKey, allAvailable, atlas, work).status
                       == Status::memoryLimit
                && atlas.retainedBuilds == builds && byteCapped.residence().residentBytes == pinned,
            "a vacant slot does not bypass the cap while the existing payload is borrowed");
    original.geometry = {};
    require(byteCapped.acquire(secondKey, allAvailable, atlas, work).status == Status::ready
                && byteCapped.residence().peakBytes <= bytes->limit(),
            "byte pressure evicts a free detail before handing the reservation to the producer");
}

void residentRefusals() {
    TrackingResource upstream;
    auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 2);
    Atlas atlas(Domain::ground);
    WorkBudget work(credits);
    const auto key = atlas.detailKey({firstRegion, 1});
    const auto controls = cache.residence().residentBytes;
    require(cache.acquire(key, {quota->limit(), 1}, atlas, work).status == Status::memoryLimit
                && atlas.retainedBuilds == 0 && cache.residence().residentBytes == controls,
            "an impossible external and resource reservation is refused before construction");
    require(
        cache.acquire(key, {0, fixtureDetailReservation.maximumExternalBytes}, atlas, work).status
                == Status::memoryLimit
            && cache.residence().residentBytes == controls,
        "producer scratch exhaustion rolls back the slot and external reservation");
    upstream.refuse = true;
    require(cache.acquire(key, fixtureDetailReservation, atlas, work).status
                    == Status::allocationFailure
                && cache.residence().residentBytes == controls,
            "upstream failure remains distinct from quota exhaustion");
    upstream.refuse = false;
    require(cache.acquire(key, fixtureDetailReservation, atlas, work).status == Status::ready,
            "a released failed acquisition leaves the owner's slot reusable");
}

void residentComparison(Domain domain) {
    TrackingResource upstream;
    auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 16);
    const auto run = [&](std::string_view mode, RegionalGeometryCache* residency) {
        const auto start = std::chrono::steady_clock::now();
        const auto result = sharedRoutes(domain, false, false, residency);
        const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now() - start);
        const auto cached = residency ? residency->residence() : RegionalGeometryResidence{};
        std::printf(
            "resident-comparison domain=%s mode=%.*s time_ns=%lld private_peak=%zu detail_peak=%zu detail_resident=%zu work=%llu load=%llu builds=%zu hits=%zu\n",
            domain == Domain::ground ? "ground" : "volume",
            static_cast<int>(mode.size()),
            mode.data(),
            static_cast<long long>(elapsed.count()),
            result.jointPeak,
            cached.peakBytes,
            cached.residentBytes,
            static_cast<unsigned long long>(result.work),
            static_cast<unsigned long long>(result.load),
            result.builds,
            result.hits);
        return result;
    };
    const auto isolated = run("private", nullptr);
    const auto cold = run("cold", &cache);
    const auto warm = run("warm", &cache);
    require(
        isolated.builds == 46 && cold.builds == 13 && cold.hits == 33 && warm.builds == 0
            && warm.hits == 46 && warm.load < cold.load && cold.load < isolated.load
            && isolated.work - isolated.load == cold.work - cold.load
            && cold.work - cold.load == warm.work - warm.load
            && isolated.summaryPeak == cold.summaryPeak && cold.summaryPeak == warm.summaryPeak
            && cache.residence().peakBytes <= quota->limit(),
        "each body keeps the same physical route, with one construction per compatible geometry");
}

struct FixtureRegionRevision {
    RegionalGeometryKey key;
    std::optional<std::uint64_t> changedFrame{};
};

struct FixtureRevisionView final : RegionalGeometryRevisionView {
    explicit FixtureRevisionView(std::span<const FixtureRegionRevision> revisions)
        : revisions(revisions) {}

    RegionalGeometryFreshness inspect(const RegionalGeometryKey& key,
                                      WorkBudget& work) noexcept override {
        for (const auto& revision : revisions) {
            if (!work.consume(1))
                return {Status::workLimit};
            if (revision.key.world.identity == key.world.identity
                && revision.key.region.identity == key.region.identity
                && revision.key.domain == key.domain)
                return revision.key == key
                           ? RegionalGeometryFreshness{Status::ready, revision.changedFrame}
                           : RegionalGeometryFreshness{Status::stale};
        }
        return {Status::missingData};
    }

    std::span<const FixtureRegionRevision> revisions;
};

void streamingEdits() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        const auto run = [&](std::uint64_t stableFrames) {
            TrackingResource controls, upstream;
            auto atlas = std::make_shared<Atlas>(domain);
            const auto baseline = atlas->detailKey({firstRegion, 1});
            std::array revisions{FixtureRegionRevision{baseline}};
            FixtureRevisionView revisionView(revisions);
            const auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
            RegionalGeometryCache cache(quota, 1, revisionView);
            FixtureGeometryExecutor executor(1);
            RegionalGeometryStreaming stream(
                cache,
                executor,
                atlas,
                {1, 1, 0, fixtureDetailReservation, credits, stableFrames},
                controls);
            std::size_t published{}, discarded{}, delayed{};
            std::uint64_t readyFrame{};
            WorkBudget work(credits);
            for (std::uint64_t frameNumber = 10; frameNumber <= 16; ++frameNumber) {
                if (frameNumber <= 13)
                    revisions.front() = {atlas->detailKey({firstRegion, frameNumber}), frameNumber};
                const auto key = revisions.front().key;
                const std::array observations{RegionalStreamingObservation{key, {}}};
                const auto frame = stream.advance(observations, {1, 1, frameNumber}, work);
                require(frame.status == Status::ready
                            && cache.residence().peakBytes <= quota->limit(),
                        "edits keep exact revisions and bounded reservations");
                published += frame.published;
                discarded += frame.discarded;
                delayed += frame.stabilizing;
                if (frame.published)
                    readyFrame = frameNumber;
                if (frame.submitted)
                    executor.finish(0);
            }
            require(cache.lookup(revisions.front().key, work).status == Status::ready
                        && published == 1 && cache.residence().reservedBytes == 0,
                    "both policies publish the same last version under the same cap");
            std::printf("regional-edits domain=%s stable_frames=%llu builds=%zu discarded=%zu "
                        "delayed=%zu ready_frame=%llu owner_work=%llu build_work=%llu peak=%zu\n",
                        domain == Domain::ground ? "ground" : "volume",
                        static_cast<unsigned long long>(stableFrames),
                        atlas->retainedBuilds,
                        discarded,
                        delayed,
                        static_cast<unsigned long long>(readyFrame),
                        static_cast<unsigned long long>(work.used()),
                        static_cast<unsigned long long>(atlas->retainedBuildWork),
                        cache.residence().peakBytes);
            return std::array<std::uint64_t, 4>{
                atlas->retainedBuilds, discarded, delayed, readyFrame};
        };
        require(run(0) == std::array<std::uint64_t, 4>{4, 3, 0, 14}
                    && run(2) == std::array<std::uint64_t, 4>{1, 0, 5, 16},
                "coalescing replaces all unstable candidates and exposes readiness delay");
    }
}

void streamingRevisionBarrier() {
    TrackingResource controls, upstream;
    auto atlas = std::make_shared<Atlas>(Domain::volume);
    const auto oldKey = atlas->detailKey({firstRegion, 1});
    auto newKey = oldKey;
    ++newKey.world.revision;
    ++newKey.region.revision;
    std::array revisions{FixtureRegionRevision{oldKey}};
    FixtureRevisionView revisionView(revisions);
    const auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 1, revisionView);
    FixtureGeometryExecutor executor(1);
    RegionalGeometryStreaming stream(
        cache, executor, atlas, {2, 1, 1, fixtureDetailReservation, credits}, controls);
    const std::array oldObservations{RegionalStreamingObservation{oldKey, {}},
                                     RegionalStreamingObservation{oldKey, {}}};
    WorkBudget work(credits);
    require(stream.advance(oldObservations, {1, 1, 8}, work).submitted == 1,
            "two callers initially share a revision");
    executor.finish(0);
    revisions.front() = {newKey, 9};
    WorkBudget insufficient(5);
    const auto halted = stream.advance(oldObservations, {1, 1, 9}, insufficient);
    require(halted.status == Status::workLimit && executor.completed.size() == 1
                && cache.residence().reservedBytes > 0
                && cache.lookup(oldKey, work).status == Status::stale,
            "no publication on an incomplete frame and the retired key is already hidden");
    const std::array corridor{newKey};
    const std::array outdated{oldObservations.front(),
                              RegionalStreamingObservation{oldKey, corridor}};
    const auto latest = stream.advance(outdated, {1, 1, 9}, work);
    require(latest.status == Status::ready && latest.stale == 2 && latest.discarded == 1
                && latest.published == 0 && latest.submitted == 1
                && executor.queued.front()->key() == newKey,
            "repeated stale requests cannot republish old detail or prevent the current prefetch");
    executor.finish(0);
    require(stream.advance(outdated, {1, 1, 8}, work).status == Status::invalid
                && executor.completed.size() == 1,
            "a regressive clock cannot collect results");
    require(stream.advance(outdated, {1, 1, 10}, work).published == 1
                && cache.lookup(newKey, work).geometry.volume() != nullptr
                && cache.lookup(oldKey, work).status == Status::stale,
            "only the current snapshot becomes visible");
}

void streamingRevisionLeases() {
    TrackingResource controls, upstream;
    auto atlas = std::make_shared<Atlas>(Domain::ground);
    const auto oldKey = atlas->detailKey({firstRegion, 1});
    auto newKey = oldKey;
    ++newKey.region.revision;
    const auto unknownKey = atlas->detailKey({firstRegion + 1, 1});
    std::array revisions{FixtureRegionRevision{oldKey}};
    FixtureRevisionView revisionView(revisions);
    const auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 1, revisionView);
    FixtureGeometryExecutor executor(1);
    RegionalGeometryStreaming stream(
        cache, executor, atlas, {2, 1, 0, fixtureDetailReservation, credits}, controls);
    WorkBudget work(credits);
    require(cache.acquire(unknownKey, fixtureDetailReservation, *atlas, work).status
                    == Status::missingData
                && atlas->retainedBuilds == 0,
            "unknown coverage never permits a construction, even with a vacant slot");
    auto prior = cache.acquire(oldKey, fixtureDetailReservation, *atlas, work);
    require(prior.status == Status::ready && prior.geometry.ground(),
            "the old geometry is borrowed");
    const auto resident = cache.residence().residentBytes;
    revisions.front() = {newKey, 1};
    const std::array observations{RegionalStreamingObservation{oldKey, {}},
                                  RegionalStreamingObservation{unknownKey, {}},
                                  RegionalStreamingObservation{newKey, {}}};
    const auto blocked = stream.advance(observations, {1, 1, 1}, work);
    require(blocked.status == Status::memoryLimit && blocked.stale == 1 && blocked.unavailable == 1
                && blocked.refusedKey == newKey && executor.queued.empty()
                && cache.lookup(oldKey, work).status == Status::stale
                && cache.residence().residentBytes == resident
                && prior.geometry.ground()->revision() == oldKey.region,
            "retirement closes new access while an existing lease keeps its memory and data");
    prior.geometry = {};
    require(stream.advance(observations, {1, 1, 2}, work).submitted == 1,
            "the released slot admits the new revision");
    executor.finish(0);
    require(stream.advance(observations, {1, 1, 3}, work).published == 1
                && cache.lookup(newKey, work).geometry.ground() != nullptr
                && cache.residence().peakBytes <= quota->limit(),
            "the next revision is acquired when the last old borrow is gone");
}

void streamingHorizon() {
    using Reason = RegionalDemandReason;
    const auto check =
        [](RegionalStreamingHorizon horizon, Reason reason, std::optional<double> useful) {
            const auto demand = horizon.predict();
            require(demand && demand->reason == reason && demand->usefulTime == useful,
                    "regional priority reflects the usable time before braking");
        };
    // At 2 units/s, braking at 2 units/s² needs one unit of path. The
    // reaction costs one more unit. Two units then remain for preparation.
    check({4, 2, 2, .5, .5}, Reason::prefetch, 1.);
    check({4, 2, 2, .5, 1}, Reason::preparationDue, 1.);
    check({4, 2, 1, .5, .5}, Reason::preparationDue, .5);
    check({4, 4, 2, .5, .5}, Reason::brakingReserve, 0.);
    check({2, 2, 2, .5, 0}, Reason::brakingReserve, 0.);
    check({4, 0, 2, .5, 1}, Reason::prefetch, std::nullopt);
    check({0, 0, 2, .5, 1}, Reason::brakingReserve, 0.);
    using Number = std::numeric_limits<double>;
    for (const auto& invalid : std::array{RegionalStreamingHorizon{-1, 1, 1, 0, 0},
                                          RegionalStreamingHorizon{1, Number::quiet_NaN(), 1, 0, 0},
                                          RegionalStreamingHorizon{1, 0, 0, 0, 0},
                                          RegionalStreamingHorizon{1, 1, 1, -1, 0},
                                          RegionalStreamingHorizon{1, 1, 1, 0, Number::infinity()},
                                          RegionalStreamingHorizon{Number::max(), .5, 1, 0, 0}})
        require(!invalid.predict(), "invalid telemetry must not invent a deadline");
}

void streamingPriority() {
    TrackingResource controls, upstream;
    const auto quota = std::make_shared<QuotaResource>(4 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 4);
    auto atlas = std::make_shared<Atlas>(Domain::volume);
    FixtureGeometryExecutor executor(3);
    RegionalGeometryStreaming stream(
        cache, executor, atlas, {3, 3, 1, fixtureDetailReservation, credits}, controls);
    const auto controlBytes = controls.live;
    const auto first = atlas->detailKey({firstRegion, 1});
    const auto second = atlas->detailKey({firstRegion + 1, 1});
    const auto third = atlas->detailKey({firstRegion + 2, 1});
    const auto beyond = atlas->detailKey({firstRegion + 3, 1});
    const std::array corridor{first, third, beyond};
    const auto due = RegionalStreamingHorizon{4, 2, 2, .5, 1}.predict();
    require(due && !due->observe({}).awaited, "empty corridors cannot invent an urgent key");
    const std::array observations{due->observe(corridor),
                                  RegionalStreamingObservation{first, {}},
                                  RegionalStreamingObservation{second, {}}};
    WorkBudget firstFrame(credits);
    const auto firstPass = stream.advance(observations, {1, 1}, firstFrame);
    require(firstPass.status == Status::ready && firstPass.requests == 3 && firstPass.coalesced == 1
                && firstPass.submitted == 1 && firstPass.inFlight == 1
                && executor.queued.front()->key() == first && atlas->retainedBuilds == 0
                && cache.residence().reservedBytes > windowBytes,
            "one urgent job is charged and shared before leaving the frame");
    WorkBudget secondFrame(credits);
    const auto secondPass = stream.advance(observations, {2, 1}, secondFrame);
    require(secondPass.submitted == 2 && secondPass.inFlight == 3
                && executor.queued[1]->key() == second && executor.queued[2]->key() == third
                && controls.live == controlBytes && controls.peak == controlBytes,
            "pending keys coalesce with new requests, ahead of one configured corridor step");
    executor.finish(0);
    executor.finish(0);
    WorkBudget thirdFrame(credits);
    const auto thirdPass = stream.advance(observations, {0, 1}, thirdFrame);
    require(thirdPass.published == 1 && thirdPass.inFlight == 2
                && cache.lookup(first, thirdFrame).status == Status::missingData
                && cache.lookup(second, thirdFrame).status == Status::ready
                && cache.lookup(beyond, thirdFrame).status == Status::missingData
                && cache.residence().peakBytes <= quota->limit(),
            "one completion becomes visible, using ticket identity and no extra builds");
    stream.close();
    stream.close();
    require(cache.residence().reservedBytes == 0 && executor.stops == 1
                && cache.lookup(second, thirdFrame).geometry.volume() != nullptr,
            "closing releases pending envelopes and leaves published geometry available");
}

void streamingWithdrawal() {
    TrackingResource controls, upstream;
    const auto quota = std::make_shared<QuotaResource>(4 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 3);
    auto atlas = std::make_shared<Atlas>(Domain::ground);
    FixtureGeometryExecutor executor(2);
    RegionalGeometryStreaming stream(
        cache, executor, atlas, {1, 2, 0, fixtureDetailReservation, credits}, controls);
    const auto first = atlas->detailKey({firstRegion, 1});
    auto revised = first;
    ++revised.region.revision;
    const std::array original{RegionalStreamingObservation{first, {}}};
    const std::array next{RegionalStreamingObservation{revised, {}}};
    WorkBudget start(credits);
    require(stream.advance(original, {1, 1}, start).submitted == 1,
            "original request is in flight");
    const auto ticket = executor.queued.front()->ticket();
    WorkBudget insufficient(0);
    require(stream.advance({}, {0, 1}, insufficient).status == Status::workLimit,
            "an incomplete snapshot cannot cancel a pending request");
    WorkBudget supersede(credits);
    require(stream.advance(next, {1, 1}, supersede).submitted == 1
                && cache.residence().reservedBytes > 2 * windowBytes,
            "a withdrawn job remains charged until its executor returns ownership");
    executor.finish(0);
    WorkBudget revisit(credits);
    const auto refresh = stream.advance(original, {1, 1}, revisit);
    require(refresh.discarded == 1 && refresh.published == 0 && refresh.submitted == 1
                && executor.queued.back()->ticket() != ticket
                && cache.lookup(first, revisit).status == Status::missingData,
            "a revived key gets a new ticket and never publishes a withdrawn result");
    executor.finish(1);
    WorkBudget overflow(credits);
    const std::array tooMany{RegionalStreamingObservation{revised, {}}, original.front()};
    const auto saturated = stream.advance(tooMany, {0, 1}, overflow);
    require(saturated.requestLimit && saturated.published == 1
                && cache.lookup(first, overflow).geometry.ground() != nullptr,
            "overflow preserves interest in an omitted request until a complete frame");
}

void streamingPressure() {
    TrackingResource controls, upstream;
    const auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
    RegionalGeometryCache cache(quota, 1);
    auto atlas = std::make_shared<Atlas>(Domain::volume);
    FixtureGeometryExecutor executor(1);
    RegionalGeometryStreaming stream(
        cache, executor, atlas, {2, 1, 1, fixtureDetailReservation, 0}, controls);
    const auto first = atlas->detailKey({firstRegion, 1});
    const auto next = atlas->detailKey({firstRegion + 1, 1});
    const std::array corridor{next};
    const auto early = RegionalStreamingHorizon{4, 2, 2, .5, .5}.predict();
    const auto due = RegionalStreamingHorizon{4, 2, 2, .5, 1}.predict();
    require(early && due, "valid horizons are schedulable");
    const std::array speculative{early->observe(corridor)};
    const std::array urgent{due->observe(corridor)};
    WorkBudget work(credits);
    auto lease = cache.acquire(first, fixtureDetailReservation, *atlas, work);
    const auto resident = cache.residence().residentBytes;
    require(lease.status == Status::ready
                && stream.advance(speculative, {1, 1}, work).prefetchPressure
                && stream.advance(urgent, {1, 1}, work).status == Status::memoryLimit
                && cache.residence().residentBytes == resident && executor.queued.empty(),
            "speculation yields and urgent work cannot evict a borrowed detail");
    lease.geometry = {};
    require(stream.advance(speculative, {1, 1}, work).prefetchPressure
                && cache.lookup(first, work).status == Status::ready,
            "speculation does not evict resident detail");
    executor.reject = true;
    require(stream.advance(urgent, {1, 1}, work).executorBusy
                && cache.residence().reservedBytes == 0,
            "queue rejection releases its envelope without an implicit retry");
    executor.reject = false;
    const auto submitted = stream.advance(urgent, {2, 1}, work);
    require(submitted.submitted == 1 && submitted.inFlight == 1,
            "next explicit frame can submit an urgent key");
    require(stream.advance(urgent, {2, 1}, work).inFlightLimit,
            "the in-flight cap is observable while construction is pending");
    executor.finish(0);
    const auto refused = stream.advance(urgent, {1, 1}, work);
    require(refused.status == Status::workLimit && refused.refusedKey == next
                && refused.submitted == 0 && cache.residence().reservedBytes == 0
                && cache.lookup(next, work).status == Status::missingData,
            "a worker quota refusal publishes nothing and does not resubmit in the same frame");
}

void streamingWorker(bool profile = false) {
    using Clock = std::chrono::steady_clock;
    const auto elapsed = [](Clock::time_point start, Clock::time_point end) {
        return static_cast<long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
    };
    for (const auto domain : {Domain::ground, Domain::volume}) {
        TrackingResource controls, upstream, movementMemory;
        const auto quota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
        RegionalGeometryCache cache(quota, 2);
        auto atlas = std::make_shared<Atlas>(domain);
        atlas->cache = &cache;
        atlas->streaming = true;
        FixtureGeometryExecutor executor(1);
        RegionalGeometryStreaming stream(
            cache, executor, atlas, {1, 1, 0, fixtureDetailReservation, credits}, controls);
        const auto key = atlas->detailKey({firstRegion, 1});
        const std::array observations{RegionalStreamingObservation{key, {}}};
        WorkBudget work(credits);
        const auto start = Clock::now();
        require(stream.advance(observations, {1, 1}, work).submitted == 1,
                "accept on the owner before giving the task to a worker");
        const auto accepted = Clock::now();
        auto task = std::move(executor.queued.front());
        executor.queued.clear();
        std::latch entered(1), release(1);
        std::jthread worker([&] {
            entered.count_down();
            release.wait();
            task->run();
        });
        entered.wait();
        const auto pendingStart = Clock::now();
        const auto pending = stream.advance(observations, {1, 1}, work);
        const auto missing = atlas->load(key.region, work, movementMemory);
        const auto pendingEnd = Clock::now();
        release.count_down();
        worker.join();
        executor.completed.push_back(std::move(task));
        require(pending.status == Status::ready && pending.submitted == 0 && pending.published == 0
                    && missing.status == Status::missingData,
                "the owner returns while the worker is blocked, with no synchronous construction");
        const auto publishStart = Clock::now();
        const auto frame = stream.advance(observations, {1, 1}, work);
        const auto result = atlas->load(key.region, work, movementMemory);
        const auto ready = Clock::now();
        require(frame.published == 1 && result.status == Status::ready && atlas->retainedBuilds == 1
                    && cache.residence().reservedBytes == 0,
                "published native detail prepares a movement source without a second build");
        if (profile) {
            TrackingResource referenceMemory;
            auto referenceQuota = std::make_shared<QuotaResource>(2 * windowBytes, upstream);
            RegionalGeometryCache reference(referenceQuota, 2);
            Atlas synchronous(domain);
            synchronous.cache = &reference;
            WorkBudget syncWork(credits);
            const auto syncStart = Clock::now();
            const auto sync = synchronous.load(key.region, syncWork, referenceMemory);
            const auto syncEnd = Clock::now();
            require(sync.status == Status::ready
                        && sync.region->bounds.minimum() == result.region->bounds.minimum()
                        && sync.region->bounds.maximum() == result.region->bounds.maximum()
                        && sync.region->source->revision() == result.region->source->revision()
                        && synchronous.retainedBuildWork == atlas->retainedBuildWork,
                    "frame comparison uses the same revision, bounds and geometry construction");
            const auto emit = [&](const char* mode,
                                  const Atlas& producer,
                                  const RegionalGeometryCache& residency,
                                  long long owner,
                                  long long await,
                                  long long wall,
                                  std::uint64_t ownerWork,
                                  std::size_t frameControls) {
                const auto memory = residency.residence();
                std::printf("regional-frame domain=%s mode=%s owner_ns=%lld wait_ns=%lld "
                            "wall_ns=%lld owner_work=%llu build_work=%llu builds=%zu "
                            "cache_peak=%zu cache_resident=%zu controls=%zu\n",
                            domain == Domain::ground ? "ground" : "volume",
                            mode,
                            owner,
                            await,
                            wall,
                            static_cast<unsigned long long>(ownerWork),
                            static_cast<unsigned long long>(producer.retainedBuildWork),
                            producer.retainedBuilds,
                            memory.peakBytes,
                            memory.residentBytes,
                            frameControls);
            };
            const auto synchronousTime = elapsed(syncStart, syncEnd);
            emit("sync",
                 synchronous,
                 reference,
                 synchronousTime,
                 0,
                 synchronousTime,
                 syncWork.used(),
                 0);
            emit("worker",
                 *atlas,
                 cache,
                 std::max({elapsed(start, accepted),
                           elapsed(pendingStart, pendingEnd),
                           elapsed(publishStart, ready)}),
                 elapsed(accepted, ready),
                 elapsed(start, ready),
                 work.used(),
                 controls.peak);
        }
    }
}

enum class RegionalDeviation {
    none,
    renewed,
    noPermit,
    oldPermit,
    revoked,
    missingData
};

struct MovingRouteSettings {
    std::uint64_t maximumWork = credits;
    SearchLimits search{64, 128, windowBytes};
    Vec3 translation = atlasOrigin;
    double roundTripError = 1e-10;
    std::optional<std::uint64_t> unavailableAfter;
    RegionalDeviation deviation{};
    RegionalProbe* probe{};
    RegionalTiming* timing{};
};

template <typename Operation>
auto measureWork(WorkBudget& work, std::uint64_t& counter, Operation&& operation) {
    const auto before = work.used();
    auto result = operation();
    counter += work.used() - before;
    return result;
}

enum class RouteEnd {
    port,
    local,
    revoked
};

MovingMetrics movingRoute(Domain domain,
                          std::uint64_t count,
                          RouteEnd end = RouteEnd::port,
                          std::string_view abstractStrategy = {},
                          bool repairRoute = false,
                          MovingRouteSettings settings = {}) {
    Atlas atlas(domain, true, settings.translation, settings.roundTripError);
    atlas.timing = settings.timing;
    PhysicalWorld world(domain, false, settings.translation);
    TrackingResource memory;
    WorkBudget work(settings.maximumWork);
    MovingMetrics metrics;
    AtlasTopology topology(atlas, count);
    const auto config = fixtureConfiguration();
    SearchRegistry registry;
    const auto builder =
        NavigationBuilder().body(body, world).configuration(config).search(registry);
    std::array<RegionalRouteEdge, 1> exclusions;
    std::optional<RegionalRouteRepair> repair;
    if (repairRoute) {
        topology.constrainedFrom = SearchState{1};
        topology.constrained = model(domain, 3, constrainedPortRevision);
        repair.emplace(topology, world, body, config, SourceRevision{60, 1}, exclusions, work);
    }
    TrackingResource summaryMemory;
    std::pmr::vector<SearchPathStep> path(&summaryMemory);
    SearchReport route;
    std::uint64_t routeOffset = 0;
    if (!abstractStrategy.empty()) {
        auto& view = repair ? static_cast<RegionalRouteTopology&>(*repair) : topology;
        route = measureWork(work, metrics.selection, [&] {
            return selectRoute(
                view, {0}, abstractStrategy, settings.search, work, summaryMemory, path);
        });
        require(end == RouteEnd::local && route.status == SearchStatus::found
                    && route.pathSize == count + 1 && route.cost == static_cast<double>(count + 1)
                    && atlas.loads == 0 && topology.anchorCalls == 0 && topology.linkCalls == 0,
                "abstract route is selected before any native data or port model is loaded");
        metrics.pathBytes = summaryMemory.live;
    }
    const auto windowRevision = [](std::uint64_t index) { return SourceRevision{53, index + 1}; };
    const auto request = [&](std::uint64_t index) -> RegionalMovementRequest {
        if (!abstractStrategy.empty()) {
            auto resolved = resolveRegionalStep(topology,
                                                route,
                                                path,
                                                index,
                                                body,
                                                windowRevision(index),
                                                windowBytes,
                                                work,
                                                summaryMemory);
            require(resolved.status == Status::ready && resolved.request,
                    "selected abstract action resolves under the same topology revision");
            require(index + 1 == count
                        ? !resolved.request->port
                        : resolved.request->port && resolved.request->port->duration == duration,
                    "selected preferred port precedes the local destination step");
            return std::move(*resolved.request);
        }
        return end == RouteEnd::local && index + 1 == count ? atlas.localRequest(index)
                                                            : atlas.request(index);
    };
    const auto prepare = [&](std::uint64_t index,
                             std::size_t cap) -> std::unique_ptr<NavigationPlan> {
        auto before = work.used(), beforeLoad = atlas.loadWork;
        const auto start = settings.timing ? std::chrono::steady_clock::now()
                                           : std::chrono::steady_clock::time_point{};
        const auto recordPreparation = [&] {
            const auto load = atlas.loadWork - beforeLoad;
            metrics.load += load;
            metrics.preparation += work.used() - before - load;
            if (settings.timing) {
                settings.timing->preparation +=
                    std::chrono::duration_cast<std::chrono::nanoseconds>(
                        std::chrono::steady_clock::now() - start);
            }
        };
        if (repair) {
            const auto refine = [&](SourceRevision revision) {
                return builder.refineRegional(*repair,
                                              route,
                                              path,
                                              index - routeOffset,
                                              atlas,
                                              revision,
                                              {windowBytes, cap},
                                              memory);
            };
            if (index == 1) {
                const auto priorBytes = memory.live;
                auto rejected = refine({59, index + 1});
                const auto loadedWork = work.used();
                const auto paused = rejected.advanceFrame({4096, std::chrono::nanoseconds::zero()});
                require(paused.stop == NavigationFrameStop::timeLimit && !paused.steps
                            && work.used() == loadedWork && !rejected.takePlan(),
                        "a paused local plan retains its grant and cannot transfer");
                const auto finished = rejected.advanceFrame({4096, std::chrono::seconds{30}});
                require(finished.stop == NavigationFrameStop::settled
                            && finished.workUsed == work.used()
                            && rejected.report().search.status == SearchStatus::noPath
                            && memory.live == priorBytes,
                        "preferred port exceeds its model range and releases the rejected window");
                const auto lastRevision = repair->revision();
                const auto consumed = work.used();
                require(repair->exclude(rejected) == Status::ready
                            && repair->revision() != lastRevision && work.used() > consumed
                            && topology.revision() == SourceRevision{58, 1},
                        "reject only this arc under the original grant and shared topology");
                const auto start = path[index - routeOffset].state;
                route = selectRoute(
                    *repair, start, abstractStrategy, settings.search, work, summaryMemory, path);
                routeOffset = index;
                require(route.status == SearchStatus::found
                            && path[1].action == AtlasTopology::alternate
                            && path[2].action == AtlasTopology::preferred,
                        "replan from the same full anchor while retaining other preferred arcs");
                metrics.replan += work.used() - before;
                before = work.used();
                beforeLoad = atlas.loadWork;
            }
            auto refined = refine(windowRevision(index));
            const auto first = refined.advanceFrame({1, std::chrono::seconds{30}});
            require(
                first.steps == 1 && first.workUsed == work.used()
                    && (first.stop == NavigationFrameStop::settled
                        || (first.stop == NavigationFrameStop::stepLimit && !refined.takePlan())),
                "a slice advances the existing regional plan under the same grant");
            require(refined.advance(4096).phase == NavigationPhase::ready,
                    "refinement returns the existing physical plan for the selected leg");
            auto result = refined.takePlan();
            if (index == 1)
                require(result
                            && result->prepared()->phases().back().candidate.request().duration
                                   == duration - step,
                        "replacement plan actually uses the alternate port's distinct duration");
            recordPreparation();
            return result;
        }
        auto loaded = RegionalMovementWindow::build(atlas, request(index), cap, work, memory);
        require(loaded.status == Status::ready && loaded.window
                    && loaded.statistics.peakBytes <= cap,
                "next native window loads within the remaining allowance");
        auto result = plan(std::move(*loaded.window), world, work, memory);
        require(result.plan && result.plan->advance(4096).phase == NavigationPhase::ready,
                "native path clears the wall with moving anchors");
        recordPreparation();
        return std::move(result.plan);
    };

    auto first = prepare(0, windowBytes);
    MovingHost host{world,
                    {body, world.revision(), 1, 0, first->prepared()->request().initial, {}},
                    windowRevision(0),
                    {}};
    auto phases = first->prepared()->phases().size();
    auto guideTime = first->prepared()->duration();
    host.probe = settings.probe;
    if (settings.probe)
        settings.probe->frontierTime = guideTime;
    const SourceRevision owner{56, 1};
    auto execution = first->execution(owner);
    require(bool(execution), "native route has one grant");
    first.reset();
    std::uint64_t sequence = 0;
    const auto propose = [&] {
        auto next = measureWork(
            work, metrics.execution, [&] { return execution->propose(host.observed, step); });
        require(next.command && next.command->execution() == owner
                    && next.command->sequence() == ++sequence,
                "one owner and monotonically ordered commands for the entire route");
        return *next.command;
    };
    const auto acknowledge = [&](const ExecutionReceipt& receipt) {
        return measureWork(
            work, metrics.execution, [&] { return execution->acknowledge(receipt); });
    };
    if (repairRoute) {
        require(acknowledge(host.apply(propose())).event == ExecutionEvent::began
                    && host.observed.owner == owner,
                "old authority is already active during successor repair");
    }
    double elapsed = 0;
    for (std::uint64_t index = 0; index < count; ++index) {
        const bool continues = index + 1 < count;
        const bool localFinish = !continues && end == RouteEnd::local;
        require(phases >= (localFinish ? 2 : 3), "native guide has multiple local detour phases");
        metrics.phases += phases;
        const auto outgoingBytes = execution->regionalResidentBytes();
        require(outgoingBytes > 0 && outgoingBytes < windowBytes, "active region is charged");
        std::size_t incomingBytes = 0, incomingPhases = 0;
        double incomingTime = 0;
        if (continues) {
            auto next = prepare(index + 1, windowBytes - outgoingBytes);
            incomingPhases = next->prepared()->phases().size();
            incomingTime = next->prepared()->duration();
            host.permit = PortPermit{{57, index + 1},
                                     windowRevision(index),
                                     windowRevision(index + 1),
                                     next->prepared()->request().initial};
            const auto staged = measureWork(work, metrics.execution, [&] {
                return next->stageRegional(*execution, host.permit->id, windowBytes);
            });
            require(staged == MovementStatus::ready,
                    "stage the next native window under the same regional allowance");
            const auto joint = execution->regionalResidentBytes();
            require(joint > outgoingBytes && joint <= windowBytes && memory.live >= joint,
                    "both native windows are resident and accounted for");
            incomingBytes = joint - outgoingBytes;
            metrics.jointResidence = std::max(metrics.jointResidence, joint);
        }
        const auto gate = origin(index, settings.translation).x + (wallBegin + wallEnd) / 2;
        bool crossed = false, curved = false, reachedPort = false;
        const bool deviates = continues && settings.deviation != RegionalDeviation::none;
        const bool deviatesOnReceipt = deviates && index % 2 == 0;
        const auto displace = [&] {
            host.observed.state.position.z += .125;
            host.reserveBrake(host.observed.state);
        };
        for (std::size_t tick = 0; tick < 3 * phases && !reachedPort; ++tick) {
            const auto command = propose();
            const auto before = host.observed.state.position;
            auto receipt = host.apply(command);
            require(receipt.status == ExecutionReceiptStatus::applied,
                    "native phase accepted by host");
            if (deviatesOnReceipt && command.regionalContinuation()) {
                displace();
                receipt.observation = host.observed;
            }
            const auto update = acknowledge(receipt);
            if (deviatesOnReceipt && command.regionalContinuation())
                require(update.event == ExecutionEvent::advanced && update.report.recoveryNeeded
                            && !update.report.interruptionRequested,
                        "applied deviated frontier stays available for explicit renewal");
            if (command.kind() == MovementCommandKind::advance) {
                const auto& movement = command.candidate().request();
                const auto after = host.observed.state.position;
                crossed |= before.x < gate && after.x >= gate;
                const auto delta = movement.terminal.position - movement.initial.position;
                curved |= cross(delta, after - movement.initial.position).length() > 1e-7;
            }
            reachedPort = command.final() || command.regionalContinuation().has_value();
            if (reachedPort)
                require(command.phaseFinal() && command.final() == !continues,
                        "only the final destination releases physical authority");
        }
        elapsed += guideTime;
        const auto arrivalVelocity = localFinish ? Vec3{} : portVelocity;
        require(reachedPort && crossed && curved && host.observed.state.velocity == arrivalVelocity
                    && host.observed.time == elapsed && execution->report().elapsed == elapsed,
                "observed curved detour reaches its expected state on the global clock");
        if (!continues)
            break;
        require(host.observed.owner == owner
                    && execution->regionalResidentBytes() == outgoingBytes + incomingBytes,
                "frontier receipt keeps authority and both native windows");
        if (deviates && !deviatesOnReceipt) {
            displace();
            ++host.observed.version;
        }
        const bool missingDetail = settings.unavailableAfter == index;
        if (missingDetail) {
            require(!repairRoute && route.status == SearchStatus::found
                        && path[index + 1].state == SearchState{index + 1}
                        && host.observed.state == host.permit->frontier && !execution->arrival(),
                    "the moving prefix is confirmed independently of the abstract destination");
            atlas.absent = firstRegion + index + 2;
            const auto bytes = memory.live;
            const auto loads = atlas.loads;
            const auto unavailable = atlas.load({*atlas.absent, 1}, work, memory);
            require(
                unavailable.status == Status::missingData && !unavailable.region
                    && memory.live == bytes && atlas.loads == loads,
                "the successor's exclusive region is no longer available and no detail is added");
            topology.partial = true;
            topology.missingFrom = path[index + 1].state;
            ++topology.version.revision;
            const auto stale = resolveRegionalStep(topology,
                                                   route,
                                                   path,
                                                   index + 1,
                                                   body,
                                                   windowRevision(index + 1),
                                                   windowBytes,
                                                   work,
                                                   summaryMemory);
            require(stale.status == Status::stale && !stale.request,
                    "the old itinerary cannot resolve under partial coverage");
            const auto partial = selectRoute(topology,
                                             *topology.missingFrom,
                                             abstractStrategy,
                                             settings.search,
                                             work,
                                             summaryMemory,
                                             path);
            require(
                partial.status == SearchStatus::missingData && !execution->arrival(),
                "a fresh search from the observed port distinguishes missing data from no path");
        }
        const bool revoked = end == RouteEnd::revoked || missingDetail
                             || settings.deviation == RegionalDeviation::revoked;
        const auto canonicalPermit = host.permit->id;
        const auto renewal = [&](SourceRevision permit) {
            const auto before = work.used();
            const auto proposal = measureWork(work, metrics.execution, [&] {
                return execution->proposeRegionalContinuation(host.observed, permit);
            });
            metrics.renewal += work.used() - before;
            return proposal;
        };
        if (deviates && settings.deviation == RegionalDeviation::oldPermit) {
            const auto denied = renewal(canonicalPermit);
            require(!denied.command && denied.update.report.interruptionRequested,
                    "a canonical permit cannot authorize a deviated start");
        } else if (deviates) {
            host.permit->id = {58, index + 1};
            host.permit->frontier = host.observed.state;
        }
        host.permit->available = !revoked;
        const auto transition = [&]() -> std::optional<MovementCommand> {
            if (!deviates)
                return propose();
            if (settings.deviation == RegionalDeviation::noPermit) {
                const auto denied = execution->propose(host.observed, step);
                require(!denied.command && denied.update.report.interruptionRequested
                            && denied.update.report.problem.issue == ExecutionIssue::deviation,
                        "ordinary continuation refuses the noncanonical frontier");
                return {};
            }
            if (settings.deviation == RegionalDeviation::oldPermit)
                return {};
            if (settings.deviation == RegionalDeviation::missingData)
                world.unavailableDeparture = host.observed.state;
            const auto proposal = renewal(host.permit->id);
            if (settings.deviation == RegionalDeviation::missingData) {
                require(!proposal.command && proposal.update.report.interruptionRequested
                            && proposal.update.report.problem.movement
                                   == MovementStatus::missingData,
                        "missing physical coverage refuses renewal with its own status");
                return {};
            }
            require(proposal.command && proposal.command->execution() == owner
                        && proposal.command->sequence() == ++sequence
                        && proposal.command->candidate().request().initial == host.observed.state,
                    "renewal prepares the original successor from the actual moving frontier");
            return proposal.command;
        }();
        std::optional<ExecutionReceipt> receipt;
        if (transition) {
            require(transition->kind() == MovementCommandKind::transition
                        && transition->regionalContinuation() == host.permit->id,
                    "the successor needs a stamped transition from the exact frontier");
            receipt = host.apply(*transition);
            if (deviates) {
                const auto unknown =
                    acknowledge({owner, sequence, ExecutionReceiptStatus::unknown});
                require(unknown.event == ExecutionEvent::awaitingReceipt
                            && unknown.report.authority == ExecutionAuthority::unknown
                            && execution->regionalResidentBytes() == outgoingBytes + incomingBytes
                            && !renewal(*transition->regionalContinuation()).command
                            && !execution->arrival(),
                        "an unknown transfer retains both windows and blocks another renewal");
                if (receipt->status == ExecutionReceiptStatus::applied) {
                    auto wrongProof = *receipt;
                    wrongProof.regionalContinuation = canonicalPermit;
                    require(acknowledge(wrongProof).event == ExecutionEvent::awaitingReceipt
                                && execution->regionalResidentBytes()
                                       == outgoingBytes + incomingBytes,
                            "an applied receipt echoing the superseded proof settles nothing");
                }
            }
        }
        const auto beforeReceipt = memory.live;
        if (!transition || revoked) {
            if (receipt) {
                require(receipt->status == ExecutionReceiptStatus::declined
                            && acknowledge(*receipt).event == ExecutionEvent::declined
                            && host.observed.state == host.permit->frontier,
                        "revoking the permit leaves the body at its observed frontier");
            }
            require(host.observed.owner == owner && !execution->arrival()
                        && execution->regionalResidentBytes() == outgoingBytes + incomingBytes,
                    "port revocation has no movement effect and retains both native windows");
            const auto beforeStop = host.observed;
            const auto stop = propose();
            require(acknowledge(host.apply(stop)).event == ExecutionEvent::interrupted
                        && !execution->arrival() && execution->stopped()
                        && execution->stopped()->state == host.observed.state
                        && !host.observed.owner && host.observed.state.velocity == Vec3{}
                        && host.observed.state.support == beforeStop.state.support
                        && host.observed.state.position
                               == beforeStop.state.position + portVelocity * .5
                        && host.observed.time == beforeStop.time + step
                        && execution->regionalResidentBytes() == 0
                        && memory.live + outgoingBytes + incomingBytes <= beforeReceipt,
                    "observed brake settles the old authority and releases both windows");
            execution.reset();
            require(memory.live == 0, "no PMR allocation survives interrupted execution");
            if (missingDetail) {
                const auto progress = host.observed.state.position.x - settings.translation.x - 2;
                require(progress == tileSize * static_cast<double>(index + 1) + .5
                            && atlas.loads == 2 * (index + 2),
                        "exact prefix and stopping distance, with no further window acquired");
                std::printf("distant-unavailable domain=%s confirmed=%llu stop-x=%.1f peak=%zu\n",
                            domain == Domain::ground ? "ground" : "volume",
                            static_cast<unsigned long long>(index + 1),
                            progress,
                            memory.peak);
            }
            if (deviates)
                require(host.observed.state.position.z == beforeStop.state.position.z,
                        "the fallback preserves the actual lateral position");
            return metrics;
        }
        require(acknowledge(*receipt).event == ExecutionEvent::began && host.observed.owner == owner
                    && !execution->report().recoveryNeeded && host.observed.time == elapsed
                    && host.observed.state.velocity == portVelocity
                    && execution->regionalResidentBytes() == incomingBytes
                    && memory.live + outgoingBytes <= beforeReceipt,
                "applied transfer returns the old native window without advancing the clock");
        phases = incomingPhases;
        guideTime = incomingTime;
    }
    const auto arrival = execution->arrival();
    const bool local = end == RouteEnd::local;
    auto expected = anchor(domain, local, true);
    expected.position = expected.position + origin(local ? count - 1 : count, settings.translation);
    require(arrival && arrival->state == host.observed.state && arrival->time == host.observed.time
                && !host.observed.owner && host.observed.state == expected
                && atlas.loads == 2 * count - (local ? 1 : 0) + (repairRoute ? 2 : 0)
                && execution->regionalResidentBytes() == 0,
            "all regions loaded on demand and final arrival releases the last leases");
    execution.reset();
    require(memory.live == 0, "all PMR allocations returned after execution");
    metrics.peak = memory.peak;
    metrics.work = work.used();
    metrics.summaryPeak = summaryMemory.peak;
    if (settings.probe) {
        settings.probe->resources(memory, summaryMemory, work.used(), metrics.jointResidence);
        if (settings.timing)
            settings.probe->preparation = settings.timing->preparation;
    }
    require(metrics.work
                == metrics.selection + metrics.load + metrics.preparation + metrics.execution
                       + metrics.replan,
            "all cumulative credits attributed to exactly one pipeline stage");
    std::printf(
        "native-moving domain=%s end=%s windows=%llu work=%llu peak=%zu joint=%zu phases=%zu\n",
        domain == Domain::ground ? "ground" : "volume",
        local ? "local" : "port",
        static_cast<unsigned long long>(count),
        static_cast<unsigned long long>(metrics.work),
        metrics.peak,
        metrics.jointResidence,
        metrics.phases);
    if (settings.deviation == RegionalDeviation::renewed)
        std::printf("regional-renewal windows=%llu work=%llu\n",
                    static_cast<unsigned long long>(count),
                    static_cast<unsigned long long>(metrics.renewal));
    if (!abstractStrategy.empty()) {
        const auto resolved = count + (repairRoute ? 1 : 0);
        require(topology.linkCalls == resolved && topology.anchorCalls == 2 * resolved
                    && summaryMemory.live == metrics.pathBytes,
                "resolve only one leg per prepared window; retain only compact path storage");
        std::printf("regional-summary windows=%llu strategy=%.*s peak=%zu path=%zu\n",
                    static_cast<unsigned long long>(count),
                    static_cast<int>(abstractStrategy.size()),
                    abstractStrategy.data(),
                    metrics.summaryPeak,
                    metrics.pathBytes);
        std::printf(
            "regional-work selection=%llu load=%llu preparation=%llu execution=%llu replan=%llu\n",
            static_cast<unsigned long long>(metrics.selection),
            static_cast<unsigned long long>(metrics.load),
            static_cast<unsigned long long>(metrics.preparation),
            static_cast<unsigned long long>(metrics.execution),
            static_cast<unsigned long long>(metrics.replan));
    }
    if (settings.timing)
        std::printf("regional-timing loads=%zu provider_ns=%lld preparation_ns=%lld\n",
                    atlas.loads,
                    static_cast<long long>(settings.timing->provider.count()),
                    static_cast<long long>(settings.timing->preparation.count()));
    return metrics;
}

enum class StoppedRouteCase {
    alternate,
    refusals,
    restored,
    edited,
    editedAtAnchor,
    streamed
};

struct StreamedRouteFixture {
    explicit StreamedRouteFixture(const std::shared_ptr<Atlas>& atlas, bool deferLast = false)
        : revisions{{{atlas->detailKey({firstRegion, 1})},
                     {atlas->detailKey({firstRegion + 1, 1})},
                     {atlas->detailKey({firstRegion + 2, 1})}}},
          view(revisions), quota(std::make_shared<QuotaResource>(4 * windowBytes, upstream)),
          cache(quota, revisions.size(), view), executor(revisions.size()),
          stream(cache,
                 executor,
                 atlas,
                 {revisions.size(), revisions.size(), 0, fixtureDetailReservation, credits, 1},
                 controls) {
        atlas->cache = &cache;
        atlas->streaming = true;
        const std::array keys{RegionalStreamingObservation{revisions[0].key, {}},
                              RegionalStreamingObservation{revisions[1].key, {}},
                              RegionalStreamingObservation{revisions[2].key, {}}};
        const auto initial = std::span{keys}.first(keys.size() - std::size_t(deferLast));
        require(stream.advance(initial, {initial.size(), initial.size(), 1}, work).submitted
                    == initial.size(),
                "initial regional suffix is built through the worker path");
        while (!executor.queued.empty())
            executor.finish(0);
        require(stream.advance(initial, {0, initial.size(), 2}, work).published == initial.size(),
                "initial frontier uses published geometry");
    }

    TrackingResource controls, upstream;
    std::array<FixtureRegionRevision, 3> revisions;
    FixtureRevisionView view;
    std::shared_ptr<QuotaResource> quota;
    RegionalGeometryCache cache;
    FixtureGeometryExecutor executor;
    RegionalGeometryStreaming stream;
    WorkBudget work{credits};
};

MovingMetrics resumeStoppedRoute(Domain domain,
                                 std::uint64_t count,
                                 StoppedRouteCase scenario = StoppedRouteCase::alternate,
                                 std::size_t waitingTicks = 1,
                                 RegionalProbe* probe = nullptr) {
    const bool useStreaming = scenario == StoppedRouteCase::streamed;
    const bool restored = scenario == StoppedRouteCase::restored || useStreaming;
    const bool stationary = scenario == StoppedRouteCase::editedAtAnchor;
    const bool edited = stationary || scenario == StoppedRouteCase::edited;
    const auto atlasOwner = std::make_shared<Atlas>(domain, true);
    auto& atlas = *atlasOwner;
    std::optional<StreamedRouteFixture> streamed;
    if (useStreaming) {
        require(count == 3, "streamed edit fixture owns three regions");
        streamed.emplace(atlasOwner);
    }
    AtlasTopology topology(atlas, count);
    PhysicalWorld world(domain);
    WorkBudget work(credits);
    TrackingResource memory, summaryMemory;
    const auto configuration = fixtureConfiguration();
    SearchRegistry registry;
    const auto builder =
        NavigationBuilder().body(body, world).configuration(configuration).search(registry);
    std::array<RegionalRouteEdge, 1> exclusions;
    std::optional<RegionalRouteRepair> repair;
    std::pmr::vector<SearchPathStep> path(&summaryMemory);
    SearchReport route{};
    std::uint64_t windowRevision = 0;
    const auto select = [&](SearchState initial) {
        if (!restored || !repair)
            repair.emplace(topology,
                           world,
                           body,
                           configuration,
                           SourceRevision{64, topology.version.revision},
                           exclusions,
                           work);
        route = selectRoute(*repair,
                            initial,
                            searchAlgorithms::aStar,
                            {64, 128, windowBytes},
                            work,
                            summaryMemory,
                            path);
        return route.status;
    };
    const auto refine = [&](std::size_t index,
                            std::size_t cap,
                            const RegionalStoppedDeparture* departure = nullptr,
                            std::pmr::memory_resource* windowMemory = nullptr) {
        return builder.refineRegional(*repair,
                                      route,
                                      path,
                                      index,
                                      atlas,
                                      {65, ++windowRevision},
                                      {windowBytes, cap},
                                      memory,
                                      departure,
                                      windowMemory);
    };
    const auto prepare = [&](std::size_t index,
                             std::size_t cap,
                             const RegionalStoppedDeparture* departure = nullptr) {
        const auto start = probe ? probe->elapsed() : std::chrono::nanoseconds{};
        auto refined = refine(index, cap, departure);
        require(refined.advance(4096).phase == NavigationPhase::ready,
                "prepare a real regional guide from the selected suffix");
        auto result = refined.takePlan();
        if (probe)
            probe->preparation += probe->elapsed() - start;
        return result;
    };
    const auto move = [](MovingHost& host, MovementExecution& execution) {
        auto next = execution.propose(host.observed, step);
        require(bool(next.command), "regional movement supplies a command");
        const auto command = *next.command;
        const auto receipt = host.apply(command);
        require(receipt.status == ExecutionReceiptStatus::applied
                    && execution.acknowledge(receipt).report.problem.issue == ExecutionIssue::none,
                "regional command is applied and observed under its owner");
        return command;
    };
    const auto stage = [&](MovingHost& host, MovementExecution& execution, std::size_t index) {
        const auto resident = execution.regionalResidentBytes();
        auto plan = prepare(index, windowBytes - resident);
        const auto& guide = *plan->prepared();
        host.permit = PortPermit{
            {66, windowRevision}, host.region, guide.revision(), guide.request().initial};
        require(plan->stageRegional(execution, host.permit->id, windowBytes)
                    == MovementStatus::ready,
                "staged successor shares the established physical allowance");
        if (probe)
            probe->joint = std::max(probe->joint, execution.regionalResidentBytes());
    };

    require(select({0}) == SearchStatus::found && path[2].action == AtlasTopology::preferred,
            "original route chooses the preferred port past the first frontier");
    auto first = prepare(0, windowBytes);
    const auto initial = first->prepared()->request().initial;
    MovingHost host{
        world, {body, world.revision(), 1, 0, initial, {}}, first->prepared()->revision(), {}};
    host.probe = probe;
    if (probe)
        probe->frontierTime = first->prepared()->duration();
    const SourceRevision original{67, 1}, replacement{68, 1};
    auto outgoing = first->execution(original);
    require(bool(outgoing), "admit the original route");
    first.reset();
    stage(host, *outgoing, 1);
    for (std::size_t tick = 0; !host.brakingReserved && tick < 64; ++tick)
        move(host, *outgoing);
    require(host.brakingReserved && host.observed.owner == original && !outgoing->arrival(),
            "first window is a confirmed prefix under the original owner");
    const auto initialRevision = topology.revision();
    if (restored) {
        if (streamed) {
            auto& changed = streamed->revisions.back();
            ++changed.key.region.revision;
            changed.changedFrame = 3;
        } else {
            atlas.absent = firstRegion + 2;
        }
        const auto resident = memory.live;
        auto missing = refine(1, windowBytes - outgoing->regionalResidentBytes());
        const auto expected = streamed ? Status::stale : Status::missingData;
        const auto region =
            streamed ? std::nullopt : std::optional{SourceRevision{firstRegion + 2, 1}};
        require(
            missing.report().problem.source == expected && !missing.takePlan()
                && missing.missingRegion() == region && memory.live == resident
                && !outgoing->arrival(),
            "retired or missing successor detail leaves the confirmed prefix and active leases");
        topology.partial = true;
        topology.missingFrom = SearchState{1};
        ++topology.version.revision;
        require(!missing.missingRegion(), "a superseded topology retires the missing-region hint");
        host.permit->available = false;
        if (streamed) {
            const auto frontier = host.observed;
            const auto superseded = outgoing->propose(host.observed, step);
            require(superseded.command
                        && superseded.command->kind() == MovementCommandKind::transition
                        && outgoing->acknowledge(host.apply(*superseded.command)).event
                               == ExecutionEvent::declined
                        && host.observed.state == frontier.state && host.observed.owner == original,
                    "the host rejects the retired permit without transferring physical authority");
        }
        outgoing->requestInterruption();
    } else {
        host.observed.state.position.z += .125;
        ++host.observed.version;
        host.reserveBrake(host.observed.state);
        const auto failedHandoff = outgoing->propose(host.observed, step);
        require(!failedHandoff.command && failedHandoff.update.report.interruptionRequested,
                "deviated frontier requests an interruption without a renewed permit");
    }
    auto stop = outgoing->propose(host.observed, step);
    require(stop.command && stop.command->kind() == MovementCommandKind::interrupt,
            "original grant orders its physical brake");
    const auto stopReceipt = host.apply(*stop.command);
    require(
        outgoing->acknowledge({original, stop.command->sequence(), ExecutionReceiptStatus::unknown})
                    .event
                == ExecutionEvent::awaitingReceipt
            && !outgoing->stopped(),
        "an already applied brake remains unresolved until its applied receipt arrives");

    RegionalStoppedDeparture departure{
        *outgoing, host.observed, {1}, {count}, NavigationStopConnector{atlas.movement, duration}};
    const auto beforeRecovery = work.used();
    const auto loads = atlas.loads;
    if (!restored) {
        topology.preferredClosed = true;
        ++topology.version.revision;
        require(select(departure.anchor) == SearchStatus::found
                    && path.front().state == departure.anchor
                    && path.back().state == departure.destination
                    && path[1].action == AtlasTopology::alternate,
                "restart chooses an alternate port while retaining the original destination");
        require(refine(0, windowBytes, &departure).report().problem.issue
                        == NavigationIssue::invalidInput
                    && atlas.loads == loads,
                "unknown stop cannot authorize loading or preparation");
    }
    require(outgoing->acknowledge(stopReceipt).event == ExecutionEvent::interrupted
                && outgoing->stopped() && !outgoing->arrival() && !host.observed.owner
                && outgoing->regionalResidentBytes() == 0 && memory.live == 0,
            "applied interruption releases all prefix detail without recording arrival");

    if (edited) {
        // Close the port behind the stopped body. The same destination
        // remains reachable through the alternate forward suffix.
        world.blockedPort = true;
        ++world.version.revision;
        require(repair->revision() == SourceRevision{}
                    && refine(0, windowBytes, &departure).report().problem.issue
                           == NavigationIssue::stale
                    && atlas.loads == loads && memory.live == 0,
                "a physical edit stales the old view without bringing back released detail");
        require(select(departure.anchor) == SearchStatus::found
                    && path.back().state == departure.destination,
                "a new view adopts the physical revision under the same cumulative work grant");
        const auto rejectBeforeLoad = [&](const RegionalStoppedDeparture& candidate,
                                          NavigationIssue issue) {
            require(refine(0, windowBytes, &candidate).report().problem.issue == issue
                        && atlas.loads == loads && memory.live == 0 && !host.observed.owner,
                    "a malformed or stale stop cannot load regional detail");
        };
        rejectBeforeLoad(departure, NavigationIssue::stale);
        auto restamped = departure;
        restamped.observation.source = world.revision();
        rejectBeforeLoad(restamped, NavigationIssue::stale);
        hold(host.observed, world);
        host.observed.source = world.revision();
        departure.observation = host.observed;
        if (stationary) {
            auto local = host.observed.state;
            local.position = local.position - origin(1);
            atlas.revisedEntry.emplace(SourceRevision{firstRegion + 1, 1}, local);
        }
        auto changed = departure;
        changed.observation.state.position.z += .125;
        rejectBeforeLoad(changed, NavigationIssue::stale);
        auto absent = departure;
        absent.connector.reset();
        rejectBeforeLoad(absent, NavigationIssue::stale);
        auto invalid = departure;
        invalid.connector->duration = 0;
        rejectBeforeLoad(invalid, NavigationIssue::invalidInput);
        require(refine(0, 512, &departure).report().problem.source == Status::memoryLimit
                    && memory.live == 0 && !host.observed.owner,
                "new-world preparation cannot escape the detail quota");
        world.unavailableDeparture = departure.observation.state;
        require(refine(0, windowBytes, &departure).report().problem.movement
                        == MovementStatus::missingData
                    && memory.live == 0 && !host.observed.owner,
                "the first window is retired if the connector lacks new-world coverage");
        world.unavailableDeparture.reset();
    }

    if (restored) {
        std::pmr::vector<SearchPathStep>(&summaryMemory).swap(path);
        const auto waitingWork = work.used();
        const auto missingRevision = topology.revision();
        auto unpublished = missingRevision;
        ++unpublished.revision;
        require(repair->revision() == SourceRevision{}
                    && repair->refreshTopology(initialRevision) == Status::stale
                    && repair->refreshTopology(unpublished) == Status::stale && atlas.loads == loads
                    && work.used() == waitingWork && !summaryMemory.live && !memory.live,
                "waiting and out-of-order events consume no search credits and retain no detail");
        const auto waitingFrom = host.observed.time;
        const auto stoppedState = host.observed.state;
        for (std::size_t tick = 0; tick < waitingTicks; ++tick)
            hold(host.observed, world);
        require(host.observed.state == stoppedState && !host.observed.owner
                    && host.observed.time - waitingFrom == waitingTicks * step
                    && work.used() == waitingWork && atlas.loads == loads && memory.live == 0,
                "the stopped agent waits without another purchase of work or regional detail");
        std::printf("regional-wait domain=%s ticks=%zu simulation_time=%.1f\n",
                    domain == Domain::ground ? "ground" : "volume",
                    waitingTicks,
                    host.observed.time - waitingFrom);
        departure.observation = host.observed;
        atlas.absent.reset();
        if (streamed)
            topology.revisedRegion = streamed->revisions.back().key.region;
        topology.partial = false;
        topology.missingFrom.reset();
        ++topology.version.revision;
        const auto available = topology.revision();
        require(repair->refreshTopology(available) == Status::ready
                    && repair->refreshTopology(available) == Status::stale
                    && repair->refreshTopology(missingRevision) == Status::stale
                    && work.used() == waitingWork + 1 && atlas.loads == loads,
                "one new published revision is adopted without a hidden query or load");
        require(select(departure.anchor) == SearchStatus::found
                    && path.front().state == departure.anchor
                    && path.back().state == departure.destination
                    && path[1].action == AtlasTopology::preferred,
                "new search keeps the goal and can use the restored successor");
        if (streamed) {
            const auto key = streamed->revisions.back().key;
            const std::array observations{RegionalStreamingObservation{key, {}}};
            const auto frameNumber = 3 + waitingTicks;
            require(streamed->stream.advance(observations, {1, 1, frameNumber}, streamed->work)
                            .submitted
                        == 1,
                    "only the reopened region is submitted after its stability window");
            auto pending = refine(0, windowBytes, &departure);
            require(pending.missingRegion() == key.region && !pending.takePlan()
                        && !host.observed.owner && memory.live == 0,
                    "a pending replacement cannot authorize departure from the observed stop");
            streamed->executor.finish(0);
            require(streamed->stream.advance(observations, {0, 1, frameNumber + 1}, streamed->work)
                                .published
                            == 1
                        && atlas.retainedBuilds == 4
                        && streamed->cache.residence().peakBytes <= streamed->quota->limit(),
                    "one replacement is published under the same geometry cap");
        }
    }

    if (scenario == StoppedRouteCase::refusals) {
        auto stale = departure;
        --stale.observation.version;
        require(refine(0, windowBytes, &stale).report().problem.issue == NavigationIssue::stale
                    && atlas.loads == loads,
                "an older stopped sample is refused before loading detail");
        auto wrongDestination = departure;
        wrongDestination.destination = {count - 1};
        require(refine(0, windowBytes, &wrongDestination).report().problem.issue
                    == NavigationIssue::invalidInput,
                "an unrelated destination cannot replace the confirmed suffix");
        auto invalidConnector = departure;
        invalidConnector.connector->duration = .125;
        require(refine(0, windowBytes, &invalidConnector).report().problem.movement
                        == MovementStatus::refused
                    && memory.live == 0,
                "a physically infeasible connector remains distinct from noPath");
        world.unavailableDeparture = departure.observation.state;
        require(refine(0, windowBytes, &departure).report().problem.movement
                        == MovementStatus::missingData
                    && memory.live == 0,
                "missing physical coverage retires the refused first window");
        world.unavailableDeparture.reset();
        topology.allClosed = true;
        ++topology.version.revision;
        require(select(departure.anchor) == SearchStatus::noPath && !outgoing->arrival(),
                "complete abstract exhaustion reports noPath after the confirmed prefix");
        topology.partial = true;
        ++topology.version.revision;
        require(select(departure.anchor) == SearchStatus::missingData && !outgoing->arrival(),
                "partial abstract exhaustion reports missingData after the same prefix");
        topology.partial = topology.allClosed = false;
        ++topology.version.revision;
        require(select(departure.anchor) == SearchStatus::found,
                "restore covered alternate suffix");

        TrackingResource windows;
        {
            auto partitioned = refine(0, windowBytes, &departure, &windows);
            require(partitioned.report().phase == NavigationPhase::planning
                        && partitioned.regionalResidentBytes() != 0
                        && windows.live == partitioned.regionalResidentBytes() && memory.live == 0,
                    "stopped refinement keeps its regional lease separate from search records");
            require(partitioned.advance(1).phase != NavigationPhase::failed && memory.live > 0
                        && windows.live == partitioned.regionalResidentBytes(),
                    "the first slice charges search records to the planning resource");
            ++topology.version.revision;
            require(partitioned.advance(1).problem.issue == NavigationIssue::stale
                        && !partitioned.takePlan() && partitioned.regionalResidentBytes() == 0
                        && windows.live == 0 && memory.live == 0,
                    "a changed topology retires the unpublished window and search together");
        }
        require(select(departure.anchor) == SearchStatus::found,
                "select the same destination in the current revision after invalidation");
        auto separatePlan = refine(0, windowBytes, &departure, &windows);
        require(separatePlan.advance(4096).phase == NavigationPhase::ready,
                "finish a stopped refinement with separate window storage");
        const auto bytes = separatePlan.regionalResidentBytes();
        auto taken = separatePlan.takePlan();
        require(taken && bytes > 0 && windows.live == bytes
                    && separatePlan.regionalResidentBytes() == 0,
                "transferring the plan moves its lease without duplicating it");
        taken.reset();
        require(windows.live == 0 && memory.live == 0,
                "retiring the transferred plan releases both allocations");
    }

    auto restart = prepare(0, windowBytes, &departure);
    const auto& guide = *restart->prepared();
    const auto& connector = guide.phases().front().candidate.request();
    require(
        connector.initial == departure.observation.state
            && (stationary ? connector.terminal == connector.initial
                           : connector.terminal != connector.initial
                                 && connector.terminal.position
                                        == origin(1) + anchor(domain, false, true).position)
            && guide.phases().back().candidate.request().duration
                   == (restored ? duration : duration - step)
            && !host.observed.owner && host.observed.version == departure.observation.version,
        "prepare the observed connector, exact anchor and alternate port without applying effects");
    host.region = guide.revision();
    host.permit.reset();
    require(!restart->execution({original.identity, original.revision + 1}) && restart->prepared(),
            "changing the old grant's revision cannot reuse its identity");
    std::optional<MovementExecution> incoming;
    require(restart->execution(incoming, replacement), "transfer the prepared restart once");
    restart.reset();
    outgoing.reset();

    if (scenario == StoppedRouteCase::refusals) {
        auto moved = host.observed;
        ++moved.version;
        moved.state.position.z += .125;
        const auto denied = incoming->propose(moved, step);
        require(!denied.command
                    && denied.update.report.problem.issue == ExecutionIssue::staleObservation
                    && !host.observed.owner,
                "first command rejects a body moved again after stopped preparation");
        require(memory.live == 0, "stale admission releases the unused regional guide and detail");
        return {};
    }
    std::size_t joint = 0;
    for (std::size_t index = 0; index + 2 < count; ++index) {
        stage(host, *incoming, index + 1);
        joint = std::max(joint, incoming->regionalResidentBytes());
        bool transferred = false;
        for (std::size_t tick = 0; !transferred && tick < 64; ++tick) {
            const auto command = move(host, *incoming);
            transferred =
                command.kind() == MovementCommandKind::transition && command.regionalContinuation();
            require(command.execution() == replacement && host.observed.owner == replacement,
                    "all resumed handoffs retain only the replacement authority");
        }
        require(transferred, "advance the resumed itinerary exactly one window");
    }
    for (std::size_t tick = 0; !incoming->arrival() && tick < 64; ++tick)
        move(host, *incoming);
    auto expected = anchor(domain, true, true);
    expected.position = expected.position + origin(count - 1);
    require(incoming->arrival() && incoming->arrival()->state == expected && !host.observed.owner
                && incoming->regionalResidentBytes() == 0,
            "resumed route physically reaches the unchanged distant destination");
    incoming.reset();
    require(memory.live == 0, "every physical window and preparation byte is returned");
    std::printf(
        "regional-stop domain=%s restored=%d edited=%d windows=%llu work=%llu recovery=%llu peak=%zu joint=%zu summary=%zu\n",
        domain == Domain::ground ? "ground" : "volume",
        restored,
        edited,
        static_cast<unsigned long long>(count),
        static_cast<unsigned long long>(work.used()),
        static_cast<unsigned long long>(work.used() - beforeRecovery),
        memory.peak,
        joint,
        summaryMemory.peak);
    MovingMetrics metrics;
    metrics.work = work.used();
    metrics.peak = memory.peak;
    metrics.jointResidence = joint;
    if (probe) {
        probe->resources(memory, summaryMemory, work.used(), joint);
        if (streamed) {
            probe->streamWork = streamed->work.used();
            probe->cachePeak = streamed->cache.residence().peakBytes;
            probe->cacheAllocations = streamed->upstream.allocations;
        }
    }
    return metrics;
}

// The physical owner can prove only the endpoint it received. Withhold the
// successor deliberately to demonstrate why the mission needs the route goal.
void localWindowCompletion(Domain domain) {
    TrackingResource resource;
    {
        InterleavedRoute route(domain, 0, 3, body, nullptr, resource);
        route.start();
        for (std::size_t tick = 0; tick < 3 * route.phaseCount && !route.execution->arrival();
             ++tick) {
            const auto command = route.propose();
            const auto receipt = route.host->apply(command);
            require(receipt.status == ExecutionReceiptStatus::applied,
                    "prefix command must be physically applied");
            route.execution->acknowledge(receipt);
        }
        const auto local = route.execution->arrival();
        auto endpoint = anchor(domain, false, true);
        endpoint.position = endpoint.position + origin(1);
        require(local && local->state == endpoint && !local->owner
                    && route.path[1].state != route.path.back().state
                    && route.execution->regionalResidentBytes() == 0,
                "local arrival is valid evidence for only the first of three legs");
    }
    require(!resource.live, "the diagnostic must release its entire window");
}

void regionalProbe(Domain domain,
                   std::string_view scenario,
                   rgn_tests::RegionalTrace* trace = nullptr) {
    constexpr std::size_t windows = 3;
    RegionalTiming timing;
    RegionalProbe probe;
    probe.trace = trace;
    const bool ready = scenario == "ready";
    if (ready) {
        MovingRouteSettings settings;
        settings.probe = &probe;
        settings.timing = &timing;
        movingRoute(domain, windows, RouteEnd::local, searchAlgorithms::aStar, false, settings);
    } else {
        require(scenario == "late" || scenario == "stale", "unknown regional scenario");
        const auto recovery =
            scenario == "late" ? StoppedRouteCase::restored : StoppedRouteCase::streamed;
        resumeStoppedRoute(domain, windows, recovery, 3, &probe);
    }
    require(probe.frontierTime > step && probe.firstCommand.count() > 0
                && probe.firstMotion >= probe.firstCommand && probe.preparation.count() > 0
                && probe.joint > 0 && probe.joint <= windowBytes && probe.routeWork > 0
                && probe.interruptions == (ready ? 0u : 1u) && probe.transfers == (ready ? 2u : 1u),
            "only a settled stop may replace the authority");
    probe.print(domain == Domain::ground ? "ground" : "volume", scenario, step);
}

enum class RouteCase {
    ready,
    late,
    missing,
    wrongPermit,
    wrongGoal,
    stale,
    revoked,
    cancel,
    reconcile,
    planningLimit,
    executionLimit,
    memoryLimit,
    movingDemand,
    throwingPermit,
    staleArrival,
    afterArrival,
    drift,
    displaced,
    driftOnObservation,
    oldPermit,
    edited,
    staleSuffix,
    unknownStop,
    refuseRestart,
    wrongOwner,
    staleRestart,
    cancelAfterStop,
    noRestartMemory,
    exhausted
};

struct RegionalRobotHost final : RobotHost {
    Domain domain;
    RouteCase scenario;
    std::uint64_t count;
    std::shared_ptr<PhysicalWorld> world;
    std::shared_ptr<Atlas> atlas;
    std::shared_ptr<AtlasTopology> topology;
    MovementState destination;
    MovingHost target;
    MissionActionTicket ticket{};
    std::optional<RobotRegionalDemand> demandToPublish;
    std::size_t resolutions{}, permits{}, requests{};
    static constexpr SourceRevision first{53, 1};
    SourceRevision owner{56, 1};
    std::size_t renewals{}, restartCalls{}, previousCommands{};

    RegionalRobotHost(Domain type, RouteCase mode, std::uint64_t windows)
        : domain(type), scenario(mode), count(windows),
          world(std::make_shared<PhysicalWorld>(type)), atlas(std::make_shared<Atlas>(type, true)),
          topology(std::make_shared<AtlasTopology>(*atlas, count)),
          destination(anchor(type, true, true)),
          target{*world, {body, worldRevision, 1, 0, anchor(type, false, true), {}}, first, {}} {
        target.observed.state.position = target.observed.state.position + origin(0);
        destination.position = destination.position + origin(count - 1);
        if (mode == RouteCase::wrongGoal)
            ++destination.hostState;
        if (mode == RouteCase::missing || mode == RouteCase::movingDemand)
            atlas->absent = firstRegion + count - 1;
    }

    ConditionReading read(PredicateId, const MissionObservationView&, WorkContext&) override {
        return {DecisionStatus::ready, ConditionTruth::trueValue};
    }

    RobotNavigationInput
    resolveNavigation(const MissionActionOrder& order, MovementBody actor, WorkContext&) override {
        require(order.input == MissionValue{std::int64_t(count)} && actor.value == body.value,
                "same typed global destination and body");
        ++resolutions;
        ticket = order.ticket;
        auto route = std::make_shared<RobotRegionalRoute>(
            RobotRegionalRoute{topology,
                               atlas,
                               {0},
                               {count},
                               {windowBytes, scenario == RouteCase::memoryLimit ? 0 : windowBytes},
                               2,
                               1,
                               step,
                               step,
                               1});
        return {DecisionStatus::ready,
                RobotNavigationRequest{world,
                                       {},
                                       target.observed,
                                       {target.observed.state, {}},
                                       {destination, {}},
                                       {first, topology->revision(), {64, 1}},
                                       owner.identity,
                                       {},
                                       std::move(route)}};
    }

    void requestRegion(const RobotRegionalDemand& demand, WorkContext&) override {
        require(demand.ticket == ticket && demand.body.value == body.value
                    && demand.world == worldRevision && demand.topology == topology->revision()
                    && demand.region == SourceRevision{firstRegion + count - 1, 1},
                "only the absent regional dependency may be requested");
        ++requests;
        if (scenario == RouteCase::movingDemand)
            require(target.observed.owner == owner && demand.priority.usefulTime > 0
                        && demand.priority.reason == RegionalDemandReason::prefetch,
                    "moving demand uses current speed");
        else
            require(!target.observed.owner && demand.priority.usefulTime == 0
                        && demand.priority.reason == RegionalDemandReason::brakingReserve,
                    "blocked departure is urgent");
        if (scenario == RouteCase::late)
            demandToPublish = demand;
        else if (scenario != RouteCase::missing)
            atlas->absent.reset();
    }

    bool permitRegional(const RobotRegionalHandoff& handoff,
                        RobotRegionalPermit& result,
                        WorkContext&) override {
        require(handoff.ticket == ticket && handoff.body == body.value
                    && handoff.world == world->revision() && handoff.execution == owner
                    && handoff.current == target.region
                    && bool(target.permit) == bool(handoff.renewal)
                    && handoff.topology == topology->revision()
                    && handoff.successor
                           == SourceRevision{first.identity, handoff.current.revision + 1},
                "only one exact successor is requested under this owner");
        result = {handoff, {57, ++permits}};
        if (handoff.renewal) {
            ++renewals;
            require(handoff.renewal->previous == target.permit->id
                        && handoff.renewal->observationVersion == target.observed.version
                        && handoff.renewal->time == target.observed.time
                        && handoff.frontier == target.observed.state
                        && target.brakingReserved == handoff.frontier,
                    "renewal covers the actual observed frontier");
            if (scenario == RouteCase::oldPermit)
                result.identity = target.permit->id;
        }
        if (scenario == RouteCase::throwingPermit)
            throw std::runtime_error("host permit failure");
        if (scenario == RouteCase::wrongPermit)
            ++result.handoff.ticket.attempt;
        if (scenario == RouteCase::stale)
            ++topology->version.revision;
        target.permit =
            PortPermit{result.identity, handoff.current, handoff.successor, handoff.frontier};
        return true;
    }

    bool restartRegional(const RobotRegionalRestartKey& key,
                         const MovementObservation& observed,
                         RobotRegionalRestart& result,
                         WorkContext&) override {
        ++restartCalls;
        require(key.ticket == ticket && key.previous == owner
                    && key.topology == topology->revision() && key.world == world->revision()
                    && key.observationVersion == target.observed.version
                    && key.destination.value == count
                    && key.firstWindow.revision > target.region.revision + 1 && !observed.owner
                    && observed.state == target.observed.state && observed.state.velocity == Vec3{}
                    && !target.brakingReserved,
                "re-anchor only after the actual stop and release");
        if (scenario == RouteCase::refuseRestart)
            return false;
        result = {key, {1}, NavigationStopConnector{atlas->movement, duration}, owner.identity + 1};
        if (scenario == RouteCase::wrongOwner)
            result.executionIdentity = owner.identity;
        if (scenario == RouteCase::staleRestart)
            ++result.key.ticket.attempt;
        previousCommands = target.probe->commands;
        owner = {result.executionIdentity, owner.revision + 1};
        target.permit.reset();
        target.region = key.firstWindow;
        return true;
    }
};

void robotRoute(Domain domain,
                RouteCase scenario,
                std::uint64_t count = 3,
                rgn_tests::RegionalTrace* trace = nullptr,
                std::size_t delayLoad = 0,
                bool timed = false) {
    RegionalProbe probe;
    probe.trace = trace;
    TrackingResource memory;
    WorkBudget grant(credits);
    WorkContext context{grant, memory};
    auto host = std::make_shared<RegionalRobotHost>(domain, scenario, count);
    std::optional<StreamedRouteFixture> streamed;
    if (scenario == RouteCase::late)
        streamed.emplace(host->atlas, true);
    host->target.probe = &probe;
    auto& target = host->target;
    RobotJourneyLimits limits{
        {{2, 1 << 16, 1 << 16, 0, 0}, 1 << 24, 1, 1 << 16, credits, credits, 4096},
        16384,
        32768,
        8192};
    if (delayLoad || timed) {
        host->atlas->delayLoad = delayLoad;
        limits.robot.maximumPlanningTimePerPoll = std::chrono::milliseconds{20};
    }
    bool delayed = false;
    if (scenario == RouteCase::planningLimit)
        limits.robot.planningCredits = 1;
    if (scenario == RouteCase::executionLimit)
        limits.robot.executionCredits = 0;
    {
        const bool recovery = scenario >= RouteCase::drift;
        const bool small = scenario == RouteCase::drift || scenario == RouteCase::driftOnObservation
                           || scenario == RouteCase::oldPermit;
        const NavigationRecoverySettings policy{RecoveryDeviationLimits{.125, 0},
                                                RecoveryContinuation::replan,
                                                RecoveryContinuation::replan};
        const auto config = fixtureConfiguration(NavigationRoutingDomains::groundAndVolume,
                                                 searchAlgorithms::aStar,
                                                 recovery ? std::optional{policy} : std::nullopt);
        auto opened = RobotBuilder(51, body)
                          .usingProfile({config, {}})
                          .regional(std::make_shared<SearchRegistry>())
                          .host(host)
                          .navigateTo(std::int64_t(count), limits, context);
        require(opened.journey.has_value(), "open the native regional journey");
        auto& journey = *opened.journey;
        bool lost = false;
        std::size_t peakResident{};
        for (std::size_t tick = 0; tick < 256 && !journey.finished(); ++tick) {
            const auto update = journey.tick({}, target.observed, step, context);
            if (delayLoad && !delayed && host->atlas->loads >= delayLoad) {
                delayed = true;
                const auto state = journey.navigation();
                require(state && state->frame && state->frame->overran()
                            && state->frame->stop == NavigationFrameStop::timeLimit
                            && state->frame->steps == 0 && !update.command && !host->permits
                            && state->frame->preparation.credits
                            && !state->frame->validation.credits
                            && state->frame->workUsed == state->regional->planningWork,
                        "late acquisition consumes the poll before local search or transfer");
            }
            if (host->demandToPublish) {
                const auto& demand = *host->demandToPublish;
                const std::array corridor{host->atlas->detailKey(demand.region)};
                const std::array frame{demand.priority.observe(corridor)};
                auto& io = *streamed;
                require(!update.command
                            && io.stream.advance(frame, {1, 0, 3}, io.work).submitted == 1
                            && io.executor.queued.front()->key() == corridor.front(),
                        "the exact missing key reaches the shared stream before departure");
                io.executor.finish(0);
                require(io.stream.advance(frame, {0, 1, 4}, io.work).published == 1
                            && host->atlas->retainedBuilds == 3
                            && io.cache.residence().peakBytes <= io.quota->limit(),
                        "publish one late detail under the original cache quota");
                host->demandToPublish.reset();
            }
            if (const auto state = journey.navigation(); state && host->resolutions) {
                require(state->ticket == host->ticket, "window changes retain the action ticket");
                if (state->regional) {
                    peakResident = std::max(peakResident, state->regional->residentBytes);
                    require(peakResident <= windowBytes
                                && state->regional->planningWork <= limits.robot.planningCredits
                                && state->regional->executionWork <= limits.robot.executionCredits,
                            "each grant and the aggregate regional cap remain independent");
                }
            }
            if (!update.command)
                continue;
            const auto& command = *update.command;
            require(command.execution() == host->owner
                        && command.sequence() == probe.commands + 1 - host->previousCommands
                        && !journey.arrival(),
                    "commands stay ordered under one physical execution");
            if (scenario == RouteCase::staleSuffix && host->restartCalls
                && command.kind() == MovementCommandKind::advance && command.regionalContinuation())
                require(command.candidate().request().duration == duration - step,
                        "the repaired suffix physically traverses the alternate port");
            auto receipt = target.apply(command);
            if (recovery && command.kind() == MovementCommandKind::advance
                && command.regionalContinuation()
                && (target.region == host->first || scenario == RouteCase::exhausted)) {
                if (scenario == RouteCase::staleSuffix) {
                    host->topology->preferredClosed = true;
                    ++host->topology->version.revision;
                } else {
                    target.observed.state.position.z += small ? .125 : .25;
                    target.reserveBrake(target.observed.state);
                    if (scenario == RouteCase::driftOnObservation)
                        ++target.observed.version;
                    else
                        receipt.observation = target.observed;
                }
            }
            if (command.kind() == MovementCommandKind::interrupt
                && scenario == RouteCase::unknownStop) {
                const ExecutionReceipt unknown{
                    receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown};
                require(journey.receiveMovement(unknown, grant).update->event
                                == ExecutionEvent::awaitingReceipt
                            && !journey.tick({}, target.observed, step, context).command
                            && !journey.stopped() && !host->restartCalls
                            && journey.pendingMovement(),
                        "unknown stop retains the original grant and cannot trigger a restart");
            }
            if (command.kind() == MovementCommandKind::transition && command.regionalContinuation()
                && scenario == RouteCase::reconcile && !lost) {
                lost = true;
                auto foreign = receipt;
                ++foreign.execution.revision;
                require(journey.receiveMovement(foreign, grant).status
                            == DecisionStatus::invalidInput,
                        "foreign receipt does not own the handoff");
                const ExecutionReceipt unknown{
                    receipt.execution, receipt.sequence, ExecutionReceiptStatus::unknown, {}, {}};
                require(journey.receiveMovement(unknown, grant).update->event
                                == ExecutionEvent::awaitingReceipt
                            && !journey.tick({}, target.observed, step, context).command
                            && journey.pendingMovement() && !journey.arrival(),
                        "no replay while outcome unknown");
            }
            if (command.final() && scenario == RouteCase::staleArrival)
                ++host->topology->version.revision;
            require(journey.receiveMovement(receipt, grant).status == DecisionStatus::ready,
                    "acknowledge the actual command exactly once");
            if (command.kind() == MovementCommandKind::interrupt && recovery) {
                require(journey.stopped() && !journey.pendingMovement()
                            && journey.navigation()->regional->residentBytes == 0,
                        "stop retires all regional windows");
                if (scenario == RouteCase::cancelAfterStop)
                    journey.cancel();
                if (scenario == RouteCase::noRestartMemory)
                    memory.refuse = true;
                if (scenario == RouteCase::edited) {
                    host->world->blockedPort = true;
                    ++host->world->version.revision;
                    hold(target.observed, *host->world);
                    target.observed.source = host->world->revision();
                }
            }
            if (command.final() && scenario == RouteCase::afterArrival)
                ++host->topology->version.revision;
            if (target.brakingReserved) {
                require(!journey.arrival() && !journey.finished(),
                        "a moving port cannot finish the mission");
                if (scenario == RouteCase::cancel)
                    journey.cancel();
                if (scenario == RouteCase::revoked)
                    target.permit->available = false;
            }
        }
        require(journey.finished() && !target.observed.owner && !journey.pendingMovement()
                    && host->resolutions == 1,
                "one action settles without an outstanding physical grant");
        if (recovery) {
            auto progress = journey.navigation()->regional.value();
            const bool refused =
                scenario == RouteCase::oldPermit || scenario == RouteCase::refuseRestart
                || scenario == RouteCase::wrongOwner || scenario == RouteCase::staleRestart
                || scenario == RouteCase::cancelAfterStop || scenario == RouteCase::noRestartMemory
                || scenario == RouteCase::exhausted;
            require(host->renewals == std::size_t(small)
                        && host->restartCalls
                               == std::size_t(!small && scenario != RouteCase::cancelAfterStop)
                        && progress.residentBytes == 0
                        && progress.confirmedTransfers == probe.transfers,
                    "bounded recovery decisions and exact transfer counts");
            if (refused) {
                require(journey.stopped() && !journey.arrival()
                            && probe.interruptions == (scenario == RouteCase::exhausted ? 2u : 1u)
                            && journey.phase()
                                   == (scenario == RouteCase::cancelAfterStop
                                           ? RobotJourneyPhase::cancelled
                                           : RobotJourneyPhase::failed),
                        "permission, cancellation or retry limit prevents further execution");
            } else {
                require(journey.arrival() && journey.arrival()->state == host->destination
                            && journey.phase() == RobotJourneyPhase::arrived && !journey.stopped()
                            && progress.restarts == std::size_t(!small)
                            && probe.interruptions == progress.restarts
                            && probe.transfers + progress.restarts == count - 1,
                        "recovery retains the physical destination and mission ticket");
            }
            std::printf(
                "robot-recovery %s %s %lld %lld %lld %zu %zu %zu %zu %zu %llu %llu %zu %d\n",
                domain == Domain::ground ? "ground" : "volume",
                scenario == RouteCase::drift ? "small" : "large",
                static_cast<long long>(probe.firstCommand.count()),
                static_cast<long long>(probe.firstMotion.count()),
                static_cast<long long>(probe.elapsed().count()),
                probe.commands,
                probe.transfers,
                probe.interruptions,
                memory.peak,
                memory.allocations,
                static_cast<unsigned long long>(progress.planningWork),
                static_cast<unsigned long long>(progress.executionWork),
                peakResident,
                journey.arrival().has_value());
        } else if (scenario == RouteCase::ready || scenario == RouteCase::late
                   || scenario == RouteCase::reconcile || scenario == RouteCase::movingDemand
                   || scenario == RouteCase::afterArrival) {
            require(journey.phase() == RobotJourneyPhase::arrived && journey.arrival()
                        && journey.arrival()->state == host->destination
                        && target.observed.state == host->destination
                        && probe.transfers == count - 1 && probe.interruptions == 0
                        && host->permits == count - 1 && lost == (scenario == RouteCase::reconcile)
                        && host->requests
                               == std::size_t(scenario == RouteCase::late
                                              || scenario == RouteCase::movingDemand),
                    "arrival needs the actual global destination and each confirmed transfer");
            const auto progress = journey.navigation()->regional;
            require(progress && progress->confirmedTransfers == count - 1
                        && progress->residentBytes == 0 && progress->executionWork > 0
                        && progress->planningWork > 0 && peakResident > 0,
                    "retain the final counters after retiring the windows");
        } else if (scenario == RouteCase::staleArrival) {
            require(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                        && journey.problem().issue == NavigationIssue::stale,
                    "a superseded route at receipt cannot prove arrival");
        } else if (scenario == RouteCase::cancel || scenario == RouteCase::revoked) {
            require(journey.stopped() && !journey.arrival() && probe.interruptions == 1
                        && journey.phase()
                               == (scenario == RouteCase::cancel ? RobotJourneyPhase::cancelled
                                                                 : RobotJourneyPhase::failed),
                    "only an applied stop releases the original authority");
        } else {
            require(journey.phase() == RobotJourneyPhase::failed && !journey.arrival()
                        && !probe.commands,
                    "failed preparation or admission must have no physical effect");
            const auto final = journey.navigation();
            require(!final || !final->regional || final->regional->residentBytes == 0,
                    "settled refusals report no live regional windows");
            if (scenario == RouteCase::missing)
                require(host->requests == 2 && journey.problem().source == Status::missingData,
                        "unchanged missing dependency has bounded retries and a reason");
            if (scenario == RouteCase::throwingPermit)
                require(host->permits == 1
                            && journey.problem().issue == NavigationIssue::callbackFailure,
                        "throwing permit service cannot be retried implicitly");
            if (scenario == RouteCase::planningLimit)
                require(journey.problem().issue == NavigationIssue::workLimit,
                        "planning grant identified");
            if (scenario == RouteCase::executionLimit)
                require(journey.problem().movement == MovementStatus::workLimit
                            && host->permits == 1,
                        "actual transfer consumes execution credits only after preparation");
            if (scenario == RouteCase::memoryLimit)
                require(journey.problem().source == Status::memoryLimit, "detail quota identified");
        }
        if (scenario == RouteCase::ready) {
            const auto progress = journey.navigation()->regional;
            if (delayLoad)
                require(delayed && host->atlas->loads == 2 * count - 1,
                        "resume the delayed lease without an additional load");
            std::printf("robot-region %s %llu %lld %lld %lld %zu %zu %zu %zu %llu %llu %llu %zu\n",
                        domain == Domain::ground ? "ground" : "volume",
                        static_cast<unsigned long long>(count),
                        static_cast<long long>(probe.firstCommand.count()),
                        static_cast<long long>(probe.firstMotion.count()),
                        static_cast<long long>(probe.elapsed().count()),
                        probe.commands,
                        probe.transfers,
                        memory.peak,
                        memory.allocations,
                        static_cast<unsigned long long>(grant.used()),
                        static_cast<unsigned long long>(progress->planningWork),
                        static_cast<unsigned long long>(progress->executionWork),
                        peakResident);
        }
    }
    require(!memory.live, "journey releases the route, both windows, and mission state");
}

void moving(Domain domain) {
    const auto shortRoute = movingRoute(domain, 4), longRoute = movingRoute(domain, 12);
    require(shortRoute.peak == longRoute.peak
                && shortRoute.jointResidence == longRoute.jointResidence
                && longRoute.phases == 3 * shortRoute.phases,
            "two native windows bound the PMR peak independently of route length");
}

void localArrival(Domain domain) {
    movingRoute(domain, 1, RouteEnd::local);
    movingRoute(domain, 3, RouteEnd::local);
}

void routedArrival(Domain domain, std::string_view strategy) {
    const auto shortRoute = movingRoute(domain, 4, RouteEnd::local, strategy);
    const auto longRoute = movingRoute(domain, 12, RouteEnd::local, strategy);
    require(shortRoute.peak == longRoute.peak
                && shortRoute.jointResidence == longRoute.jointResidence && shortRoute.pathBytes > 0
                && shortRoute.pathBytes < longRoute.pathBytes
                && longRoute.summaryPeak >= longRoute.pathBytes,
            "physical detail stays bounded while compact route storage follows the path length");
}

constexpr MovingRouteSettings scaleSettings{120'000'000, {256, 512, windowBytes}};

MovingMetrics scaledRun(Domain domain, std::uint64_t count, RegionalTiming* timing = nullptr) {
    const bool ground = domain == Domain::ground;
    const auto strategy = ground ? searchAlgorithms::aStar : searchAlgorithms::dijkstra;
    auto settings = scaleSettings;
    settings.timing = timing;
    const auto result = movingRoute(domain, count, RouteEnd::local, strategy, false, settings);
    // Absolute ceilings complement the invariant peak across route lengths.
    // The abstract summary, live windows and aggregate physical PMR are distinct.
    require(result.work <= (ground ? 100'000'000U : 4'500'000U),
            "regional reference exceeded its cumulative work ceiling");
    require(result.summaryPeak <= 18'500 && result.pathBytes <= 4'600,
            "regional reference exceeded its summary or retained path ceiling");
    require(result.peak <= (ground ? 104'000U : 13'500U)
                && result.jointResidence <= (ground ? 54'000U : 2'600U),
            "regional reference exceeded its physical peak or live window ceiling");
    return result;
}

void scaledRoute(Domain domain) {
    const auto baseline = scaledRun(domain, 12);
    for (const auto count : {32, 128}) {
        const auto longer = scaledRun(domain, count);
        require(
            longer.peak == baseline.peak && longer.jointResidence == baseline.jointResidence
                && longer.pathBytes == (count + 1) * sizeof(SearchPathStep)
                && longer.selection > baseline.selection && longer.load > baseline.load
                && longer.preparation > baseline.preparation
                && longer.execution > baseline.execution && longer.replan == 0,
            "longer route grows the work and compact path, with the same physical window bound");
    }
}

void farPrecision() {
    // Binary32 cannot preserve all the local units at this world magnitude.
    constexpr Vec3 remote{0x1p26, -0x1p25, 0x1p24};
    constexpr MovingRouteSettings settings{credits, {64, 128, windowBytes}, remote, 1e-7};
    for (const auto domain : {Domain::ground, Domain::volume})
        movingRoute(domain, 4, RouteEnd::local, searchAlgorithms::aStar, false, settings);
}

void farRefused() {
    // A binary64 ULP here exceeds the local anchor height in either domain.
    constexpr Vec3 remote{atlasOrigin.x, 0x1p55, atlasOrigin.z};
    for (const auto domain : {Domain::ground, Domain::volume}) {
        Atlas atlas(domain, true, remote, 1e-7);
        TrackingResource memory;
        WorkBudget work(credits);
        const auto built =
            RegionalMovementWindow::build(atlas, atlas.request(0), windowBytes, work, memory);
        require(built.status == Status::numericRange && !built.window && atlas.loads == 2
                    && built.statistics.residentBytes == 0 && memory.live == 0,
                "loss of anchor height refuses the translated window and releases both leases");
    }
}

void distantUnavailable() {
    constexpr MovingRouteSettings settings{.maximumWork = scaleSettings.maximumWork,
                                           .search = scaleSettings.search,
                                           .unavailableAfter = 31};
    for (const auto domain : {Domain::ground, Domain::volume})
        movingRoute(domain, 128, RouteEnd::local, searchAlgorithms::aStar, false, settings);
}

void routeSelection() {
    Atlas atlas(Domain::ground, true);
    AtlasTopology topology(atlas, 3);
    TrackingResource memory;
    WorkBudget work(credits);
    const SearchLimits limits{64, 128, windowBytes};
    std::pmr::vector<SearchPathStep> path(&memory);
    for (const auto strategy : {searchAlgorithms::aStar, searchAlgorithms::dijkstra}) {
        const auto report = selectRoute(topology, {0}, strategy, limits, work, memory, path);
        require(report.status == SearchStatus::found && report.cost == 4 && path.size() == 4
                    && path[1].action == AtlasTopology::preferred
                    && path[2].action == AtlasTopology::preferred
                    && path[3].action == AtlasTopology::local,
                "both strategies choose the least abstract cost among directed parallel ports");
    }
    const auto before =
        selectRoute(topology, {0}, searchAlgorithms::aStar, limits, work, memory, path);
    ++topology.version.revision;
    topology.preferredClosed = true;
    const auto stale =
        resolveRegionalStep(topology, before, path, 0, body, {53, 1}, 0, work, memory);
    require(stale.status == Status::stale && !stale.request && topology.anchorCalls == 0,
            "a copied route cannot resolve against a newer topology snapshot");
    const auto after =
        selectRoute(topology, {0}, searchAlgorithms::dijkstra, limits, work, memory, path);
    require(after.status == SearchStatus::found && after.cost == 8
                && path[1].action == AtlasTopology::alternate,
            "a fresh query selects the alternate port when the preferred one is closed");
    const auto selected =
        resolveRegionalStep(topology, after, path, 0, body, {53, 1}, 0, work, memory);
    require(selected.status == Status::ready && selected.request && selected.request->port
                && selected.request->port->duration == duration - step
                && selected.request->initial == RegionalMovementAnchor{{firstRegion, 1}, entryId}
                && selected.request->terminal
                       == RegionalMovementAnchor{{firstRegion + 1, 1}, entryId},
            "alternate action resolves its own duration and preserves both directed anchors");
    {
        PhysicalWorld world(atlas.domain);
        auto loaded =
            RegionalMovementWindow::build(atlas, *selected.request, windowBytes, work, memory);
        require(loaded.status == Status::ready && loaded.window, "load the selected alternate");
        auto built = plan(std::move(*loaded.window), world, work, memory);
        require(built.plan && built.plan->advance(4096).phase == NavigationPhase::ready
                    && built.plan->prepared()->phases().back().candidate.request().duration
                           == duration - step,
                "the native builder certifies the alternate's distinct physical port");
    }
    const auto previousLoads = atlas.loads;
    const auto already =
        selectRoute(topology, {3}, searchAlgorithms::aStar, limits, work, memory, path);
    const auto local =
        resolveRegionalStep(topology, already, path, 0, body, {53, 2}, 0, work, memory);
    require(already.pathSize == 1 && local.status == Status::ready && local.request
                && !local.request->port && local.request->initial == local.request->terminal
                && local.request->initial.local == exitId && atlas.loads == previousLoads,
            "singleton routes resolve a local arrival without any geometry acquisition");
}

void routeSearchOwner() {
    Atlas atlas(Domain::volume, true);
    AtlasTopology topology(atlas, 2);
    AtlasTopology selected(atlas, 2);
    selected.version = {59, 1};
    SearchRegistry registry;
    TrackingResource memory;
    WorkBudget work(credits);
    const SearchLimits limits{64, 128, windowBytes};
    constexpr auto pathBytes = 3 * sizeof(SearchPathStep);
    {
        RegionalRouteSearch route(topology, pathBytes, memory);
        require(!route.report() && route.cachePath() == SearchCopyStatus::notReady,
                "an unopened route publishes no guide");
        require(route.start(registry, searchAlgorithms::aStar, selected, {0}, work, limits)
                    == SearchCreationStatus::ready,
                "start one selected source under the cumulative grant");
        route.advance(64);
        require(route.report()->status == SearchStatus::found && route.report()->pathSize == 3,
                "route retains the selected query and its complete result");
        const auto before = work.used();
        const auto searchBytes = memory.live;
        require(route.cachePath() == SearchCopyStatus::copied && route.path().size() == 3
                    && work.used() == before + 3 && memory.live == searchBytes + pathBytes,
                "the exact path cap pays for one materialization");
        const auto cached = route.path().data();
        const auto allocations = memory.allocations;
        require(route.cachePath() == SearchCopyStatus::copied && route.path().data() == cached
                    && work.used() == before + 3 && memory.allocations == allocations,
                "a second read shares the same allocation and copy credits");
        ++topology.version.revision;
        require(route.report()->status == SearchStatus::stale && route.report()->pathSize == 0
                    && route.cachePath() == SearchCopyStatus::stale,
                "the base topology can stale a selected revision which itself did not change");
        route.invalidatePath();
        require(route.path().empty() && memory.live == searchBytes,
                "invalidation releases only the materialized path");
        const auto beforeRestart = work.used();
        require(route.start(registry, searchAlgorithms::aStar, selected, {1}, work, limits)
                    == SearchCreationStatus::ready,
                "explicit restart adopts the published revision");
        route.advance(64);
        require(route.topologyRevision() == topology.version && route.report()->pathSize == 2
                    && work.used() > beforeRestart,
                "restart uses the original grant and starts from the requested state");
    }
    require(memory.live == 0, "closing the owner releases search and guide storage");
    {
        RegionalRouteSearch route(topology, pathBytes - 1, memory);
        require(route.start(registry, searchAlgorithms::aStar, selected, {0}, work, limits)
                    == SearchCreationStatus::ready,
                "the guide cap is separate from the search cap");
        route.advance(64);
        const auto before = work.used();
        require(route.cachePath() == SearchCopyStatus::bufferTooSmall && route.path().empty()
                    && work.used() == before,
                "one byte short refuses the path without charging or publishing a partial copy");
    }
}

void routeRefusals() {
    Atlas atlas(Domain::volume, true);
    AtlasTopology topology(atlas, 2);
    TrackingResource memory;
    WorkBudget work(credits);
    const SearchLimits limits{64, 128, windowBytes};
    std::pmr::vector<SearchPathStep> path(&memory);
    topology.allClosed = true;
    require(selectRoute(topology, {0}, searchAlgorithms::aStar, limits, work, memory, path).status
                == SearchStatus::noPath,
            "known closed topology has no abstract path");
    topology.partial = true;
    ++topology.version.revision;
    require(selectRoute(topology, {0}, searchAlgorithms::aStar, limits, work, memory, path).status
                == SearchStatus::missingData,
            "partial topology exhaustion cannot establish a closure");
    topology.allClosed = false;
    ++topology.version.revision;
    const auto report =
        selectRoute(topology, {0}, searchAlgorithms::aStar, limits, work, memory, path);
    require(report.status == SearchStatus::found, "a known path is valid even in a partial graph");
    const auto resident = memory.live;
    const auto resolve = [&](std::size_t index, std::size_t scratch, WorkBudget& grant) {
        return resolveRegionalStep(
            topology, report, path, index, body, {53, 1}, scratch, grant, memory);
    };
    WorkBudget limited(1);
    require(resolve(0, 0, limited).status == Status::workLimit && topology.linkCalls == 0,
            "insufficient credits stop before consulting the port");
    require(resolve(path.size(), 0, work).status == Status::invalid,
            "invalid output index cannot resolve a window");
    for (const auto& [fault, expected] : {std::pair{LookupFault::unavailable, Status::missingData},
                                          std::pair{LookupFault::missingPort, Status::invalid},
                                          std::pair{LookupFault::invalidDuration, Status::invalid},
                                          std::pair{LookupFault::scratch, Status::memoryLimit},
                                          std::pair{LookupFault::changedRevision, Status::stale}}) {
        topology.fault = fault;
        if (fault == LookupFault::scratch) {
            require(resolve(0, 4096, work).status == Status::ready && memory.live == resident,
                    "temporary callback allocations are reclaimed after successful resolution");
        }
        const auto refused = resolve(0, 0, work);
        require(refused.status == expected && !refused.request && memory.live == resident,
                "preserve the refusal status and publish no partial request");
    }
    require(atlas.loads == 0, "summary refusals never acquire native geometry");

    PhysicalWorld world(atlas.domain, true);
    const auto config =
        fixtureConfiguration(NavigationRoutingDomains::groundAndVolume, "host.absent-regional");
    const SearchRegistry registry;
    RegionalMovementStatistics statistics;
    const auto before = work.used();
    auto rejected =
        NavigationBuilder()
            .body(world.actor, world)
            .configuration(config)
            .search(registry)
            .buildRegional(atlas, atlas.request(0), windowBytes, work, memory, statistics);
    require(!rejected.plan && rejected.problem.issue == NavigationIssue::strategy
                && rejected.problem.strategy == SearchCreationStatus::unknownStrategy
                && atlas.loads == 0 && work.used() == before && memory.live == resident,
            "unknown physical strategy refuses before acquiring a region");
}

void repairRefusals() {
    Atlas atlas(Domain::volume, true);
    AtlasTopology topology(atlas, 2);
    PhysicalWorld world(atlas.domain, true);
    const auto config = fixtureConfiguration();
    SearchRegistry registry;
    const auto builder =
        NavigationBuilder().body(body, world).configuration(config).search(registry);
    TrackingResource memory;
    WorkBudget work(credits);
    std::array<RegionalRouteEdge, 2> exclusions;
    RegionalRouteRepair repair(topology, world, body, config, {60, 1}, exclusions, work);
    std::pmr::vector<SearchPathStep> path(&memory);
    const auto select = [&] {
        return selectRoute(
            repair, {0}, searchAlgorithms::aStar, {64, 128, windowBytes}, work, memory, path);
    };
    auto route = select();
    require(route.status == SearchStatus::found, "abstract route starts with both ports open");
    const auto refine = [&](SourceRevision revision, std::size_t loadCap) {
        return builder.refineRegional(
            repair, route, path, 0, atlas, revision, {windowBytes, loadCap}, memory);
    };
    topology.fault = LookupFault::unavailable;
    const auto missingPort = refine({53, 1}, windowBytes);
    require(missingPort.report().problem.source == Status::missingData
                && !missingPort.missingRegion() && atlas.loads == 0,
            "the unavailable abstract port supplies no provider request");
    topology.fault = LookupFault::none;
    atlas.absent = firstRegion;
    const auto missingFirst = refine({53, 2}, windowBytes);
    require(missingFirst.report().problem.source == Status::missingData
                && missingFirst.missingRegion() == SourceRevision{firstRegion, 1}
                && atlas.loads == 0,
            "report the first requested revision before consulting the next region");
    atlas.absent = firstRegion + 1;
    const auto missing = refine({53, 3}, windowBytes);
    require(missing.report().problem.source == Status::missingData
                && missing.missingRegion() == SourceRevision{firstRegion + 1, 1} && atlas.loads == 1
                && repair.exclude(missing) == Status::invalid
                && repair.revision() == route.revision,
            "missing detail cannot produce an exclusion");
    atlas.absent.reset();
    const auto limited = refine({53, 4}, 512);
    require(limited.report().problem.source == Status::memoryLimit && !limited.missingRegion()
                && repair.exclude(limited) == Status::invalid
                && repair.revision() == route.revision,
            "a byte refusal leaves both ports open");
    for (std::uint64_t index = 0; index < exclusions.size(); ++index) {
        require(path[1].action
                    == (index == 0 ? AtlasTopology::preferred : AtlasTopology::alternate),
                "only the specific failed action has been excluded");
        auto blocked = refine({53, index + 5}, windowBytes);
        require(repair.exclude(blocked) == Status::invalid,
                "a plan in progress is not exclusion evidence");
        require(blocked.advance(4096).search.status == SearchStatus::noPath
                    && repair.exclude(blocked) == Status::ready,
                "complete local exhaustion excludes the selected physically closed port");
        route = select();
    }
    require(route.status == SearchStatus::noPath && topology.revision() == SourceRevision{58, 1},
            "only the query-local graph is exhausted once both parallel ports are proved closed");
    require(memory.live == path.capacity() * sizeof(SearchPathStep),
            "failed refinements keep no native detail resident");
}

void repairRevisions() {
    Atlas atlas(Domain::ground, true);
    AtlasTopology topology(atlas, 2);
    PhysicalWorld world(atlas.domain);
    const auto config = fixtureConfiguration();
    SearchRegistry registry;
    const auto builder =
        NavigationBuilder().body(body, world).configuration(config).search(registry);
    TrackingResource memory;
    WorkBudget work(credits), unrelated(credits);
    RegionalRouteRepair repair(topology, world, body, config, {60, 1}, {}, work);
    std::pmr::vector<SearchPathStep> path(&memory);
    constexpr SearchLimits limits{64, 128, windowBytes};
    const auto route =
        selectRoute(repair, {0}, searchAlgorithms::aStar, limits, work, memory, path);
    WorkContext wrongGrant{unrelated, memory};
    require(repair.evaluate({0}, wrongGrant).status == Status::invalid,
            "the repair view cannot renew its cumulative grant");
    auto ready = builder.refineRegional(
        repair, route, path, 0, atlas, {53, 1}, {windowBytes, windowBytes}, memory);
    require(ready.lookupWork() == 3 && ready.advance(4096).phase == NavigationPhase::ready
                && !ready.missingRegion() && repair.exclude(ready) == Status::invalid,
            "two anchors and one link are charged separately from preparation");
    ++world.version.revision;
    require(!ready.takePlan() && ready.advanceFrame({0, {}}).stop == NavigationFrameStop::settled
                && ready.report().problem.source == Status::stale
                && repair.revision() == SourceRevision{},
            "physical revision invalidates the proof and the untransferred plan");
    require(memory.live == path.capacity() * sizeof(SearchPathStep),
            "stale refinement releases its untransferred detail");

    world.blockedPort = true;
    ++world.version.revision;
    RegionalRouteRepair full(topology, world, body, config, {61, 1}, {}, work);
    const auto retry = selectRoute(full, {0}, searchAlgorithms::aStar, limits, work, memory, path);
    auto blocked = builder.refineRegional(
        full, retry, path, 0, atlas, {53, 2}, {windowBytes, windowBytes}, memory);
    require(blocked.advance(4096).search.status == SearchStatus::noPath
                && full.exclude(blocked) == Status::memoryLimit
                && full.revision() == retry.revision,
            "a full exclusion allowance cannot silently alter the query");
    ++topology.version.revision;
    require(full.exclude(blocked) == Status::stale,
            "an old complete refusal cannot exclude an arc in a new topology");
}

void availabilityRefusals() {
    Atlas atlas(Domain::volume, true);
    AtlasTopology topology(atlas, 2);
    PhysicalWorld world(atlas.domain, true);
    const auto config = fixtureConfiguration();
    SearchRegistry registry;
    const auto builder =
        NavigationBuilder().body(body, world).configuration(config).search(registry);
    TrackingResource memory;
    WorkBudget work(credits), noRefreshWork(0);
    std::array<RegionalRouteEdge, 1> exclusions;
    RegionalRouteRepair repair(topology, world, body, config, {60, 1}, exclusions, work);
    RegionalRouteRepair limited(topology, world, body, config, {61, 1}, {}, noRefreshWork);
    RegionalRouteRepair saturated(
        topology, world, body, config, {62, std::numeric_limits<std::uint64_t>::max()}, {}, work);
    std::pmr::vector<SearchPathStep> path(&memory);
    const auto select = [&] {
        return selectRoute(
            repair, {0}, searchAlgorithms::aStar, {64, 128, windowBytes}, work, memory, path);
    };
    const auto oldRoute = select();
    auto blocked = builder.refineRegional(
        repair, oldRoute, path, 0, atlas, {53, 1}, {windowBytes, windowBytes}, memory);
    require(blocked.advance(4096).search.status == SearchStatus::noPath
                && repair.exclude(blocked) == Status::ready
                && select().status == SearchStatus::found
                && path[1].action == AtlasTopology::alternate,
            "an exclusion is effective only inside its known topology");
    const auto beforeRefresh = work.used();
    ++topology.version.revision;
    require(limited.refreshTopology(topology.revision()) == Status::workLimit
                && limited.revision() == SourceRevision{} && noRefreshWork.used() == 0
                && saturated.refreshTopology(topology.revision()) == Status::numericRange
                && saturated.revision() == SourceRevision{} && work.used() == beforeRefresh,
            "quota and identity saturation publish no new view");
    auto foreign = topology.revision();
    ++foreign.identity;
    require(repair.refreshTopology(foreign) == Status::stale && work.used() == beforeRefresh,
            "a different source identity cannot reopen this route");
    require(repair.refreshTopology(topology.revision()) == Status::ready
                && repair.exclude(blocked) == Status::stale && !blocked.takePlan()
                && work.used() == beforeRefresh + 1,
            "a new snapshot does not inherit the old refinement or exclusion");
    const auto current = select();
    require(current.status == SearchStatus::found && path[1].action == AtlasTopology::preferred
                && current.revision.identity == oldRoute.revision.identity
                && current.revision.revision > oldRoute.revision.revision,
            "refresh restores evaluation of the preferred arc under a fresh query revision");
    const auto loadCap = builder.refineRegional(
        repair, current, path, 0, atlas, {53, 2}, {windowBytes, 512}, memory);
    require(loadCap.report().problem.source == Status::memoryLimit && loadCap.lookupWork() == 3,
            "a loading refusal preserves the lookup already charged to the new route");
    ++world.version.revision;
    ++topology.version.revision;
    const auto beforeWorldRefusal = work.used();
    require(repair.refreshTopology(topology.revision()) == Status::stale
                && repair.revision() == SourceRevision{} && work.used() == beforeWorldRefusal,
            "new detail cannot refresh a view whose physical coverage revision changed");
}

void localRefusals() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        Atlas atlas(domain);
        WorkBudget work(credits);
        TrackingResource memory;
        auto conflicting = atlas.localRequest(0);
        ++conflicting.terminal.region.revision;
        auto fakePort = atlas.localRequest(0);
        fakePort.port = atlas.request(0).port;
        for (const auto& request : {conflicting, fakePort}) {
            const auto result =
                RegionalMovementWindow::build(atlas, request, windowBytes, work, memory);
            require(
                result.status == Status::invalid && !result.window && atlas.loads == 0
                    && memory.live == 0,
                "one local source cannot join incompatible revisions or declare an external port");
        }
        const auto request = atlas.localRequest(0);
        atlas.absent = request.initial.region.identity;
        auto missing = RegionalMovementWindow::build(atlas, request, windowBytes, work, memory);
        require(missing.status == Status::missingData && !missing.window && memory.live == 0,
                "unloaded local detail is distinct from no path");
        atlas.absent.reset();
        auto loaded = RegionalMovementWindow::build(atlas, request, windowBytes, work, memory);
        require(loaded.status == Status::ready && loaded.window && atlas.loads == 1
                    && loaded.window->endpoints().initial == entryId
                    && loaded.window->endpoints().terminal == exitId,
                "one region exposes both local anchors in the first slot");
        WorkContext context{work, memory};
        auto& source = loaded.window->source();
        const auto other = *JoinedMovementSource::stateId(MovementSourceSlot::second, entryId);
        require(source.state(other, context).status == Status::invalid
                    && source.describe({other.value}, context).status == Status::invalid,
                "absent second slot never aliases a local state or action");
        loaded.window.reset();
        require(memory.live == 0, "the local lease is returned once");
    }
}

void localObservation() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        Atlas atlas(domain);
        PhysicalWorld world(domain);
        WorkBudget work(credits);
        TrackingResource memory;
        auto request = atlas.localRequest(0);
        request.terminal = request.initial;
        for (const bool exact : {false, true}) {
            auto loaded = RegionalMovementWindow::build(atlas, request, windowBytes, work, memory);
            require(loaded.status == Status::ready && loaded.window, "same-anchor local window");
            auto built = plan(std::move(*loaded.window), world, work, memory);
            require(built.plan && built.plan->advance(4096).phase == NavigationPhase::ready
                        && built.plan->prepared()->phases().empty(),
                    "same canonical anchor needs no movement phase");
            const auto initial = built.plan->prepared()->request().initial;
            auto execution = built.plan->execution({56, 1});
            require(bool(execution), "arrival still requires a physical observation");
            auto observed = MovementObservation{body, world.revision(), 1, 0, initial, {}};
            if (!exact)
                observed.state.velocity = portVelocity;
            const auto result = execution->propose(observed, step);
            require(!result.command && execution->arrival().has_value() == exact
                        && execution->regionalResidentBytes() == 0,
                    "a zero-step arrival requires an exact observation and releases the lease");
        }
        require(atlas.loads == 2 && memory.live == 0, "one lease per attempt, all returned");
    }
}

void curvedCollision() {
    for (const auto domain : {Domain::ground, Domain::volume}) {
        PhysicalWorld world(domain);
        TrackingResource memory;
        WorkBudget work(credits);
        auto a = anchor(domain, false);
        a.position = atlasOrigin + Vec3{8, a.position.y, 6};
        auto b = a;
        const auto motion = model(domain);
        const MovementChecks checks{4096, 1e-7, 1e-7};
        require(prepareMovement(*motion, {a, b, body, duration}, world, checks, work, memory)
                    .candidate.has_value(),
                "endpoint chord is clear");
        a.velocity.z = -8;
        b.velocity.z = 8;
        const MovementRequest request{a, b, body, duration};
        require(integrate(request, step).position.z < atlasOrigin.z + wallTop,
                "same endpoints but the integrated curve enters the wall");
        const auto blocked = prepareMovement(*motion, request, world, checks, work, memory);
        require(blocked.status == MovementStatus::refused
                    && blocked.refusal == MovementRefusal::collision && !blocked.candidate
                    && memory.live == 0,
                "whole-curve validation rejects the hidden contact");
    }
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
        require(workRefusal.status == Status::workLimit && !workRefusal.missingRegion
                    && !workRefusal.window && memory.live == 0,
                "native geometry construction obeys the window work grant");
    }
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 4
            && (std::string_view(argv[1]) == "profile"
                || std::string_view(argv[1]) == "profile-streaming")) {
            const std::string_view domain = argv[2], length = argv[3];
            if ((domain != "ground" && domain != "volume")
                || (length != "12" && length != "32" && length != "128"))
                return 2;
            RegionalTiming timing;
            scaledRun(domain == "ground" ? Domain::ground : Domain::volume,
                      length == "12"   ? 12
                      : length == "32" ? 32
                                       : 128,
                      std::string_view(argv[1]) == "profile-streaming" ? &timing : nullptr);
            return 0;
        }
        if (argc != 2)
            return 2;
        const std::string_view category = argv[1];
        if (category == "robot-ground" || category == "robot-volume") {
            const auto domain = category == "robot-ground" ? Domain::ground : Domain::volume;
            robotRoute(domain, RouteCase::ready, 1);
            rgn_tests::RegionalTrace manual, automatic;
            regionalProbe(domain, "ready", &manual);
            robotRoute(domain, RouteCase::ready, 3, &automatic);
            require(
                !manual.empty() && manual == automatic,
                "Robot preserves each observed state, command, permit and release of the manual route");
            for (std::size_t load : {1, 3}) {
                rgn_tests::RegionalTrace resumed;
                robotRoute(domain, RouteCase::ready, 3, &resumed, load);
                require(resumed == manual,
                        "a late acquisition retains the complete physical trace");
            }
            robotRoute(domain, RouteCase::late);
            robotRoute(domain, RouteCase::movingDemand, 4);
        } else if (category == "robot-refusals") {
            for (auto mode : {RouteCase::missing,
                              RouteCase::wrongPermit,
                              RouteCase::wrongGoal,
                              RouteCase::stale,
                              RouteCase::throwingPermit})
                robotRoute(Domain::volume, mode, mode == RouteCase::wrongGoal ? 2 : 3);
        } else if (category == "robot-receipts") {
            for (auto mode : {RouteCase::reconcile,
                              RouteCase::cancel,
                              RouteCase::revoked,
                              RouteCase::staleArrival,
                              RouteCase::afterArrival})
                robotRoute(Domain::volume, mode);
        } else if (category == "robot-resources") {
            for (auto mode :
                 {RouteCase::planningLimit, RouteCase::executionLimit, RouteCase::memoryLimit})
                robotRoute(Domain::volume, mode);
        } else if (category == "robot-rejoin" || category == "robot-restart"
                   || category == "robot-restart-refusals") {
            for (auto domain : {Domain::ground, Domain::volume}) {
                if (category == "robot-rejoin")
                    for (auto mode :
                         {RouteCase::drift, RouteCase::driftOnObservation, RouteCase::oldPermit})
                        robotRoute(domain, mode);
                else if (category == "robot-restart")
                    for (auto mode : {RouteCase::displaced,
                                      RouteCase::edited,
                                      RouteCase::staleSuffix,
                                      RouteCase::unknownStop})
                        robotRoute(domain, mode, 3, nullptr, 0, mode == RouteCase::edited);
                else
                    for (auto mode : {RouteCase::refuseRestart,
                                      RouteCase::wrongOwner,
                                      RouteCase::staleRestart,
                                      RouteCase::cancelAfterStop,
                                      RouteCase::noRestartMemory,
                                      RouteCase::exhausted})
                        robotRoute(domain, mode);
            }
        } else if (category == "robot-recovery-profile") {
            for (auto domain : {Domain::ground, Domain::volume})
                for (auto mode : {RouteCase::drift, RouteCase::displaced})
                    robotRoute(domain, mode);
        } else if (category == "robot-profile" || category == "robot-frame-profile") {
            for (auto domain : {Domain::ground, Domain::volume})
                robotRoute(
                    domain, RouteCase::ready, 3, nullptr, 0, category == "robot-frame-profile");
        } else if (category == "probe-local") {
            localWindowCompletion(Domain::ground);
            localWindowCompletion(Domain::volume);
        } else if (category == "probe-ready" || category == "probe-late"
                   || category == "probe-stale") {
            for (auto domain : {Domain::ground, Domain::volume})
                regionalProbe(domain, category.substr(6));
        } else if (category == "probe-profile") {
            for (auto scenario : {"ready", "late", "stale"})
                for (auto domain : {Domain::ground, Domain::volume})
                    regionalProbe(domain, scenario);
        } else if (category == "ground")
            rolling(Domain::ground);
        else if (category == "volume")
            rolling(Domain::volume);
        else if (category == "coverage")
            coverage();
        else if (category == "resources")
            resources();
        else if (category == "shared-ground")
            sharedComparison(Domain::ground);
        else if (category == "shared-volume")
            sharedComparison(Domain::volume);
        else if (category == "shared-refusals") {
            sharedRefusals(Domain::ground);
            sharedRefusals(Domain::volume);
        } else if (category == "resident-identity")
            residentIdentity();
        else if (category == "resident-pressure")
            residentPressure();
        else if (category == "resident-refusals")
            residentRefusals();
        else if (category == "resident-ground" || category == "resident-volume")
            residentComparison(category == "resident-ground" ? Domain::ground : Domain::volume);
        else if (category == "profile-priority") {
            const auto start = RegionalProbe::Clock::now();
            for (std::size_t iteration = 0; iteration < 10'000; ++iteration) {
                streamingPriority();
                streamingPressure();
            }
            const auto elapsed = RegionalProbe::Clock::now() - start;
            std::printf("priority_ns=%lld\n",
                        static_cast<long long>(
                            std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count()));
        } else if (category == "streaming-priority") {
            streamingHorizon();
            streamingPriority();
        } else if (category == "streaming-withdrawal")
            streamingWithdrawal();
        else if (category == "streaming-pressure")
            streamingPressure();
        else if (category == "streaming-worker")
            streamingWorker();
        else if (category == "streaming-edits")
            streamingEdits();
        else if (category == "streaming-revision-barrier")
            streamingRevisionBarrier();
        else if (category == "streaming-revision-leases")
            streamingRevisionLeases();
        else if (category == "streaming-recovery-ground" || category == "streaming-recovery-volume")
            resumeStoppedRoute(category == "streaming-recovery-ground" ? Domain::ground
                                                                       : Domain::volume,
                               3,
                               StoppedRouteCase::streamed,
                               2);
        else if (category == "profile-frames")
            streamingWorker(true);
        else if (category == "moving-ground")
            moving(Domain::ground);
        else if (category == "moving-volume")
            moving(Domain::volume);
        else if (category == "moving-revoked") {
            movingRoute(Domain::ground, 2, RouteEnd::revoked);
            movingRoute(Domain::volume, 2, RouteEnd::revoked);
        } else if (category == "renew-ground" || category == "renew-volume") {
            const auto domain = category == "renew-ground" ? Domain::ground : Domain::volume;
            MovingRouteSettings settings;
            settings.deviation = RegionalDeviation::renewed;
            const auto shortRoute = movingRoute(domain, 4, RouteEnd::local, {}, false, settings);
            const auto longRoute = movingRoute(domain, 12, RouteEnd::local, {}, false, settings);
            require(shortRoute.peak == longRoute.peak
                        && shortRoute.jointResidence == longRoute.jointResidence
                        && shortRoute.renewal > 0 && longRoute.renewal > shortRoute.renewal,
                    "more renewed frontiers use more work under the same peak physical residence");
        } else if (category == "renew-refusals" || category == "renew-revoked") {
            MovingRouteSettings settings;
            for (const auto domain : {Domain::ground, Domain::volume}) {
                if (category == "renew-revoked") {
                    settings.deviation = RegionalDeviation::revoked;
                    movingRoute(domain, 2, RouteEnd::port, {}, false, settings);
                } else {
                    for (const auto deviation : {RegionalDeviation::noPermit,
                                                 RegionalDeviation::oldPermit,
                                                 RegionalDeviation::missingData}) {
                        settings.deviation = deviation;
                        movingRoute(domain, 2, RouteEnd::port, {}, false, settings);
                    }
                }
            }
        } else if (category == "restart-ground" || category == "restart-volume") {
            const auto domain = category == "restart-ground" ? Domain::ground : Domain::volume;
            for (const auto scenario : {StoppedRouteCase::alternate, StoppedRouteCase::edited}) {
                const auto shortRoute = resumeStoppedRoute(domain, 4, scenario);
                const auto longRoute = resumeStoppedRoute(domain, 12, scenario);
                require(
                    shortRoute.peak == longRoute.peak
                        && shortRoute.jointResidence == longRoute.jointResidence
                        && shortRoute.work < longRoute.work,
                    "longer restart retains the same peak detail and accounts for additional work");
            }
        } else if (category == "restart-refusals") {
            resumeStoppedRoute(Domain::ground, 4, StoppedRouteCase::refusals);
            resumeStoppedRoute(Domain::volume, 4, StoppedRouteCase::refusals);
        } else if (category == "restart-stationary") {
            for (const auto domain : {Domain::ground, Domain::volume})
                resumeStoppedRoute(domain, 4, StoppedRouteCase::editedAtAnchor);
        } else if (category == "availability-ground" || category == "availability-volume") {
            const auto domain = category == "availability-ground" ? Domain::ground : Domain::volume;
            const auto shorter = resumeStoppedRoute(domain, 4, StoppedRouteCase::restored);
            const auto longer = resumeStoppedRoute(domain, 12, StoppedRouteCase::restored, 3);
            require(shorter.peak == longer.peak && shorter.jointResidence == longer.jointResidence
                        && shorter.work < longer.work,
                    "the resumed suffix grows in work while physical residence stays bounded");
        } else if (category == "availability-refusals") {
            availabilityRefusals();
        } else if (category == "curved-collision")
            curvedCollision();
        else if (category == "local-ground")
            localArrival(Domain::ground);
        else if (category == "local-volume")
            localArrival(Domain::volume);
        else if (category == "local-refusals")
            localRefusals();
        else if (category == "local-observation")
            localObservation();
        else if (category == "routed-ground")
            routedArrival(Domain::ground, searchAlgorithms::aStar);
        else if (category == "routed-volume")
            routedArrival(Domain::volume, searchAlgorithms::dijkstra);
        else if (category == "route-selection")
            routeSelection();
        else if (category == "route-search-owner")
            routeSearchOwner();
        else if (category == "route-refusals")
            routeRefusals();
        else if (category == "domain-policies")
            regionalDomainPolicies();
        else if (category == "catalogue-policies")
            regionalCataloguePolicies();
        else if (category == "repair-ground")
            movingRoute(Domain::ground, 4, RouteEnd::local, searchAlgorithms::aStar, true);
        else if (category == "repair-volume")
            movingRoute(Domain::volume, 4, RouteEnd::local, searchAlgorithms::dijkstra, true);
        else if (category == "repair-refusals")
            repairRefusals();
        else if (category == "repair-revisions")
            repairRevisions();
        else if (category == "scale-ground")
            scaledRoute(Domain::ground);
        else if (category == "scale-volume")
            scaledRoute(Domain::volume);
        else if (category == "far-precision")
            farPrecision();
        else if (category == "far-refused")
            farRefused();
        else if (category == "distant-unavailable")
            distantUnavailable();
        else
            return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Native regional movement: %s\n", error.what());
        return 1;
    }
}
