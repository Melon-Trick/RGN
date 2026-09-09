#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_state.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/engine/session/service_planning.h>
#include <beyond_the_stars/engine/temporary_obstacle_publication.h>
#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/navigation_shape.h>
#include <beyond_the_stars/navigation/foundation/navigation_transform.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
    #include <beyond_the_stars/world/geometry/geometry_provider.h>

    #include <functional>
    #include <limits>
#endif

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <utility>

namespace beyond_the_stars {
namespace {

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

void visitBox(const std::function<void(const Triangle&)>& visitor, Aabb bounds) {
    const Vec3 p000{bounds.min.x, bounds.min.y, bounds.min.z};
    const Vec3 p001{bounds.min.x, bounds.min.y, bounds.max.z};
    const Vec3 p010{bounds.min.x, bounds.max.y, bounds.min.z};
    const Vec3 p011{bounds.min.x, bounds.max.y, bounds.max.z};
    const Vec3 p100{bounds.max.x, bounds.min.y, bounds.min.z};
    const Vec3 p101{bounds.max.x, bounds.min.y, bounds.max.z};
    const Vec3 p110{bounds.max.x, bounds.max.y, bounds.min.z};
    const Vec3 p111{bounds.max.x, bounds.max.y, bounds.max.z};
    const auto face = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
        visitor({a, b, c});
        visitor({a, c, d});
    };
    face(p000, p100, p110, p010);
    face(p001, p011, p111, p101);
    face(p000, p001, p101, p100);
    face(p010, p110, p111, p011);
    face(p000, p010, p011, p001);
    face(p100, p101, p111, p110);
}

// Borrowed only during synchronous partitioning under operationMutex. Generated boxes flow
// directly into the stream's bounded capture, without another materialized source-sized copy.
class GroundObstacleGeometry final : public GeometryProvider {
public:
    GroundObstacleGeometry(const engine_detail::NavigationEngineState& state,
                           const GeometryProvider& source,
                           Aabb bounds)
        : state_(state), source_(source), bounds_(bounds) {}

    void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const override {
        visitGeometryTriangles(source_, visitor);
        for (const auto& [id, obstacle] : state_.obstacles) {
            static_cast<void>(id);
            const Aabb geometryBounds =
                padded(obstacle.bounds, state_.settings.temporaryObstacles.geometryPadding);
            if (obstacle.integrated && geometryBounds.intersects(bounds_))
                visitBox(visitor, geometryBounds);
        }
    }

private:
    const engine_detail::NavigationEngineState& state_;
    const GeometryProvider& source_;
    Aabb bounds_;
};

bool rebuildAffectedGround(engine_detail::NavigationEngineState& state, Aabb changedBounds) {
    bool complete = true;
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
        const auto update = engine_detail::TemporaryObstaclePublication::synchronizeGround(
            state,
            *stream,
            *binding->groundGeometry,
            binding->authoritativeBounds,
            *binding->groundBuildSettings,
            *binding->groundStreamingSettings);
        // A returned refusal is as retryable as an exception. Keep processing other regions;
        // successful publications remain valid and their unchanged geometry is reused on retry.
        complete &= static_cast<bool>(update);
    }
    return complete;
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

void invalidateNavigationLocked(engine_detail::NavigationEngineState& state,
                                Aabb changedBounds,
                                bool recordMetric) {
    bool affectedRegion = false;
    for (const NavigationRegionHandle handle : state.liveRegions) {
        const auto binding = state.regions.resolve(handle);
        if (binding && binding->managed && binding->authoritativeBounds.intersects(changedBounds)) {
            affectedRegion = true;
            binding->managed->invalidate(changedBounds);
        }
    }
    for (const NavigationEngineAgentHandle handle : state.liveAgents) {
        const auto binding = state.agents.resolve(handle);
        if (!binding || !binding->runtime || binding->runtime->destinations.empty())
            continue;
        const auto request = binding->runtime->asyncRequest.load(std::memory_order_acquire);
        if (affectedRegion && request && !request->ready()) {
            // An unpublished query has no corridor to intersect yet. Conservatively retire it
            // after changes in a registered region; its late result fails the identity guard.
            // Keep intent and recovery settings so update() can dispatch a fresh request.
            static_cast<void>(request->cancel());
            binding->runtime->asyncRequest.store({}, std::memory_order_release);
            binding->runtime->pendingRepath = true;
        } else if (engine_detail::ServicePlanning::routeIntersects(
                       state.service, binding->serviceAgent, changedBounds))
            binding->runtime->pendingRepath = true;
    }
    if (recordMetric)
        state.localInvalidations.fetch_add(1, std::memory_order_relaxed);
}

#if defined(BEYONDTHESTARS_HAS_GROUND)
// Called under operationMutex. Preserve dirty work on failure so the next invalidation can retry;
// neither queue refusal nor a failed rebuild may permanently latch groundRebuildScheduled.
void executeGroundRebuildLocked(engine_detail::NavigationEngineState& state) {
    state.groundRebuildScheduled = false;
    if (!state.pendingGroundRebuildBounds)
        return;
    const Aabb dirtyBounds = *state.pendingGroundRebuildBounds;
    const bool complete = rebuildAffectedGround(state, dirtyBounds);
    invalidateNavigationLocked(state, dirtyBounds, false);
    if (complete)
        state.pendingGroundRebuildBounds.reset();
}

void scheduleGroundRebuild(engine_detail::NavigationEngineState& state,
                           std::optional<Aabb> changedBounds = std::nullopt) {
    std::scoped_lock operationLock(state.operationMutex);
    if (changedBounds && hasAffectedGround(state, *changedBounds))
        state.pendingGroundRebuildBounds =
            state.pendingGroundRebuildBounds
                ? merged(*state.pendingGroundRebuildBounds, *changedBounds)
                : *changedBounds;
    // Retry only on a host observation/invalidation, never by requeueing ourselves in a loop.
    // A new notification outside Ground must not discard or prevent older dirty work.
    if (!state.pendingGroundRebuildBounds)
        return;
    if (state.groundRebuildScheduled)
        return;
    const int priority = localRebuildPriority(state, *state.pendingGroundRebuildBounds);
    const bool accepted = state.scheduler.submitDetached(priority, [&state] {
        std::scoped_lock lock(state.operationMutex);
        executeGroundRebuildLocked(state);
    });
    state.groundRebuildScheduled = accepted;
    if (!accepted)
        executeGroundRebuildLocked(state);
}
#endif

} // namespace

