#pragma once

#include <beyond_the_stars/engine/agents/destination_queue.h>
#include <beyond_the_stars/engine/managed_navigation_provider.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/engine/navigation_engine_scheduler.h>
#include <beyond_the_stars/engine/navigation_engine_settings.h>
#include <beyond_the_stars/engine/registry/slot_registry.h>
#include <beyond_the_stars/engine/session/navigation_service.h>
#include <beyond_the_stars/engine/world/navigation_dynamic_occlusion.h>
#include <beyond_the_stars/navigation/foundation/atomic_shared_ptr.h>
#include <beyond_the_stars/navigation/foundation/memory/budget_allocator.h>
#include <beyond_the_stars/navigation/foundation/memory/owned_budget_memory_resource.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#endif

#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace beyond_the_stars::engine_detail {

inline NavigationRegionResult failedRegion(NavigationEngineStatus status, std::string message) {
    NavigationRegionResult result;
    result.status = status;
    result.message = std::move(message);
    return result;
}

inline NavigationServiceSettings serviceSettingsFrom(const NavigationEngineSettings& settings) {
    NavigationServiceSettings result;
    result.automaticTransitions = settings.automaticTransitions;
    result.maximumDiagnosticRecords = settings.maximumDiagnosticRecords;
    return result;
}

struct RegionBinding {
    NavProviderId provider{};
    std::shared_ptr<const INavigationProvider> implementation;
    std::shared_ptr<ManagedNavigationProvider> managed;
    std::shared_ptr<Volume> mutableVolume;
#if defined(BEYONDTHESTARS_HAS_GROUND)
    // One immutable capture may back every LOD; updates replace a binding, never mutate its peers.
    std::shared_ptr<const TriangleSoup> groundGeometry;
    std::optional<GroundBuildSettings> groundBuildSettings;
    std::optional<GroundStreamingSettings> groundStreamingSettings;
#endif
    Aabb authoritativeBounds{};
};

struct AgentRuntime {
    struct GroupTrafficClock {
        const NavigationReservations* table{};
        std::uint64_t revision{};
        NavigationMoveRequestId request{};
        double attempted{};
        std::optional<double> switched;
    };
    explicit AgentRuntime(const RetainedMemoryBudget* budget = nullptr) : destinations(budget) {}

    NavigationAgentSettings settings;
    MovementControllerSettings movementSettings;
    NavigationRequestSettings requestSettings;
    runtime_detail::DestinationQueue destinations;
    Vec3 lastPosition{};
    bool hasObservation{};
    foundation_detail::AtomicSharedPtr<AsyncRequestState> asyncRequest{nullptr};
    bool pendingRepath{};
    std::uint64_t formationSlot{};
    NavigationTrafficSettings trafficSettings;
    NavigationTrafficResult trafficResult;
    NavigationMoveRequestId trafficRequest{};
    double trafficElapsed{}, trafficSinceSwitch{};
    std::optional<GroupTrafficClock> groupTrafficClock;
};

struct AgentBinding {
    NavigationAgentHandle serviceAgent;
    std::shared_ptr<AgentRuntime> runtime;
};

struct TemporaryObstacleRecord {
    explicit TemporaryObstacleRecord(foundation_detail::BudgetMemoryResource* resource)
        : volumeOcclusions(resource) {}

    Aabb bounds{};
    float stationaryTime{};
    bool integrated{};
    foundation_detail::BudgetVector<
        std::pair<NavigationRegionHandle,
                  foundation_detail::BudgetUniquePtr<NavigationDynamicOcclusion>>>
        volumeOcclusions;
};

struct NavigationEngineState {
    explicit NavigationEngineState(NavigationEngineSettings engineSettings)
        : settings(std::move(engineSettings)),
          retention(makeNavigationRetentionState(settings.maximumCachedPathBytes,
                                                 settings.maximumRetainedBytes)),
          registryMemory(retention->retainedBudget),
          service(serviceSettingsFrom(settings), retention->retainedBudget),
          regions(registryMemory.get()), agents(registryMemory.get()),
          liveRegions(registryMemory.get()), liveAgents(registryMemory.get()),
          obstacles(registryMemory.get()),
          scheduler(
              settings.workerCount, settings.maximumQueuedJobs, retention->retainedBudget.get()) {}

    NavigationEngineSettings settings;
    std::shared_ptr<NavigationRetentionState> retention;
    // Declared before borrowers; operationMutex serializes their allocations and batch teardown.
    foundation_detail::OwnedBudgetMemoryResource registryMemory;
    mutable std::mutex operationMutex;
    NavigationService service;
    std::shared_ptr<const NavigationCongestion> congestion;
    registry_detail::SlotRegistry<RegionBinding, NavigationRegionHandle> regions;
    registry_detail::SlotRegistry<AgentBinding, NavigationEngineAgentHandle> agents;
    foundation_detail::BudgetVector<NavigationRegionHandle> liveRegions;
    foundation_detail::BudgetVector<NavigationEngineAgentHandle> liveAgents;
    // Nodes and rehash buckets share registry admission under operationMutex. The resource
    // outlives this map, its owner vectors/objects and retained buckets after erase. Pending
    // voxel removals retain atomic ledger state independently and do not borrow this resource.
    // Failure preserves the previous observations.
    foundation_detail::BudgetMap<NavigationTemporaryObstacleId, TemporaryObstacleRecord> obstacles;
    std::optional<Aabb> pendingGroundRebuildBounds;
    bool groundRebuildScheduled{};
    std::atomic_uint64_t automaticRepaths;
    std::atomic_uint64_t localInvalidations;
    // Declared last so it is destroyed first and joins every job before Engine state disappears.
    NavigationEngineScheduler scheduler;
};

/// Caller holds operationMutex. The worker releases it for route search and motion fitting.
[[nodiscard]] NavigationServiceRequestSettings
captureRequestSettings(const NavigationEngineState& state,
                       const NavigationRequestSettings& settings);

/// Caller holds operationMutex.
[[nodiscard]] std::shared_ptr<AsyncRequestState>
scheduleAgentRequest(NavigationEngineState& state,
                     NavigationEngineAgentHandle agent,
                     Vec3 start,
                     Vec3 destination,
                     const NavigationRequestSettings& settings);

} // namespace beyond_the_stars::engine_detail

namespace beyond_the_stars {

struct NavigationEngine::Implementation : engine_detail::NavigationEngineState {
    explicit Implementation(NavigationEngineSettings engineSettings)
        : NavigationEngineState(std::move(engineSettings)) {}
};

} // namespace beyond_the_stars
