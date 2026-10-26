#include <rgn/engine/streaming/ground/ground_navigation_stream.h>
#include <rgn/engine/streaming/ground/ground_navigation_stream_build.h>
#include <rgn/engine/streaming/ground/ground_navigation_stream_partition.h>
#include <rgn/engine/streaming/ground/ground_navigation_stream_state.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/navigation/ground/ground_navigation_provider.h>
#include <rgn/navigation/ground/ground_query_trace_scope.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/planning/core/query_options.h>
#include <rgn/planning/multi_domain/multi_domain_planner.h>
#include <rgn/world/geometry/geometry_provider.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace rgn {
namespace {

using Clock = std::chrono::steady_clock;
using TileCoordinate = engine::ground_streaming_detail::TileCoordinate;
using TileInput = engine::ground_streaming_detail::TileInput;

std::uint64_t elapsed(Clock::time_point started) noexcept {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - started).count());
}

GroundBuildSettings coarseSettings(GroundBuildSettings settings, float scale) noexcept {
    settings.cellSize *= scale;
    return settings;
}

void addTimings(GroundBuildTimings& target, const GroundBuildTimings& source) noexcept {
    target.geometryNanoseconds += source.geometryNanoseconds;
    target.rasterizationNanoseconds += source.rasterizationNanoseconds;
    target.regionsNanoseconds += source.regionsNanoseconds;
    target.contoursNanoseconds += source.contoursNanoseconds;
    target.polygonMeshNanoseconds += source.polygonMeshNanoseconds;
    target.detailMeshNanoseconds += source.detailMeshNanoseconds;
    target.linksNanoseconds += source.linksNanoseconds;
    target.navigationDataNanoseconds += source.navigationDataNanoseconds;
    target.totalNanoseconds += source.totalNanoseconds;
}

bool sameTiling(const GroundStreamingSettings& first,
                const GroundStreamingSettings& second) noexcept {
    return first.tileSize == second.tileSize && first.tileBorder == second.tileBorder;
}

GroundDebugQueryState debugState(PathStatus status) noexcept {
    switch (status) {
        case PathStatus::success:
            return GroundDebugQueryState::success;
        case PathStatus::partial:
            return GroundDebugQueryState::corridorPartial;
        case PathStatus::budgetExceeded:
            return GroundDebugQueryState::budgetExceeded;
        case PathStatus::noPath:
        case PathStatus::invalidRequest:
        case PathStatus::staleVolume:
        case PathStatus::cancelled:
        case PathStatus::timedOut:
            return GroundDebugQueryState::corridorFailed;
    }
    return GroundDebugQueryState::corridorFailed;
}

bool horizontallyContains(const GroundDebugPolygon& polygon, Vec3 point) noexcept {
    if (polygon.vertexCount < 3)
        return false;
    bool positive{};
    bool negative{};
    float minimumHeight = std::numeric_limits<float>::infinity();
    float maximumHeight = -std::numeric_limits<float>::infinity();
    for (std::size_t index = 0; index < polygon.vertexCount; ++index) {
        const Vec3 first = polygon.vertices[index];
        const Vec3 second = polygon.vertices[(index + 1U) % polygon.vertexCount];
        const float side =
            (second.x - first.x) * (point.y - first.y) - (second.y - first.y) * (point.x - first.x);
        positive = positive || side > 1.0e-4F;
        negative = negative || side < -1.0e-4F;
        minimumHeight = std::min(minimumHeight, first.z);
        maximumHeight = std::max(maximumHeight, first.z);
    }
    constexpr float verticalTolerance = 0.75F;
    return !(positive && negative) && point.z >= minimumHeight - verticalTolerance
           && point.z <= maximumHeight + verticalTolerance;
}

std::size_t containingPolygon(const std::vector<GroundDebugPolygon>& polygons,
                              Vec3 point) noexcept {
    std::size_t best = polygons.size();
    float bestVerticalDistance = std::numeric_limits<float>::infinity();
    for (std::size_t index = 0; index < polygons.size(); ++index) {
        const GroundDebugPolygon& polygon = polygons[index];
        if (!horizontallyContains(polygon, point))
            continue;
        float averageHeight{};
        for (std::size_t vertex = 0; vertex < polygon.vertexCount; ++vertex)
            averageHeight += polygon.vertices[vertex].z;
        averageHeight /= static_cast<float>(polygon.vertexCount);
        const float verticalDistance = std::abs(point.z - averageHeight);
        if (verticalDistance < bestVerticalDistance) {
            best = index;
            bestVerticalDistance = verticalDistance;
        }
    }
    return best;
}