#if defined(BEYONDTHESTARS_HAS_GROUND)
GroundStreamingUpdate engine_detail::TemporaryObstaclePublication::synchronizeGround(
    const NavigationEngineState& state,
    const GroundNavigationStream& stream,
    const GeometryProvider& source,
    Aabb bounds,
    const GroundBuildSettings& build,
    const GroundStreamingSettings& streaming) {
    const bool hasObstacles = std::ranges::any_of(state.obstacles, [&](const auto& entry) {
        return entry.second.integrated
               && padded(entry.second.bounds, state.settings.temporaryObstacles.geometryPadding)
                      .intersects(bounds);
    });
    if (!hasObstacles)
        return stream.synchronize(source, bounds, build, streaming);
    const GroundObstacleGeometry combined(state, source, bounds);
    return stream.synchronize(combined, bounds, build, streaming);
}
#endif

bool engine_detail::TemporaryObstaclePublication::replace(NavigationEngineState& state,
                                                          TemporaryObstacleRecord& obstacle,
                                                          Aabb requestedBounds,
                                                          bool integrated) {
    const bool hadOwners = !obstacle.volumeOcclusions.empty();
    if (!integrated && !hadOwners)
        return false;
    const Aabb bounds = padded(requestedBounds, state.settings.temporaryObstacles.geometryPadding);
    // Reobserving unchanged geometry must not rerasterize, churn revisions or force repaths.
    // Check region identity as well: a newly streamed/replaced Volume still needs this obstacle.
    if (integrated && obstacle.integrated && requestedBounds.min == obstacle.bounds.min
        && requestedBounds.max == obstacle.bounds.max) {
        std::size_t matches{};
        bool identical = true;
        for (const auto handle : state.liveRegions) {
            const auto binding = state.regions.resolve(handle);
            if (!binding || !binding->mutableVolume
                || !binding->authoritativeBounds.intersects(bounds))
                continue;
            const auto found =
                std::ranges::find_if(obstacle.volumeOcclusions, [&](const auto& owner) {
                    return owner.first == handle && owner.second->volume_ == binding->mutableVolume;
                });
            if (found == obstacle.volumeOcclusions.end()) {
                identical = false;
                break;
            }
            ++matches;
        }
        if (identical && matches == obstacle.volumeOcclusions.size())
            return false;
    }
    // Prepare against the same resource as retained owners: old/new vectors and objects
    // coexist until publication, and every admitted byte is returned if preparation throws.
    // Equal allocators make the final swap non-allocating. Deeper voxel/removal storage has
    // its own atomic ledger allocator, because that storage can outlive this registry resource.
    auto* resource = obstacle.volumeOcclusions.get_allocator().resource();
    foundation_detail::BudgetVector<NavigationDynamicOcclusion::Replacement> updates(resource);
    updates.reserve(obstacle.volumeOcclusions.size());
    for (const auto& [handle, owner] : obstacle.volumeOcclusions) {
        static_cast<void>(handle);
        updates.emplace_back(owner.get());
    }
    decltype(obstacle.volumeOcclusions) preparedOwners(resource);
    const NavigationShape shape = NavigationShape::orientedBox((bounds.max - bounds.min) * 0.5F);
    NavigationTransform transform;
    transform.translation = (bounds.min + bounds.max) * 0.5F;
    if (integrated) {
        for (const NavigationRegionHandle handle : state.liveRegions) {
            const auto binding = state.regions.resolve(handle);
            if (!binding || !binding->mutableVolume
                || !binding->authoritativeBounds.intersects(bounds))
                continue;
            auto owner = foundation_detail::makeBudgetUnique<NavigationDynamicOcclusion>(
                resource, binding->mutableVolume, state.retention->retainedBudget.get());
            auto voxels = owner->rasterize(
                shape, transform, NavigationDynamicOcclusion::defaultMaximumVoxelTests);
            if (!voxels)
                throw std::runtime_error("temporary obstacle voxelization refused");
            updates.push_back({owner.get(), std::move(*voxels)});
            preparedOwners.emplace_back(handle, std::move(owner));
        }
    }
    if (!NavigationDynamicOcclusion::publish(updates))
        throw std::runtime_error("temporary obstacle ownership is inconsistent");
    obstacle.volumeOcclusions.swap(preparedOwners);
    return hadOwners || !obstacle.volumeOcclusions.empty();
}

