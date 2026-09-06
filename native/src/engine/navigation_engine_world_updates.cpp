#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/world/geometry/triangle_soup.h>

    #include <limits>
#endif

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace beyond_the_stars {
namespace {

bool pathIntersects(const Path& path, const Aabb& bounds) noexcept {
    if (!bounds.valid() || path.points.empty())
        return false;
    if (path.points.size() == 1)
        return bounds.contains(path.points.front().position);
    for (std::size_t index = 1; index < path.points.size(); ++index) {
        const Vec3 first = path.points[index - 1].position;
        const Vec3 second = path.points[index].position;
        const Aabb segment{
            {std::min(first.x, second.x), std::min(first.y, second.y), std::min(first.z, second.z)},
            {std::max(first.x, second.x),
             std::max(first.y, second.y),
             std::max(first.z, second.z)}};
        if (segment.intersects(bounds))
            return true;
    }
    return false;
}

Aabb padded(Aabb bounds, float amount) noexcept {
    const Vec3 padding{amount, amount, amount};
    return {bounds.min - padding, bounds.max + padding};
}

#if defined(BEYONDTHESTARS_HAS_GROUND)
Aabb merged(Aabb first, Aabb second) noexcept {
    return {{std::min(first.min.x, second.min.x),
             std::min(first.min.y, second.min.y),
             std::min(first.min.z, second.min.z)},
            {std::max(first.max.x, second.max.x),
             std::max(first.max.y, second.max.y),
             std::max(first.max.z, second.max.z)}};
}

float distanceToBounds(Vec3 point, Aabb bounds) noexcept {
    const auto axisDistance = [](float value, float minimum, float maximum) {
        return value < minimum ? minimum - value : (value > maximum ? value - maximum : 0.0F);
    };
    const float x = axisDistance(point.x, bounds.min.x, bounds.max.x);
    const float y = axisDistance(point.y, bounds.min.y, bounds.max.y);
    const float z = axisDistance(point.z, bounds.min.z, bounds.max.z);
    return std::sqrt(x * x + y * y + z * z);
}

int localRebuildPriority(const engine_detail::NavigationEngineState& state,
                         Aabb changedBounds) noexcept {
    float nearest = std::numeric_limits<float>::infinity();
    for (const NavigationEngineAgentHandle handle : state.liveAgents) {
        const auto binding = state.agents.resolve(handle);
        if (binding && binding->runtime)
            nearest =
                std::min(nearest, distanceToBounds(binding->runtime->lastPosition, changedBounds));
    }
    const float proximity =
        std::isfinite(nearest)
            ? std::clamp(1.0F - nearest / state.settings.nearAgentDistance, 0.0F, 1.0F)
            : 0.0F;
    const int boost = static_cast<int>(
        std::lround(proximity * static_cast<float>(state.settings.nearAgentPriorityBoost)));
    return state.settings.localRebuildPriority + boost;
}

void appendBox(std::vector<Triangle>& triangles, Aabb bounds) {
    const Vec3 p000{bounds.min.x, bounds.min.y, bounds.min.z};
    const Vec3 p001{bounds.min.x, bounds.min.y, bounds.max.z};
    const Vec3 p010{bounds.min.x, bounds.max.y, bounds.min.z};
    const Vec3 p011{bounds.min.x, bounds.max.y, bounds.max.z};
    const Vec3 p100{bounds.max.x, bounds.min.y, bounds.min.z};
    const Vec3 p101{bounds.max.x, bounds.min.y, bounds.max.z};
    const Vec3 p110{bounds.max.x, bounds.max.y, bounds.min.z};
    const Vec3 p111{bounds.max.x, bounds.max.y, bounds.max.z};
    const auto face = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
        triangles.push_back({a, b, c});
        triangles.push_back({a, c, d});
    };
    face(p000, p100, p110, p010);
    face(p001, p011, p111, p101);
    face(p000, p001, p101, p100);
    face(p010, p110, p111, p011);
    face(p000, p010, p011, p001);
    face(p100, p101, p111, p110);
}

void rebuildAffectedGround(engine_detail::NavigationEngineState& state, Aabb changedBounds) {
    for (const NavigationRegionHandle handle : state.liveRegions) {
        auto binding = state.regions.resolve(handle);
        if (!binding || !binding->groundGeometry || !binding->groundBuildSettings
            || !binding->groundStreamingSettings
            || !binding->authoritativeBounds.intersects(changedBounds))
            continue;
        const auto stream =
            std::dynamic_pointer_cast<const GroundNavigationStream>(binding->implementation);
        if (!stream)
            continue;
        std::vector<Triangle> geometry = binding->groundGeometry->triangles();
        for (const auto& [id, obstacle] : state.obstacles) {
            static_cast<void>(id);
            if (obstacle.integrated && obstacle.bounds.intersects(binding->authoritativeBounds))
                appendBox(
                    geometry,
                    padded(obstacle.bounds, state.settings.temporaryObstacles.geometryPadding));
        }
        static_cast<void>(stream->synchronize(TriangleSoup(std::move(geometry)),
                                              binding->authoritativeBounds,
                                              *binding->groundBuildSettings,
                                              *binding->groundStreamingSettings));
    }
}

bool hasAffectedGround(const engine_detail::NavigationEngineState& state, Aabb changedBounds) {
    return std::ranges::any_of(state.liveRegions, [&](NavigationRegionHandle handle) {
        const auto binding = state.regions.resolve(handle);
        return binding && binding->groundGeometry && binding->groundBuildSettings
               && binding->groundStreamingSettings
               && binding->authoritativeBounds.intersects(changedBounds);
    });
}
#endif

void integrateVolumeObstacle(engine_detail::NavigationEngineState& state,
                             engine_detail::TemporaryObstacleRecord& obstacle) {
    obstacle.volumeOcclusions.clear();
    const Aabb bounds = padded(obstacle.bounds, state.settings.temporaryObstacles.geometryPadding);
    const Vec3 halfExtents = (bounds.max - bounds.min) * 0.5F;
    const NavigationShape shape = NavigationShape::orientedBox(halfExtents);
    NavigationTransform transform;
    transform.translation = (bounds.min + bounds.max) * 0.5F;
    for (const NavigationRegionHandle handle : state.liveRegions) {
        const auto binding = state.regions.resolve(handle);
        if (!binding || !binding->mutableVolume || !binding->authoritativeBounds.intersects(bounds))
            continue;
        auto occlusion = std::make_unique<NavigationDynamicOcclusion>(binding->mutableVolume);
        if (occlusion->updateShape(shape, transform))
            obstacle.volumeOcclusions.emplace_back(handle, std::move(occlusion));
    }
}

void invalidateNavigationLocked(engine_detail::NavigationEngineState& state,
                                Aabb changedBounds,
                                bool recordMetric) {
    for (const NavigationRegionHandle handle : state.liveRegions) {
        const auto binding = state.regions.resolve(handle);
        if (binding && binding->managed && binding->authoritativeBounds.intersects(changedBounds))
            binding->managed->invalidate(changedBounds);
    }
    for (const NavigationEngineAgentHandle handle : state.liveAgents) {
        const auto binding = state.agents.resolve(handle);
        if (!binding || !binding->runtime)
            continue;
        const auto route = state.service.route(binding->serviceAgent);
        if (route && pathIntersects(route->query.path, changedBounds))
            binding->runtime->pendingRepath = true;
    }
    if (recordMetric)
        state.localInvalidations.fetch_add(1, std::memory_order_relaxed);
}

#if defined(BEYONDTHESTARS_HAS_GROUND)
void scheduleGroundRebuild(engine_detail::NavigationEngineState& state, Aabb changedBounds) {
    std::scoped_lock operationLock(state.operationMutex);
    if (!hasAffectedGround(state, changedBounds))
        return;
    state.pendingGroundRebuildBounds =
        state.pendingGroundRebuildBounds ? merged(*state.pendingGroundRebuildBounds, changedBounds)
                                         : changedBounds;
    if (state.groundRebuildScheduled)
        return;
    state.groundRebuildScheduled = true;
    const int priority = localRebuildPriority(state, *state.pendingGroundRebuildBounds);
    const bool accepted = state.scheduler.submitDetached(priority, [&state] {
        std::scoped_lock lock(state.operationMutex);
        if (!state.pendingGroundRebuildBounds) {
            state.groundRebuildScheduled = false;
            return;
        }
        const Aabb dirtyBounds = *state.pendingGroundRebuildBounds;
        state.pendingGroundRebuildBounds.reset();
        rebuildAffectedGround(state, dirtyBounds);
        // Queries may have populated the cache while this job was queued.
        invalidateNavigationLocked(state, dirtyBounds, false);
        state.groundRebuildScheduled = false;
    });
    if (!accepted) {
        const Aabb dirtyBounds = *state.pendingGroundRebuildBounds;
        state.pendingGroundRebuildBounds.reset();
        rebuildAffectedGround(state, dirtyBounds);
        invalidateNavigationLocked(state, dirtyBounds, false);
        state.groundRebuildScheduled = false;
    }
}
#endif

} // namespace