void annotateOuterRoute(GroundDebugSnapshot& snapshot, const std::vector<Vec3>& pathPoints) {
    if (pathPoints.empty()) {
        snapshot.corridorPolygonCount = 0;
        return;
    }
    for (const Vec3 point : pathPoints) {
        const std::size_t polygon = containingPolygon(snapshot.polygons, point);
        if (polygon < snapshot.polygons.size())
            snapshot.polygons[polygon].corridor = true;
    }
    const std::size_t start = containingPolygon(snapshot.polygons, pathPoints.front());
    if (start < snapshot.polygons.size())
        snapshot.polygons[start].start = true;
    const std::size_t goal = containingPolygon(snapshot.polygons, pathPoints.back());
    if (goal < snapshot.polygons.size())
        snapshot.polygons[goal].goal = true;
    snapshot.corridorPolygonCount = static_cast<std::size_t>(std::ranges::count_if(
        snapshot.polygons, [](const GroundDebugPolygon& polygon) { return polygon.corridor; }));
}

} // namespace

bool GroundStreamingSettings::valid() const noexcept {
    return std::isfinite(tileSize) && tileSize > 0.0F && std::isfinite(tileBorder)
           && tileBorder >= 0.0F && tileBorder <= tileSize && std::isfinite(coarseCellScale)
           && coarseCellScale >= 1.0F && maximumTiles > 0 && maximumInputTriangles > 0
           && maximumTriangleReferences >= maximumInputTriangles;
}

GroundNavigationStream::Implementation::~Implementation() {
    stopRefinement();
}

void GroundNavigationStream::Implementation::stopRefinement() {
    if (!refinement.joinable())
        return;
    refinement.request_stop();
    refinement.join();
    pendingRefinements.store(0, std::memory_order_release);
}

void GroundNavigationStream::Implementation::recomputeSummary() {
    GroundField summary;
    activeTileCount = 0;
    coarseTileCount = 0;
    bool first = true;
    for (const auto& [coordinate, record] : tiles) {
        static_cast<void>(coordinate);
        if (!record.provider || !record.provider->valid())
            continue;
        ++activeTileCount;
        coarseTileCount += record.detailed ? 0U : 1U;
        const GroundField& child = record.provider->field();
        if (first) {
            summary.bounds = child.bounds;
            first = false;
        } else {
            summary.bounds.min.x = std::min(summary.bounds.min.x, child.bounds.min.x);
            summary.bounds.min.y = std::min(summary.bounds.min.y, child.bounds.min.y);
            summary.bounds.min.z = std::min(summary.bounds.min.z, child.bounds.min.z);
            summary.bounds.max.x = std::max(summary.bounds.max.x, child.bounds.max.x);
            summary.bounds.max.y = std::max(summary.bounds.max.y, child.bounds.max.y);
            summary.bounds.max.z = std::max(summary.bounds.max.z, child.bounds.max.z);
        }
        summary.width += child.width;
        summary.depth = std::max(summary.depth, child.depth);
        summary.triangleCount += child.triangleCount;
        summary.walkableTriangleCount += child.walkableTriangleCount;
        summary.spanCount += child.spanCount;
        summary.polygonCount += child.polygonCount;
        summary.generatedLinkCount += child.generatedLinkCount;
        addTimings(summary.timings, child.timings);
    }
    field = summary;
    streamBounds = first ? Aabb{} : summary.bounds;
}

GroundNavigationStream::GroundNavigationStream(std::shared_ptr<RetainedMemoryBudget> retainedBudget)
    : implementation_(std::make_unique<Implementation>()) {
    implementation_->retainedBudget = std::move(retainedBudget);
    implementation_->planner.disableAutomaticTransitions();
}
GroundNavigationStream::~GroundNavigationStream() = default;
GroundNavigationStream::GroundNavigationStream(GroundNavigationStream&&) noexcept = default;
GroundNavigationStream&
GroundNavigationStream::operator=(GroundNavigationStream&&) noexcept = default;