void NavigationEngine::notifyNavigationChanged(Aabb changedBounds) {
    if (!implementation_ || !changedBounds.valid())
        return;
    {
        std::scoped_lock operationLock(implementation_->operationMutex);
        invalidateNavigationLocked(*implementation_, changedBounds, true);
    }
#if defined(BEYONDTHESTARS_HAS_GROUND)
    scheduleGroundRebuild(*implementation_);
#endif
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
        const auto [entry, inserted] = implementation_->obstacles.try_emplace(
            observation.id, implementation_->registryMemory.get());
        auto& record = entry->second;
        const bool boundsChanged = !inserted && record.bounds.valid()
                                   && (record.bounds.min != observation.bounds.min
                                       || record.bounds.max != observation.bounds.max);
        if (!inserted && record.bounds.valid()) {
            changedBounds.min.x = std::min(changedBounds.min.x, record.bounds.min.x);
            changedBounds.min.y = std::min(changedBounds.min.y, record.bounds.min.y);
            changedBounds.min.z = std::min(changedBounds.min.z, record.bounds.min.z);
            changedBounds.max.x = std::max(changedBounds.max.x, record.bounds.max.x);
            changedBounds.max.y = std::max(changedBounds.max.y, record.bounds.max.y);
            changedBounds.max.z = std::max(changedBounds.max.z, record.bounds.max.z);
        }
        const bool moving =
            !observation.enabled || observation.speed > settings.stationarySpeedThreshold;
        const float stationaryTime =
            moving ? 0.0F : record.stationaryTime + observation.deltaSeconds;
        const bool integrated =
            !moving && (record.integrated || stationaryTime >= settings.stationarySeconds);
        navigationChanged = record.integrated != integrated || (integrated && boundsChanged);
        try {
            navigationChanged = engine_detail::TemporaryObstaclePublication::replace(
                                    *implementation_, record, observation.bounds, integrated)
                                || navigationChanged;
        } catch (...) {
            // A newly admitted map node has no prior observation to retain. Existing records
            // keep their timer, bounds, integration state and owners when preparation fails.
            if (inserted)
                implementation_->obstacles.erase(entry);
            throw;
        }
        record.bounds = observation.bounds;
        record.stationaryTime = stationaryTime;
        record.integrated = integrated;
        state = !observation.enabled ? NavigationTemporaryObstacleState::absent
                                     : (integrated ? NavigationTemporaryObstacleState::integrated
                                                   : NavigationTemporaryObstacleState::observing);
        if (navigationChanged) {
            // Dirty work follows generated geometry, including the old and new padding.
            // A raw observation can be outside a region while its box margin blocks a route.
            changedBounds = padded(changedBounds, settings.geometryPadding);
            invalidateNavigationLocked(*implementation_, changedBounds, true);
        }
    }
#if defined(BEYONDTHESTARS_HAS_GROUND)
    scheduleGroundRebuild(*implementation_,
                          navigationChanged ? std::optional(changedBounds) : std::nullopt);
#endif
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
        static_cast<void>(engine_detail::TemporaryObstaclePublication::replace(
            *implementation_, found->second, changedBounds, false));
        implementation_->obstacles.erase(found);
        if (integrated) {
            changedBounds =
                padded(changedBounds, implementation_->settings.temporaryObstacles.geometryPadding);
            invalidateNavigationLocked(*implementation_, changedBounds, true);
        }
    }
    if (integrated) {
#if defined(BEYONDTHESTARS_HAS_GROUND)
        scheduleGroundRebuild(*implementation_, changedBounds);
#endif
    }
    return true;
}

} // namespace beyond_the_stars