void NavigationEngine::notifyNavigationChanged(Aabb changedBounds) {
    if (!implementation_ || !changedBounds.valid())
        return;
    std::scoped_lock operationLock(implementation_->operationMutex);
    invalidateNavigationLocked(*implementation_, changedBounds, true);
}

NavigationEngineCacheStats NavigationEngine::cacheStats() const noexcept {
    NavigationEngineCacheStats result;
    if (!implementation_)
        return result;
    std::scoped_lock operationLock(implementation_->operationMutex);
    for (const NavigationRegionHandle handle : implementation_->liveRegions) {
        const auto binding = implementation_->regions.resolve(handle);
        if (!binding || !binding->managed)
            continue;
        const auto child = binding->managed->cacheStats();
        result.hits += child.hits;
        result.misses += child.misses;
        result.evictions += child.evictions;
        result.invalidations += child.invalidations;
    }
    // Separately sampled regional payloads could double-count a concurrent eviction/admission.
    std::scoped_lock budgetLock(implementation_->retention->mutex);
    result.entries = implementation_->retention->retainedEntries;
    result.retainedBytes = implementation_->retention->retainedBytes;
    return result;
}

NavigationEngineRuntimeStats NavigationEngine::runtimeStats() const noexcept {
    NavigationEngineRuntimeStats result;
    if (!implementation_)
        return result;
    const auto scheduler = implementation_->scheduler.stats();
    result.queuedJobs = scheduler.queued;
    result.runningJobs = scheduler.running;
    result.submittedJobs = scheduler.submitted;
    result.completedJobs = scheduler.completed;
    result.cancelledJobs = scheduler.cancelled;
    result.automaticRepaths = implementation_->automaticRepaths.load(std::memory_order_relaxed);
    result.localInvalidations = implementation_->localInvalidations.load(std::memory_order_relaxed);
    result.cache = cacheStats();
    result.retainedPayloadBytes = implementation_->retention->retainedBudget->used();
    return result;
}