GroundStreamingUpdate
GroundNavigationStream::synchronize(const GeometryProvider& geometry,
                                    Aabb authoritativeBounds,
                                    const GroundBuildSettings& requestedBuildSettings,
                                    const GroundStreamingSettings& streamingSettings) const {
    // Own one scalar intent before any virtual geometry call. A host callback may edit the
    // caller's policy, but partitioning, tile builds/refinement and publication must consume
    // the accepted entry value together. The fixed-size copy is O(1) time/auxiliary space,
    // without allocation/callback; geometry capture, building and owner reclamation are excluded.
    const GroundBuildSettings buildSettings = requestedBuildSettings;
    const auto started = Clock::now();
    GroundStreamingUpdate update;
    if (!implementation_ || !authoritativeBounds.valid() || !buildSettings.valid()
        || !streamingSettings.valid()) {
        update.message = "invalid Ground streaming synchronization request";
        return update;
    }

    // A seam-crossing link must fit in at least one complete tile build. Keep both endpoint
    // supports beyond raster erosion, including the coarse generation. The caller's border is
    // a minimum; existing tile/reference/cell budgets still reject the expanded workload.
    GroundStreamingSettings effectiveSettings = streamingSettings;
    if (buildSettings.maximumGeneratedLinks != 0) {
        const double coarseCell = static_cast<double>(buildSettings.cellSize)
                                  * static_cast<double>(streamingSettings.coarseCellScale);
        const double clearance =
            (std::ceil(static_cast<double>(buildSettings.agentRadius) / coarseCell) + 1.0)
            * coarseCell;
        const double required =
            static_cast<double>(buildSettings.maximumJumpDistance) + 2.0 * clearance;
        if (required > static_cast<double>(std::numeric_limits<float>::max())) {
            update.message = "Ground traversal capture border exceeds representable bounds";
            return update;
        }
        if (required > static_cast<double>(effectiveSettings.tileBorder)) {
            effectiveSettings.tileBorder = static_cast<float>(required);
            if (static_cast<double>(effectiveSettings.tileBorder) < required)
                effectiveSettings.tileBorder =
                    std::nextafter(effectiveSettings.tileBorder, std::numeric_limits<float>::max());
        }
    }

    std::scoped_lock synchronizationLock(implementation_->synchronizationMutex);
    if (implementation_->refinement.joinable())
        implementation_->refinement.join();
    const bool needsRefinement = effectiveSettings.coarseCellScale > 1.0F;
    const GroundBuildSettings initialSettings =
        needsRefinement ? coarseSettings(buildSettings, effectiveSettings.coarseCellScale)
                        : buildSettings;
    const auto rasterFrame = implementation_->rasterFrame.value_or(
        engine::ground_streaming_detail::RasterFrame{authoritativeBounds.min.x,
                                                     authoritativeBounds.min.y});
    const auto partitionStarted = Clock::now();
    auto partitioned = engine::ground_streaming_detail::partition(
        geometry, authoritativeBounds, effectiveSettings, buildSettings, initialSettings, rasterFrame);
    update.partitionNanoseconds = elapsed(partitionStarted);
    update.inputTriangleCount = partitioned.inputTriangleCount;
    if (partitioned.status != GroundStreamingStatus::success) {
        update.status = partitioned.status;
        update.message = std::move(partitioned.message);
        update.totalNanoseconds = elapsed(started);
        return update;
    }

    const std::uint64_t settingsHash = engine::ground_streaming_detail::fingerprint(buildSettings);
    std::vector<TileCoordinate> removals;
    std::vector<TileInput> dirty;
    {
        std::scoped_lock lock(implementation_->mutationMutex);
        const bool tilingChanged =
            !implementation_->tiles.empty()
            && !sameTiling(implementation_->streamingSettings, effectiveSettings);
        for (const auto& [coordinate, record] : implementation_->tiles) {
            const bool authoritative =
                tilingChanged
                || engine::ground_streaming_detail::insideAuthoritativeRange(
                    coordinate, authoritativeBounds, effectiveSettings.tileSize);
            if (authoritative && !partitioned.tiles.contains(coordinate))
                removals.push_back(coordinate);
        }
        for (auto& [coordinate, tile] : partitioned.tiles) {
            const auto existing = implementation_->tiles.find(coordinate);
            if (!tilingChanged && existing != implementation_->tiles.end()
                && existing->second.geometryFingerprint == tile.fingerprint
                && existing->second.settingsFingerprint == settingsHash
                && existing->second.detailed) {
                ++update.unchangedTileCount;
            } else {
                dirty.push_back(std::move(tile));
            }
        }
        if (dirty.empty() && removals.empty()
            && implementation_->publishedRevision.load(std::memory_order_acquire) != 0U) {
            // Geometry/settings identities already match. Preserve the graph and route revision;
            // reissuing portal IDs here would invalidate consumers without any navigation change.
            implementation_->streamingSettings = effectiveSettings;
            update.activeTileCount = implementation_->activeTileCount;
            update.revision = implementation_->publishedRevision.load(std::memory_order_acquire);
            update.status = GroundStreamingStatus::success;
            update.message = "Ground streaming snapshot unchanged";
            update.totalNanoseconds = elapsed(started);
            return update;
        }
    }

    struct BuiltTile {
        TileInput input;
        std::shared_ptr<GroundNavigationProvider> provider;
        bool requiresRefinement{};
    };
    std::vector<BuiltTile> built;
    built.reserve(dirty.size());
    const auto buildStarted = Clock::now();
    auto tileBuilds =
        engine::ground_streaming_detail::buildTiles(dirty,
                                                    initialSettings,
                                                    needsRefinement ? &buildSettings : nullptr,
                                                    implementation_->retainedBudget);
    for (std::size_t index = 0; index < dirty.size(); ++index) {
        auto& tileBuild = tileBuilds[index];
        if (tileBuild.status == engine::ground_streaming_detail::TileBuildStatus::failed) {
            update.status = tileBuild.failureStatus == GroundBuildStatus::budgetExceeded
                                ? GroundStreamingStatus::budgetExceeded
                                : GroundStreamingStatus::buildFailed;
            update.message =
                engine::ground_streaming_detail::diagnoseTileBuildFailure(dirty[index], tileBuild);
            update.totalNanoseconds = elapsed(started);
            return update;
        }
        built.push_back(
            {std::move(dirty[index]), std::move(tileBuild.provider), tileBuild.requiresRefinement});
    }
    update.coarseBuildNanoseconds = elapsed(buildStarted);

    const auto publicationStarted = Clock::now();
    std::vector<Implementation::RefinementInput> refinements;
    const std::uint64_t revision =
        implementation_->publishedRevision.load(std::memory_order_acquire) + 1U;
    try {
        auto graphTransaction = implementation_->planner.beginGraphTransaction();
        std::scoped_lock lock(implementation_->mutationMutex);
        // Only metadata/shared owners are copied. Failure discards the candidate map and rolls
        // back graph mutations; no live tile, fingerprint or portal ID changes before commit.
        auto candidateTiles = implementation_->tiles;
        for (const TileCoordinate coordinate : removals) {
            const auto existing = candidateTiles.find(coordinate);
            if (existing == candidateTiles.end())
                continue;
            if (existing->second.provider
                && !implementation_->planner.unregisterProvider(existing->second.providerId)) {
                update.status = GroundStreamingStatus::publicationFailed;
                update.message = "Ground tile removal could not be published";
                update.totalNanoseconds = elapsed(started);
                return update;
            }
            candidateTiles.erase(existing);
            ++update.removedTileCount;
        }
        for (BuiltTile& item : built) {
            const auto existing = candidateTiles.find(item.input.coordinate);
            NavProviderId providerId{};
            if (!item.provider) {
                if (existing != candidateTiles.end() && existing->second.provider
                    && !implementation_->planner.unregisterProvider(existing->second.providerId)) {
                    update.status = GroundStreamingStatus::publicationFailed;
                    update.message = "Empty Ground tile replacement could not be published";
                    update.totalNanoseconds = elapsed(started);
                    return update;
                }
            } else if (existing == candidateTiles.end() || !existing->second.provider) {
                const auto registered = implementation_->planner.registerProvider(item.provider);
                if (!registered) {
                    update.status = GroundStreamingStatus::publicationFailed;
                    update.message = "Ground tile registration could not be published";
                    update.totalNanoseconds = elapsed(started);
                    return update;
                }
                providerId = *registered;
            } else {
                providerId = existing->second.providerId;
                if (!implementation_->planner.replaceProvider(providerId, item.provider)) {
                    update.status = GroundStreamingStatus::publicationFailed;
                    update.message = "Ground tile replacement could not be published";
                    update.totalNanoseconds = elapsed(started);
                    return update;
                }
            }
            Implementation::TileRecord record{item.input.coordinate,
                                              item.input.coreBounds,
                                              item.input.fingerprint,
                                              settingsHash,
                                              providerId,
                                              item.provider,
                                              !item.requiresRefinement,
                                              revision};
            candidateTiles.insert_or_assign(item.input.coordinate, std::move(record));
            if (item.requiresRefinement)
                refinements.push_back({std::move(item.input), settingsHash, revision});
            ++update.rebuiltTileCount;
        }
        auto candidatePortals = implementation_->rebuildPortals(candidateTiles, buildSettings);
        update.message = "Ground streaming snapshot published";
        graphTransaction.commit();
        implementation_->tiles.swap(candidateTiles);
        implementation_->portalTransitions.swap(candidatePortals);
        implementation_->detailedSettings = buildSettings;
        implementation_->streamingSettings = effectiveSettings;
        implementation_->rasterFrame = rasterFrame;
        implementation_->publishedRevision.store(revision, std::memory_order_release);
        implementation_->pendingRefinements.store(refinements.size(), std::memory_order_release);
        implementation_->recomputeSummary();
        update.activeTileCount = implementation_->activeTileCount;
    } catch (...) {
        update.status = GroundStreamingStatus::publicationFailed;
        update.rebuiltTileCount = 0;
        update.removedTileCount = 0;
        update.revision = implementation_->publishedRevision.load(std::memory_order_acquire);
        update.message = "Ground publication preparation failed; previous snapshot preserved";
        update.totalNanoseconds = elapsed(started);
        return update;
    }
    update.publicationNanoseconds = elapsed(publicationStarted);
    update.revision = revision;
    update.pendingRefinementCount = refinements.size();
    update.status = GroundStreamingStatus::success;

    implementation_->startRefinement(
        std::move(refinements), buildSettings, effectiveSettings.asynchronousRefinement);
    update.pendingRefinementCount =
        implementation_->pendingRefinements.load(std::memory_order_acquire);
    update.totalNanoseconds = elapsed(started);
    return update;
}

