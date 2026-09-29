#pragma once
#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

// IWYU pragma: begin_exports

#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/navigation_engine.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/i_navigation_provider.h>
#include <beyond_the_stars/planning/core/navigation_planner.h>
#if defined(BEYONDTHESTARS_HAS_GROUND)
    #include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#endif
#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/world/navigation_modifier_system.h>
#include <beyond_the_stars/engine/world/volume_registry.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/motion/trajectory/navigation_trajectory.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <string_view>
#include <utility>

// IWYU pragma: end_exports

struct BtsRetainedBudget {
    std::shared_ptr<beyond_the_stars::RetainedMemoryBudget> value;
};

/// Shared read access to a live Volume or a captured provider generation.
struct BtsSpatialQueries {
    std::shared_ptr<const beyond_the_stars::Volume> value;
};

struct BtsSmoothingStrategy {
    std::shared_ptr<const beyond_the_stars::SmoothingStrategy> value;
};

struct BtsNavigationEventStream {
    std::shared_ptr<beyond_the_stars::NavigationEventStream> value;
};
struct BtsNavigationQueryObserver {
    std::shared_ptr<beyond_the_stars::NavigationQueryObserver> value;
};

struct BtsNavigationQueryPolicy {
    std::shared_ptr<const beyond_the_stars::NavigationQueryPolicy> value;
};

struct BtsNavigationProvider {
    std::shared_ptr<const beyond_the_stars::INavigationProvider> value;
};

struct BtsNavigationVolume {
    std::shared_ptr<beyond_the_stars::Volume> value;
};

struct BtsNavigationInspection {
    beyond_the_stars::NavigationInspection value;
};
struct BtsRetainedConstraint {
    std::shared_ptr<const beyond_the_stars::TrajectoryConstraint> value;
};
struct BtsNavigationPath {
    beyond_the_stars::Path value;
};

struct BtsNavigationModifiers {
    std::shared_ptr<beyond_the_stars::NavigationModifierSystem> value;
};

struct BtsNavigationWorld {
    std::shared_ptr<beyond_the_stars::VolumeRegistry> value{
        std::make_shared<beyond_the_stars::VolumeRegistry>()};
};

struct BtsNavigationSnapshot {
    std::shared_ptr<const beyond_the_stars::NavigationSnapshot> value;
};

struct BtsNavigationScheduler {
    std::shared_ptr<beyond_the_stars::NavigationQueryScheduler> value;
};

struct BtsNavigationQuery {
    beyond_the_stars::NavigationQueryHandle value;
};

struct BtsNavigationTrajectory {
    beyond_the_stars::NavigationTrajectory value;
};

struct BtsMotionPlan {
    beyond_the_stars::MotionPlan value;
};

struct BtsNavigationAction {
    beyond_the_stars::NavigationPendingAction value;
};

struct BtsMovementController {
    std::unique_ptr<beyond_the_stars::MovementController> value;
};

struct BtsGroundNavigation {
#if defined(BEYONDTHESTARS_HAS_GROUND)
    std::shared_ptr<beyond_the_stars::GroundNavigationProvider> value;
#endif
};

struct BtsGroundDebugSnapshot {
#if defined(BEYONDTHESTARS_HAS_GROUND)
    beyond_the_stars::GroundDebugSnapshot value;
#endif
};

struct BtsNavigationEngine {
    std::unique_ptr<beyond_the_stars::NavigationEngine> value;
};

struct BtsNavigationEngineRequest {
    beyond_the_stars::NavigationEngineRequest value;
};