NavigationTemporaryObstacleState NavigationEngine::observeTemporaryObstacle(
    const NavigationTemporaryObstacleObservation& observation) {
    if (!implementation_ || !observation.valid())
        return NavigationTemporaryObstacleState::absent;
    const auto settings = implementation_->settings.temporaryObstacles;
    bool navigationChanged{};
    Aabb changedBounds = observation.bounds;
    NavigationTemporaryObstacleState state = NavigationTemporaryObstacleState::observing;
    {
        std::scoped_lock operationLock(implementation_->operationMutex);
        auto& record = implementation_->obstacles[observation.id];
        const bool boundsChanged = record.bounds.valid()
                                   && (record.bounds.min != observation.bounds.min
                                       || record.bounds.max != observation.bounds.max);
        if (record.bounds.valid()) {
            changedBounds.min.x = std::min(changedBounds.min.x, record.bounds.min.x);
            changedBounds.min.y = std::min(changedBounds.min.y, record.bounds.min.y);
            changedBounds.min.z = std::min(changedBounds.min.z, record.bounds.min.z);
            changedBounds.max.x = std::max(changedBounds.max.x, record.bounds.max.x);
            changedBounds.max.y = std::max(changedBounds.max.y, record.bounds.max.y);
            changedBounds.max.z = std::max(changedBounds.max.z, record.bounds.max.z);
        }
        record.bounds = observation.bounds;
        if (!observation.enabled || observation.speed > settings.stationarySpeedThreshold) {
            navigationChanged = record.integrated;
            record.integrated = false;
            record.stationaryTime = 0.0F;
            record.volumeOcclusions.clear();
            if (!observation.enabled)
                state = NavigationTemporaryObstacleState::absent;
        } else {
            record.stationaryTime += observation.deltaSeconds;
            if (!record.integrated && record.stationaryTime >= settings.stationarySeconds) {
                record.integrated = true;
                navigationChanged = true;
            }
            if (record.integrated) {
                navigationChanged = navigationChanged || boundsChanged;
                integrateVolumeObstacle(*implementation_, record);
                state = NavigationTemporaryObstacleState::integrated;
            }
        }
    }
    if (navigationChanged) {
        notifyNavigationChanged(changedBounds);
#if defined(BEYONDTHESTARS_HAS_GROUND)
        scheduleGroundRebuild(*implementation_, changedBounds);
#endif
    }
    return state;
}

bool NavigationEngine::removeTemporaryObstacle(NavigationTemporaryObstacleId obstacle) {
    if (!implementation_ || obstacle == 0)
        return false;
    Aabb changedBounds{};
    bool integrated{};
    {
        std::scoped_lock operationLock(implementation_->operationMutex);
        const auto found = implementation_->obstacles.find(obstacle);
        if (found == implementation_->obstacles.end())
            return false;
        changedBounds = found->second.bounds;
        integrated = found->second.integrated;
        implementation_->obstacles.erase(found);
    }
    if (integrated) {
        notifyNavigationChanged(changedBounds);
#if defined(BEYONDTHESTARS_HAS_GROUND)
        scheduleGroundRebuild(*implementation_, changedBounds);
#endif
    }
    return true;
}

} // namespace beyond_the_stars