void GroundNavigationStream::waitForRefinement() const {
    if (!implementation_)
        return;
    std::scoped_lock synchronizationLock(implementation_->synchronizationMutex);
    if (implementation_->refinement.joinable())
        implementation_->refinement.join();
}

std::size_t GroundNavigationStream::pendingRefinementCount() const noexcept {
    return implementation_ ? implementation_->pendingRefinements.load(std::memory_order_acquire)
                           : 0;
}

std::uint64_t GroundNavigationStream::revision() const noexcept {
    return implementation_ ? implementation_->publishedRevision.load(std::memory_order_acquire) : 0;
}

GroundStreamingStatus GroundNavigationStream::lastRefinementStatus() const noexcept {
    return implementation_ ? implementation_->refinementStatus.load(std::memory_order_acquire)
                           : GroundStreamingStatus::invalidInput;
}

GroundStreamingState GroundNavigationStream::state() const noexcept {
    if (!implementation_)
        return {0, 0, 0, 0, GroundStreamingStatus::invalidInput};
    std::scoped_lock lock(implementation_->mutationMutex);
    return {implementation_->publishedRevision.load(std::memory_order_acquire),
            implementation_->activeTileCount,
            implementation_->coarseTileCount,
            implementation_->pendingRefinements.load(std::memory_order_acquire),
            implementation_->refinementStatus.load(std::memory_order_acquire)};
}