namespace beyond_the_stars::ffi_detail {

inline constexpr std::size_t legacyVersionInfoSize = offsetof(BtsNativeVersionInfo, product_major);
inline constexpr std::size_t legacyPathQuerySize =
    offsetof(BtsNavigationPathQuery, preferred_clearance);

#define BTS_FFI_SIZE_THROUGH(type, member) (offsetof(type, member) + sizeof(decltype(type::member)))

inline constexpr std::size_t errorInfoSize = BTS_FFI_SIZE_THROUGH(BtsErrorInfo, message);
inline constexpr std::size_t volumeCreateInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationVolumeCreateInfo, maximum_propagated_distance);
inline constexpr std::size_t agentProfileSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationAgentProfile, move_only_in_facing_direction);
inline constexpr std::size_t pathPointInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationPathPointInfo, point);
inline constexpr std::size_t pathInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationPathInfo, line_of_sight_checks);
inline constexpr std::size_t worldCreateInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationWorldCreateInfo, struct_version);
inline constexpr std::size_t snapshotInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationSnapshotInfo, volume_count);
inline constexpr std::size_t schedulerCreateInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationSchedulerCreateInfo, maximum_queued_queries);
inline constexpr std::size_t schedulerStatsSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationSchedulerStats, total_execution_nanoseconds);
inline constexpr std::size_t asyncQuerySize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationAsyncQuery, maximum_runtime_milliseconds);
inline constexpr std::size_t trajectorySettingsSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationTrajectorySettings, maximum_repair_iterations);
inline constexpr std::size_t trajectoryInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationTrajectoryInfo, volume_revision);
inline constexpr std::size_t trajectorySampleSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationTrajectorySample, segment);
inline constexpr std::size_t movementSettingsSize =
    BTS_FFI_SIZE_THROUGH(BtsMovementControllerSettings, slowdown_distance);
inline constexpr std::size_t movementStateSize = BTS_FFI_SIZE_THROUGH(BtsMovementState, up);
inline constexpr std::size_t movementCommandSize = BTS_FFI_SIZE_THROUGH(BtsMovementCommand, valid);
inline constexpr std::size_t movementProgressSize =
    BTS_FFI_SIZE_THROUGH(BtsMovementProgress, status);
inline constexpr std::size_t groundSettingsSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundNavigationSettings, maximum_straight_path_points);
inline constexpr std::size_t groundStreamingSettingsSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundStreamingSettings, asynchronous_refinement);
inline constexpr std::size_t groundStreamingUpdateSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundStreamingUpdate, total_nanoseconds);
inline constexpr std::size_t groundStreamingStateSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundStreamingState, refinement_status);
inline constexpr std::size_t groundInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundNavigationInfo, polygon_count);
inline constexpr std::size_t groundDebugInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundDebugSnapshotInfo, corridor_polygon_count);
inline constexpr std::size_t groundDebugTileSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundDebugTile, polygon_count);
inline constexpr std::size_t groundDebugPolygonSize =
    BTS_FFI_SIZE_THROUGH(BtsGroundDebugPolygon, area);
inline constexpr std::size_t groundDebugLinkSize = BTS_FFI_SIZE_THROUGH(BtsGroundDebugLink, flags);
inline constexpr std::size_t engineCreateInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationEngineCreateInfo, maximum_diagnostic_records);
inline constexpr std::size_t surfaceSettingsSize =
    BTS_FFI_SIZE_THROUGH(BtsSurfaceNavigationSettings, maximum_edges);
inline constexpr std::size_t engineRegionInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationEngineRegionInfo, bounds);
inline constexpr std::size_t navigationConnectionSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationConnection, guide_point_count);
inline constexpr std::size_t engineStartInfoSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationEngineStartInfo, path_status);
inline constexpr std::size_t engineFrameSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationEngineFrame, has_transition);
inline constexpr std::size_t engineRuntimeStatsSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationEngineRuntimeStats, cache_invalidations);
inline constexpr std::size_t temporaryObstacleObservationSize =
    BTS_FFI_SIZE_THROUGH(BtsNavigationTemporaryObstacleObservation, enabled);

#undef BTS_FFI_SIZE_THROUGH

template <typename Structure>
[[nodiscard]] bool validStructure(const Structure* value, std::size_t minimumSize) noexcept {
    return value && value->struct_size >= minimumSize
           && value->struct_version == BTS_NATIVE_STRUCT_VERSION_1;
}

