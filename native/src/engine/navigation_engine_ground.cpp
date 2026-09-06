#include <beyond_the_stars/engine/navigation_engine.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/managed_navigation_provider.h>
    #include <beyond_the_stars/engine/navigation_engine_runtime.h>
    #include <beyond_the_stars/engine/navigation_engine_settings.h>
    #include <beyond_the_stars/engine/navigation_engine_state.h>
    #include <beyond_the_stars/engine/navigation_engine_types.h>
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
    #include <beyond_the_stars/navigation/foundation/navigation_domain.h>
    #include <beyond_the_stars/navigation/foundation/navigation_types.h>
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
    #include <beyond_the_stars/world/geometry/triangle_soup.h>

    #include <algorithm>
    #include <cmath>
    #include <cstddef>
    #include <limits>
    #include <memory>
    #include <mutex>
    #include <optional>
    #include <span>
    #include <utility>
    #include <vector>

namespace beyond_the_stars {
using engine_detail::failedRegion;
namespace {

struct RetainedGeometry {
    RetainedMemoryBudget::Reservation reservation;
    TriangleSoup geometry;
};

// Own at most maximumTriangles finite source elements before partitioning. Contiguous input
// needs two linear passes; callback input is single-pass but the provider controls iteration
// duration. Immutable ownership lets LODs share O(T) source payload instead of retaining O(L*T).
std::shared_ptr<const TriangleSoup>
snapshotGeometry(const GeometryProvider& geometry,
                 std::size_t maximumTriangles,
                 engine_detail::NavigationRetentionState& retention,
                 GroundStreamingUpdate& failure) {
    // Declared before the vector so failed captures free their storage before releasing admission.
    auto reservation = retention.reserve(sizeof(RetainedGeometry));
    std::vector<Triangle> triangles;
    bool exceeded{};
    bool memoryExceeded{};
    const auto memoryFailure = [&]() -> std::shared_ptr<const TriangleSoup> {
        failure.status = GroundStreamingStatus::budgetExceeded;
        failure.inputTriangleCount = triangles.size();
        failure.message = "Engine retained-payload budget exceeded during Ground source capture";
        return {};
    };
    if (!reservation)
        return memoryFailure();
    const auto grow = [&](std::size_t capacity) {
        if (capacity > (std::numeric_limits<std::size_t>::max() - sizeof(RetainedGeometry))
                           / sizeof(Triangle)
            || !retention.resize(*reservation,
                                 sizeof(RetainedGeometry) + capacity * sizeof(Triangle))) {
            memoryExceeded = true;
            return false;
        }
        return true;
    };
    const auto finite = [](const Triangle& triangle) {
        return triangle.a.finite() && triangle.b.finite() && triangle.c.finite();
    };
    const auto append = [&](const Triangle& triangle) {
        if (exceeded || memoryExceeded || !finite(triangle))
            return;
        if (triangles.size() == maximumTriangles) {
            exceeded = true;
            return;
        }
        if (triangles.size() == triangles.capacity()) {
            const auto capacity = triangles.capacity();
            const auto next =
                capacity == 0 ? 1 : capacity + std::min(capacity, maximumTriangles - capacity);
            if (!grow(next))
                return;
            triangles.reserve(next);
            if (!grow(triangles.capacity()))
                return;
        }
        triangles.push_back(triangle);
    };
    const auto contiguous = geometry.contiguousTriangles();
    if (!contiguous.empty()) {
        const auto count = static_cast<std::size_t>(std::ranges::count_if(contiguous, finite));
        exceeded = count > maximumTriangles;
        if (!exceeded && grow(count)) {
            triangles.reserve(count);
            static_cast<void>(grow(triangles.capacity()));
            for (const auto& triangle : contiguous)
                append(triangle);
        }
    } else {
        geometry.forEachTriangle(append);
    }
    if (memoryExceeded)
        return memoryFailure();
    if (exceeded) {
        failure.status = GroundStreamingStatus::budgetExceeded;
        failure.inputTriangleCount = maximumTriangles == std::numeric_limits<std::size_t>::max()
                                         ? maximumTriangles
                                         : maximumTriangles + 1;
        failure.message = "Ground streaming input triangle budget exceeded during capture";
        return {};
    }
    auto owned = std::make_shared<RetainedGeometry>(
        RetainedGeometry{std::move(*reservation), TriangleSoup(std::move(triangles))});
    return {owned, &owned->geometry};
}

NavigationRegionResult registerGroundSnapshot(NavigationEngine& engine,
                                              engine_detail::NavigationEngineState& state,
                                              std::shared_ptr<const TriangleSoup> snapshot,
                                              Aabb bounds,
                                              const GroundBuildSettings& buildSettings,
                                              const GroundStreamingSettings& streamingSettings,
                                              const NavigationRegionPolicy& policy,
                                              GroundStreamingUpdate* outputUpdate) {
    auto provider = std::make_shared<GroundNavigationStream>(state.retention->retainedBudget);
    const auto update = provider->synchronize(*snapshot, bounds, buildSettings, streamingSettings);
    if (outputUpdate)
        *outputUpdate = update;
    if (!update)
        return failedRegion(update.status == GroundStreamingStatus::budgetExceeded
                                ? NavigationEngineStatus::budgetExceeded
                                : NavigationEngineStatus::buildFailed,
                            update.message);
    auto result = engine.registerProvider(std::move(provider), policy);
    if (result) {
        auto binding = state.regions.resolve(result.region);
        if (binding) {
            binding->groundGeometry = std::move(snapshot);
            binding->groundBuildSettings = buildSettings;
            binding->groundStreamingSettings = streamingSettings;
            binding->authoritativeBounds = bounds;
            static_cast<void>(state.regions.replace(result.region, std::move(*binding)));
        }
    }
    return result;
}

} // namespace

bool NavigationGroundSettings::valid() const noexcept {
    return body.valid() && traversal.valid() && std::isfinite(cellSize) && cellSize > 0.0F
           && std::isfinite(cellHeight) && cellHeight > 0.0F
           && std::isfinite(maximumWalkableSlopeDegrees) && maximumWalkableSlopeDegrees >= 0.0F
           && maximumWalkableSlopeDegrees < 90.0F && maximumTriangles > 0 && maximumCellCount > 0
           && maximumPathPolygons > 0 && maximumStraightPathPoints > 1;
}

GroundBuildSettings NavigationGroundSettings::buildSettings() const {
    GroundBuildSettings result;
    result.cellSize = cellSize;
    result.cellHeight = cellHeight;
    result.maximumWalkableSlopeDegrees = maximumWalkableSlopeDegrees;
    result.regionPartitioning = regionPartitioning;
    result.agentHeight = body.height;
    result.agentRadius = body.radius;
    result.maximumClimb = traversal.maximumClimb;
    result.maximumJumpRise = traversal.maximumJumpRise;
    result.maximumJumpDistance = traversal.maximumJumpDistance;
    result.maximumFallDistance = traversal.maximumFallDistance;
    result.maximumTriangles = maximumTriangles;
    result.maximumCellCount = maximumCellCount;
    result.maximumPathPolygons = maximumPathPolygons;
    result.maximumStraightPathPoints = maximumStraightPathPoints;
    result.maximumGeneratedLinks = traversal.maximumGeneratedLinks;
    return result;
}

NavigationRegionResult NavigationEngine::buildGround(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const NavigationGroundSettings& settings) {
    if (!settings.valid())
        return failedRegion(NavigationEngineStatus::invalidInput, "ground build preset is invalid");
    return buildGround(geometry, bounds, settings.buildSettings());
}

NavigationRegionResult NavigationEngine::buildGround(const GeometryProvider& geometry,
                                                     Aabb bounds,
                                                     const GroundBuildSettings& settings) {
    if (!bounds.valid() || !settings.valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "ground bounds or build settings are invalid");
    if (!implementation_)
        return failedRegion(NavigationEngineStatus::invalidInput, "Engine is not initialized");
    auto provider =
        std::make_shared<GroundNavigationProvider>(implementation_->retention->retainedBudget);
    const GroundBuildResult build = provider->build(geometry, bounds, settings);
    if (!build)
        return failedRegion(build.status == GroundBuildStatus::budgetExceeded
                                ? NavigationEngineStatus::budgetExceeded
                                : NavigationEngineStatus::buildFailed,
                            build.message);
    return registerProvider(std::move(provider));
}

NavigationRegionResult
NavigationEngine::buildGroundStream(const GeometryProvider& geometry,
                                    Aabb bounds,
                                    const GroundBuildSettings& buildSettings,
                                    const GroundStreamingSettings& streamingSettings,
                                    GroundStreamingUpdate* outputUpdate) {
    return buildGroundStream(geometry, bounds, buildSettings, streamingSettings, {}, outputUpdate);
}

NavigationRegionResult
NavigationEngine::buildGroundStream(const GeometryProvider& geometry,
                                    Aabb bounds,
                                    const GroundBuildSettings& buildSettings,
                                    const GroundStreamingSettings& streamingSettings,
                                    const NavigationRegionPolicy& policy,
                                    GroundStreamingUpdate* outputUpdate) {
    GroundStreamingUpdate failure;
    if (!implementation_ || !bounds.valid() || !buildSettings.valid() || !streamingSettings.valid()
        || !policy.valid()) {
        failure.message = "Ground stream input is invalid";
        if (outputUpdate)
            *outputUpdate = failure;
        return failedRegion(NavigationEngineStatus::invalidInput, failure.message);
    }
    auto snapshot = snapshotGeometry(
        geometry, streamingSettings.maximumInputTriangles, *implementation_->retention, failure);
    if (!snapshot) {
        if (outputUpdate)
            *outputUpdate = failure;
        return failedRegion(failure.status == GroundStreamingStatus::budgetExceeded
                                ? NavigationEngineStatus::budgetExceeded
                                : NavigationEngineStatus::buildFailed,
                            failure.message);
    }
    return registerGroundSnapshot(*this,
                                  *implementation_,
                                  std::move(snapshot),
                                  bounds,
                                  buildSettings,
                                  streamingSettings,
                                  policy,
                                  outputUpdate);
}

std::vector<NavigationRegionResult>
NavigationEngine::buildGroundLod(const GeometryProvider& geometry,
                                 Aabb bounds,
                                 std::span<const NavigationGroundLodLevel> levels) {
    std::vector<NavigationRegionResult> result;
    if (!implementation_ || !bounds.valid() || levels.empty()
        || std::ranges::any_of(levels, [](const auto& level) { return !level.valid(); }))
        return result;
    auto limit = levels.front().streaming.maximumInputTriangles;
    for (const auto& level : levels)
        limit = std::min(limit, level.streaming.maximumInputTriangles);
    GroundStreamingUpdate failure;
    auto snapshot = snapshotGeometry(geometry, limit, *implementation_->retention, failure);
    if (!snapshot)
        return result;
    result.reserve(levels.size());
    for (const NavigationGroundLodLevel& level : levels) {
        GroundStreamingUpdate update;
        NavigationRegionResult region = registerGroundSnapshot(*this,
                                                               *implementation_,
                                                               snapshot,
                                                               bounds,
                                                               level.ground.buildSettings(),
                                                               level.streaming,
                                                               level.region,
                                                               &update);
        if (!region) {
            for (const NavigationRegionResult& built : result)
                static_cast<void>(removeRegion(built.region));
            result.clear();
            return result;
        }
        result.push_back(std::move(region));
    }
    return result;
}

GroundStreamingUpdate
NavigationEngine::synchronizeGroundStream(NavigationRegionHandle region,
                                          const GeometryProvider& geometry,
                                          Aabb bounds,
                                          const GroundBuildSettings& buildSettings,
                                          const GroundStreamingSettings& streamingSettings) {
    if (!implementation_ || !bounds.valid() || !buildSettings.valid()
        || !streamingSettings.valid()) {
        GroundStreamingUpdate failure;
        failure.message = "Ground stream input is invalid";
        return failure;
    }
    std::unique_lock operationLock(implementation_->operationMutex);
    auto binding = implementation_->regions.resolve(region);
    if (!binding) {
        GroundStreamingUpdate failure;
        failure.message = "region is stale or unknown";
        return failure;
    }
    const auto stream =
        std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
    if (!stream) {
        GroundStreamingUpdate failure;
        failure.message = "region is not a persistent Ground stream";
        return failure;
    }
    GroundStreamingUpdate failure;
    auto geometrySnapshot = snapshotGeometry(
        geometry, streamingSettings.maximumInputTriangles, *implementation_->retention, failure);
    if (!geometrySnapshot)
        return failure;
    GroundStreamingUpdate update =
        stream->synchronize(*geometrySnapshot, bounds, buildSettings, streamingSettings);
    if (update) {
        binding->groundGeometry = std::move(geometrySnapshot);
        binding->groundBuildSettings = buildSettings;
        binding->groundStreamingSettings = streamingSettings;
        binding->authoritativeBounds = bounds;
        static_cast<void>(implementation_->regions.replace(region, std::move(*binding)));
        operationLock.unlock();
        notifyNavigationChanged(bounds);
    }
    return update;
}

NavigationRegionResult NavigationEngine::replaceGround(NavigationRegionHandle region,
                                                       const GeometryProvider& geometry,
                                                       Aabb bounds,
                                                       const GroundBuildSettings& settings) {
    if (!implementation_ || !bounds.valid() || !settings.valid())
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "ground replacement input is invalid");
    auto binding = implementation_->regions.resolve(region);
    if (!binding
        || !std::dynamic_pointer_cast<const GroundNavigationProvider>(binding->implementation))
        return failedRegion(NavigationEngineStatus::notFound,
                            "region is stale or is not ground navigation");
    const Aabb previousBounds = binding->implementation->bounds();
    if (previousBounds.min != bounds.min || previousBounds.max != bounds.max)
        return failedRegion(NavigationEngineStatus::invalidInput,
                            "ground replacement must preserve logical bounds");