bool GroundNavigationStream::valid() const noexcept {
    if (!implementation_)
        return false;
    std::scoped_lock lock(implementation_->mutationMutex);
    return implementation_->activeTileCount != 0;
}

Aabb GroundNavigationStream::bounds() const noexcept {
    if (!implementation_)
        return {};
    std::scoped_lock lock(implementation_->mutationMutex);
    return implementation_->streamBounds;
}

PathResult
GroundNavigationStream::findPath(Vec3 start, Vec3 goal, const QueryOptions& options) const {
    if (!implementation_)
        return {PathStatus::invalidRequest, {}, "Ground stream is not initialized"};
    const ground::detail::GroundQueryTraceSuppression suppressProviderTraces;
    MultiDomainSettings settings;
    settings.nearestEndpointProjection = true;
    PathResult result = implementation_->planner.findPath(start, goal, options, settings).query;
    std::vector<Vec3> pathPoints;
    pathPoints.reserve(result.path.points.size());
    for (const PathPoint& point : result.path.points)
        pathPoints.push_back(point.position);
    {
        std::scoped_lock lock(implementation_->queryMutex);
        auto& debug = implementation_->lastQuery;
        debug = {};
        debug.start = start;
        debug.goal = goal;
        debug.status = result.status;
        debug.pathPoints = std::move(pathPoints);
        debug.captured = true;
        if (!result.path.points.empty()) {
            debug.projectedStart = result.path.points.front().position;
            debug.projectedGoal = result.path.points.back().position;
            debug.hasProjectedStart = true;
            debug.hasProjectedGoal = true;
        }
    }
    return result;
}

