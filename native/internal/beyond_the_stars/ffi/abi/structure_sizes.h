#pragma once
#include <beyond_the_stars/native_api.h>

#include <cstddef>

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
} // namespace beyond_the_stars::ffi_detail