    auto replacement =
        std::make_shared<GroundNavigationProvider>(implementation_->retention->retainedBudget);
    const GroundBuildResult build = replacement->build(geometry, bounds, settings);
    if (!build)
        return failedRegion(build.status == GroundBuildStatus::budgetExceeded
                                ? NavigationEngineStatus::budgetExceeded
                                : NavigationEngineStatus::buildFailed,
                            build.message);
    auto managed = std::make_shared<engine_detail::ManagedNavigationProvider>(
        replacement,
        binding->managed ? binding->managed->policy() : NavigationRegionPolicy{},
        implementation_->settings.maximumCachedPaths,
        implementation_->retention);
    {
        std::scoped_lock operationLock(implementation_->operationMutex);
        if (!implementation_->service.replaceProvider(binding->provider, managed))
            return failedRegion(NavigationEngineStatus::registrationFailed,
                                "ground replacement could not be published atomically");
        binding->implementation = replacement;
        binding->managed = std::move(managed);
        binding->authoritativeBounds = bounds;
        if (!implementation_->regions.replace(region, std::move(*binding)))
            return failedRegion(NavigationEngineStatus::registrationFailed,
                                "ground replacement metadata could not be published");
    }
    notifyNavigationChanged(bounds);
    return {NavigationEngineStatus::success, region, navigation_domains::ground, bounds, {}};
}