GroundField GroundNavigationStream::field() const {
    if (!implementation_)
        return {};
    std::scoped_lock lock(implementation_->mutationMutex);
    return implementation_->field;
}

GroundDebugSnapshot GroundNavigationStream::debugSnapshot() const {
    GroundDebugSnapshot combined;
    if (!implementation_)
        return combined;
    std::vector<std::pair<TileCoordinate, std::shared_ptr<const GroundNavigationProvider>>> tiles;
    {
        std::scoped_lock lock(implementation_->mutationMutex);
        tiles.reserve(implementation_->tiles.size());
        for (const auto& [coordinate, record] : implementation_->tiles)
            tiles.emplace_back(coordinate, record.provider);
    }
    std::ranges::sort(tiles, [](const auto& first, const auto& second) {
        return first.first.x < second.first.x
               || (first.first.x == second.first.x && first.first.y < second.first.y);
    });
    for (const auto& [coordinate, provider] : tiles) {
        if (!provider)
            continue;
        GroundDebugSnapshot snapshot = provider->debugSnapshot();
        const std::size_t polygonOffset = combined.polygons.size();
        for (GroundDebugTile& tile : snapshot.tiles) {
            tile.gridX = coordinate.x;
            tile.gridY = coordinate.y;
            tile.firstPolygon += polygonOffset;
            combined.tiles.push_back(tile);
        }
        // Tile providers are queried while the streaming portal graph is assembled. Their local
        // last-query annotations therefore do not describe the outer stream query and must never
        // be presented as one combined corridor.
        for (GroundDebugPolygon& polygon : snapshot.polygons) {
            polygon.explored = false;
            polygon.corridor = false;
            polygon.start = false;
            polygon.goal = false;
            polygon.frontier = false;
        }
        for (GroundDebugLink& link : snapshot.links)
            link.corridor = false;
        combined.polygons.insert(
            combined.polygons.end(), snapshot.polygons.begin(), snapshot.polygons.end());
        combined.links.insert(combined.links.end(), snapshot.links.begin(), snapshot.links.end());
    }
    {
        std::scoped_lock lock(implementation_->queryMutex);
        const auto& debug = implementation_->lastQuery;
        if (debug.captured) {
            combined.queryState = debugState(debug.status);
            combined.extractionFailure = GroundPathExtractionFailure::none;
            combined.queryStart = debug.start;
            combined.queryGoal = debug.goal;
            combined.projectedStart = debug.projectedStart;
            combined.projectedGoal = debug.projectedGoal;
            combined.hasProjectedStart = debug.hasProjectedStart;
            combined.hasProjectedGoal = debug.hasProjectedGoal;
            annotateOuterRoute(combined, debug.pathPoints);
        }
    }
    return combined;
}

} // namespace rgn
