#pragma once
#include <rgn/native_api.h>

#include <cstddef>

namespace rgn::ffi_detail {
inline constexpr std::size_t legacyVersionInfoSize = offsetof(RgnNativeVersionInfo, product_major);
inline constexpr std::size_t legacyPathQuerySize =
    offsetof(RgnNavigationPathQuery, preferred_clearance);

#define RGN_FFI_SIZE_THROUGH(type, member) (offsetof(type, member) + sizeof(decltype(type::member)))

inline constexpr std::size_t errorInfoSize = RGN_FFI_SIZE_THROUGH(RgnErrorInfo, message);
inline constexpr std::size_t volumeCreateInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationVolumeCreateInfo, maximum_propagated_distance);
inline constexpr std::size_t agentProfileSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationAgentProfile, move_only_in_facing_direction);
inline constexpr std::size_t pathPointInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationPathPointInfo, point);
inline constexpr std::size_t pathInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationPathInfo, line_of_sight_checks);
inline constexpr std::size_t worldCreateInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationWorldCreateInfo, struct_version);
inline constexpr std::size_t snapshotInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationSnapshotInfo, volume_count);
inline constexpr std::size_t schedulerCreateInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationSchedulerCreateInfo, maximum_queued_queries);
inline constexpr std::size_t schedulerStatsSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationSchedulerStats, total_execution_nanoseconds);
inline constexpr std::size_t asyncQuerySize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationAsyncQuery, maximum_runtime_milliseconds);
inline constexpr std::size_t trajectorySettingsSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationTrajectorySettings, maximum_repair_iterations);
inline constexpr std::size_t trajectoryInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationTrajectoryInfo, volume_revision);
inline constexpr std::size_t trajectorySampleSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationTrajectorySample, segment);
inline constexpr std::size_t movementSettingsSize =
    RGN_FFI_SIZE_THROUGH(RgnMovementControllerSettings, slowdown_distance);
inline constexpr std::size_t movementStateSize = RGN_FFI_SIZE_THROUGH(RgnMovementState, up);
inline constexpr std::size_t movementCommandSize = RGN_FFI_SIZE_THROUGH(RgnMovementCommand, valid);
inline constexpr std::size_t movementProgressSize =
    RGN_FFI_SIZE_THROUGH(RgnMovementProgress, status);
inline constexpr std::size_t groundSettingsSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundNavigationSettings, maximum_straight_path_points);
inline constexpr std::size_t groundStreamingSettingsSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundStreamingSettings, asynchronous_refinement);
inline constexpr std::size_t groundStreamingUpdateSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundStreamingUpdate, total_nanoseconds);
inline constexpr std::size_t groundStreamingStateSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundStreamingState, refinement_status);
inline constexpr std::size_t groundInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundNavigationInfo, polygon_count);
inline constexpr std::size_t groundDebugInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundDebugSnapshotInfo, corridor_polygon_count);
inline constexpr std::size_t groundDebugTileSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundDebugTile, polygon_count);
inline constexpr std::size_t groundDebugPolygonSize =
    RGN_FFI_SIZE_THROUGH(RgnGroundDebugPolygon, area);
inline constexpr std::size_t groundDebugLinkSize = RGN_FFI_SIZE_THROUGH(RgnGroundDebugLink, flags);
inline constexpr std::size_t engineCreateInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationEngineCreateInfo, maximum_diagnostic_records);
inline constexpr std::size_t surfaceSettingsSize =
    RGN_FFI_SIZE_THROUGH(RgnSurfaceNavigationSettings, maximum_edges);
inline constexpr std::size_t engineRegionInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationEngineRegionInfo, bounds);
inline constexpr std::size_t navigationConnectionSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationConnection, guide_point_count);
inline constexpr std::size_t engineStartInfoSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationEngineStartInfo, path_status);
inline constexpr std::size_t engineFrameSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationEngineFrame, has_transition);
inline constexpr std::size_t engineRuntimeStatsSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationEngineRuntimeStats, cache_invalidations);
inline constexpr std::size_t temporaryObstacleObservationSize =
    RGN_FFI_SIZE_THROUGH(RgnNavigationTemporaryObstacleObservation, enabled);

#undef RGN_FFI_SIZE_THROUGH
} // namespace rgn::ffi_detail
