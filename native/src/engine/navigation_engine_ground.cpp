#include <beyond_the_stars/engine/navigation_engine.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/managed_navigation_provider.h>
    #include <beyond_the_stars/engine/navigation_engine_runtime.h>
    #include <beyond_the_stars/engine/navigation_engine_settings.h>
    #include <beyond_the_stars/engine/navigation_engine_state.h>
    #include <beyond_the_stars/engine/navigation_engine_types.h>
    #include <beyond_the_stars/engine/region_publication.h>
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/engine/temporary_obstacle_publication.h>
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
    #include <new>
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

// Caller holds operationMutex until publication: every LOD sees the same obstacle state,
// and the first visible generation already contains its obstacles or the whole build refuses.
std::optional<engine_detail::RegionRegistration>
prepareGroundSnapshot(engine_detail::NavigationEngineState& state,
                      std::shared_ptr<const TriangleSoup> snapshot,
                      Aabb bounds,
                      const GroundBuildSettings& buildSettings,
                      const GroundStreamingSettings& streamingSettings,
                      const NavigationRegionPolicy& policy,
                      GroundStreamingUpdate* outputUpdate,
                      NavigationRegionResult& failure) try {
    auto provider = std::make_shared<GroundNavigationStream>(state.retention->retainedBudget);
    const auto update = engine_detail::TemporaryObstaclePublication::synchronizeGround(
        state, *provider, *snapshot, bounds, buildSettings, streamingSettings);
    if (outputUpdate)
        *outputUpdate = update;
    if (!update) {
        failure = failedRegion(update.status == GroundStreamingStatus::budgetExceeded
                                   ? NavigationEngineStatus::budgetExceeded
                                   : NavigationEngineStatus::buildFailed,
                               update.message);
        return std::nullopt;
    }
    engine_detail::RegionRegistration result;
    result.policy = policy;
    result.binding.implementation = std::move(provider);
    result.binding.groundGeometry = std::move(snapshot);
    result.binding.groundBuildSettings = buildSettings;
    result.binding.groundStreamingSettings = streamingSettings;
    result.binding.authoritativeBounds = bounds;
    return result;
} catch (const foundation_detail::MemoryBudgetExceeded&) {
    failure = failedRegion(NavigationEngineStatus::budgetExceeded,
                           "Ground stream metadata exceeds the shared memory budget");
    if (outputUpdate) {
        outputUpdate->status = GroundStreamingStatus::budgetExceeded;
        outputUpdate->message = failure.message;
    }
    return std::nullopt;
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
    NavigationRegionResult registrationFailure;
    std::unique_lock operationLock(implementation_->operationMutex);
    auto prepared = prepareGroundSnapshot(*implementation_,
                                          std::move(snapshot),
                                          bounds,
                                          buildSettings,
                                          streamingSettings,
                                          policy,
                                          outputUpdate,
                                          registrationFailure);
    if (!prepared)
        return registrationFailure;
    auto published = engine_detail::RegionPublication::publish(
        *implementation_, std::span(&*prepared, 1), registrationFailure, std::move(operationLock));
    if (published.empty() && outputUpdate) {
        outputUpdate->status = registrationFailure.status == NavigationEngineStatus::budgetExceeded
                                   ? GroundStreamingStatus::budgetExceeded
                                   : GroundStreamingStatus::publicationFailed;
        outputUpdate->message = registrationFailure.message;
    }
    return published.empty() ? std::move(registrationFailure) : std::move(published.front());
}

NavigationGroundLodResult
NavigationEngine::buildGroundLod(const GeometryProvider& geometry,
                                 Aabb bounds,
                                 std::span<const NavigationGroundLodLevel> levels) {
    NavigationGroundLodResult result;
    try {
        if (!implementation_ || !bounds.valid() || levels.empty()) {
            result.message = "Ground LOD engine, bounds or level count is invalid";
            return result;
        }
        for (std::size_t index = 0; index < levels.size(); ++index) {
            if (!levels[index].valid()) {
                result.failedLevel = index;
                result.message = "Ground LOD level settings are invalid";
                return result;
            }
        }
        result.updates.reserve(levels.size());
        auto limit = levels.front().streaming.maximumInputTriangles;
        for (const auto& level : levels)
            limit = std::min(limit, level.streaming.maximumInputTriangles);
        GroundStreamingUpdate failure;
        result.stage = NavigationGroundLodStage::capture;
        auto snapshot = snapshotGeometry(geometry, limit, *implementation_->retention, failure);
        result.inputTriangleCount =
            snapshot ? snapshot->triangles().size() : failure.inputTriangleCount;
        if (!snapshot) {
            result.status = failure.status == GroundStreamingStatus::budgetExceeded
                                ? NavigationEngineStatus::budgetExceeded
                                : NavigationEngineStatus::buildFailed;
            result.message = std::move(failure.message);
            return result;
        }
        std::unique_lock operationLock(implementation_->operationMutex);
        std::vector<engine_detail::RegionRegistration> prepared;
        prepared.reserve(levels.size());
        NavigationRegionResult registrationFailure;
        result.stage = NavigationGroundLodStage::build;
        for (const NavigationGroundLodLevel& level : levels) {
            result.failedLevel = result.updates.size();
            result.updates.emplace_back();
            auto region = prepareGroundSnapshot(*implementation_,
                                                snapshot,
                                                bounds,
                                                level.ground,
                                                level.streaming,
                                                level.region,
                                                &result.updates.back(),
                                                registrationFailure);
            if (!region) {
                result.status = registrationFailure.status;
                result.failedLevel = result.updates.size() - 1;
                result.message = std::move(registrationFailure.message);
                return result;
            }
            prepared.push_back(std::move(*region));
        }
        result.stage = NavigationGroundLodStage::publication;
        result.failedLevel.reset();
        result.regions = engine_detail::RegionPublication::publish(
            *implementation_, prepared, registrationFailure, std::move(operationLock));
        if (result.regions.empty()) {
            result.status = registrationFailure.status;
            result.message = std::move(registrationFailure.message);
            return result;
        }
        result.status = NavigationEngineStatus::success;
        result.stage = NavigationGroundLodStage::complete;
        return result;
    } catch (const std::bad_alloc&) {
        // Publication owns rollback. Preserve phase/prefix diagnostics without allocating an
        // error message while the allocator is exhausted; the ABI supplies a static fallback.
        result.status = NavigationEngineStatus::budgetExceeded;
        result.message.clear();
        return result;
    }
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
    GroundStreamingUpdate update = engine_detail::TemporaryObstaclePublication::synchronizeGround(
        *implementation_, *stream, *geometrySnapshot, bounds, buildSettings, streamingSettings);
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