template <typename Structure>
[[nodiscard]] bool
hasField(const Structure* value, std::size_t offset, std::size_t fieldSize) noexcept {
    return value && offset <= value->struct_size && fieldSize <= value->struct_size - offset;
}

[[nodiscard]] BtsNavigationStatus fail(BtsNavigationStatus status,
                                       std::string_view message) noexcept;
[[nodiscard]] BtsNavigationStatus protectFailure(BtsNavigationStatus status,
                                                 std::string_view message) noexcept;
[[nodiscard]] BtsNavigationStatus copyLastError(BtsErrorInfo* error) noexcept;

template <typename Callable>
BtsNavigationStatus protect(Callable&& callable) noexcept {
    try {
        return std::forward<Callable>(callable)();
    } catch (const std::bad_alloc&) {
        return protectFailure(BTS_NAVIGATION_OUT_OF_MEMORY, "allocation failed");
    } catch (const NavigationComputeNotSupported& error) {
        return protectFailure(BTS_NAVIGATION_NOT_SUPPORTED, error.what());
    } catch (...) {
        return protectFailure(BTS_NAVIGATION_INTERNAL_ERROR, "unexpected native exception");
    }
}

[[nodiscard]] Vec3 convert(BtsVec3 value) noexcept;
[[nodiscard]] BtsVec3 convert(Vec3 value) noexcept;
/// Shared, prefix-safe decoder for both standalone controller and Engine observations.
[[nodiscard]] MovementState convertMovementState(const BtsMovementState& state) noexcept;
void copyMovementState(const MovementState& state, BtsMovementState& output) noexcept;
[[nodiscard]] BtsPathPoint convert(const PathPoint& point) noexcept;
void copyMovement(const MovementCommand& command, BtsMovementCommand& output);
void writeTrajectorySample(BtsNavigationTrajectorySample& output,
                           const NavigationTrajectorySample& sample) noexcept;
[[nodiscard]] std::optional<SearchAlgorithm>
convertAlgorithm(BtsNavigationSearchAlgorithm algorithm) noexcept;
[[nodiscard]] std::optional<QueryOptions>
convertQuery(const BtsNavigationPathQuery* query) noexcept;
inline void applyTraversalCosts(QueryOptions& options,
                                const BtsNavigationTraversalCosts& costs) noexcept {
    options.traversal.slopeWeight = costs.slope_weight;
    options.traversal.actionWeight = costs.action_weight;
}
[[nodiscard]] float maximumInterVolumeGap(const BtsNavigationPathQuery* query) noexcept;
[[nodiscard]] BtsNavigationStatus pathStatus(const PathResult& result) noexcept;
[[nodiscard]] BtsNavigationStatus createPath(PathResult result,
                                             BtsNavigationPath** outputPath) noexcept;
[[nodiscard]] std::optional<NavigationTrajectorySettings>
convertTrajectorySettings(const BtsNavigationTrajectorySettings* settings) noexcept;
[[nodiscard]] std::optional<SmoothingSettings>
convertSmoothingSettings(const BtsSmoothingSettings* policy) noexcept;
[[nodiscard]] std::optional<NavigationAgentProfile>
convertAgentProfile(const BtsNavigationAgentProfile* profile);
[[nodiscard]] std::optional<MovementControllerSettings>
convertMovementSettings(const BtsMovementControllerSettings* settings) noexcept;
[[nodiscard]] BtsNavigationQueryState convertQueryState(NavigationQueryState state) noexcept;
#if defined(BEYONDTHESTARS_HAS_GROUND)
[[nodiscard]] std::optional<GroundBuildSettings>
convertGroundSettings(const BtsGroundNavigationSettings* settings) noexcept;
void writeGroundInfo(BtsGroundNavigationInfo& output, const GroundField& field) noexcept;
#endif

} // namespace beyond_the_stars::ffi_detail