std::optional<GroundDebugSnapshot>
NavigationEngine::captureGroundDebug(NavigationRegionHandle region) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding)
        return std::nullopt;
    const auto ground =
        std::dynamic_pointer_cast<const GroundNavigationProvider>(binding->implementation);
    if (ground)
        return ground->debugSnapshot();
    const auto stream =
        std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
    return stream ? std::optional<GroundDebugSnapshot>{stream->debugSnapshot()} : std::nullopt;
}

std::optional<GroundStreamingState>
NavigationEngine::groundStreamState(NavigationRegionHandle region) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding)
        return std::nullopt;
    const auto stream =
        std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
    return stream ? std::optional<GroundStreamingState>{stream->state()} : std::nullopt;
}

std::optional<GroundField> NavigationEngine::groundInfo(NavigationRegionHandle region) const {
    if (!implementation_)
        return std::nullopt;
    const auto binding = implementation_->regions.resolve(region);
    if (!binding)
        return std::nullopt;
    const auto ground =
        std::dynamic_pointer_cast<const GroundNavigationProvider>(binding->implementation);
    if (ground)
        return ground->field();
    const auto stream =
        std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
    return stream ? std::optional<GroundField>{stream->field()} : std::nullopt;
}

} // namespace beyond_the_stars
#endif
