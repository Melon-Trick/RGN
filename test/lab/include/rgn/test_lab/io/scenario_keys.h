#pragma once

// Owned Lab scenario field identities. Keep their wire spellings stable; the
// independent JSON schema and fixture literals verify compatibility. This
// reader catalog grants no navigation/physics behavior or configuration default.
namespace rgn::test_lab::scenario_keys {
inline constexpr char agent[] = "agent";
inline constexpr char amplitude[] = "amplitude";
inline constexpr char baseHeight[] = "base_height";
inline constexpr char cellSize[] = "cell_size";
inline constexpr char center[] = "center";
inline constexpr char expectations[] = "expectations";
inline constexpr char frequency[] = "frequency";
inline constexpr char goal[] = "goal";
inline constexpr char goalTolerance[] = "goal_tolerance";
inline constexpr char gravity[] = "gravity";
inline constexpr char gravityFactor[] = "gravity_factor";
inline constexpr char halfExtents[] = "half_extents";
inline constexpr char halfHeight[] = "half_height";
inline constexpr char linearDamping[] = "linear_damping";
inline constexpr char mass[] = "mass";
inline constexpr char maximumAcceleration[] = "maximum_acceleration";
inline constexpr char maximumFailedReplans[] = "maximum_failed_replans";
inline constexpr char maximumInitialQueryMilliseconds[] = "maximum_initial_query_milliseconds";
inline constexpr char maximumLinearVelocity[] = "maximum_linear_velocity";
inline constexpr char maximumObstacleContacts[] = "maximum_obstacle_contacts";
inline constexpr char maximumSpeed[] = "maximum_speed";
inline constexpr char maximumSteps[] = "maximum_steps";
inline constexpr char minimumObservedClearance[] = "minimum_observed_clearance";
inline constexpr char minimumObstacleSeparation[] = "minimum_obstacle_separation";
inline constexpr char minimumPathRepairs[] = "minimum_path_repairs";
inline constexpr char minimumSuccessfulReplans[] = "minimum_successful_replans";
inline constexpr char name[] = "name";
inline constexpr char navigationVoxelSize[] = "navigation_voxel_size";
inline constexpr char obstacle[] = "obstacle";
inline constexpr char octaves[] = "octaves";
inline constexpr char periodSeconds[] = "period_seconds";
inline constexpr char persistence[] = "persistence";
inline constexpr char phaseFraction[] = "phase_fraction";
inline constexpr char predictionSeconds[] = "prediction_seconds";
inline constexpr char preferredClearanceMargin[] = "preferred_clearance_margin";
inline constexpr char radius[] = "radius";
inline constexpr char replanIntervalSeconds[] = "replan_interval_seconds";
inline constexpr char reserveMotionEnvelope[] = "reserve_motion_envelope";
inline constexpr char resolution[] = "resolution";
inline constexpr char rotationDegrees[] = "rotation_degrees";
inline constexpr char seed[] = "seed";
inline constexpr char snapToTerrain[] = "snap_to_terrain";
inline constexpr char start[] = "start";
inline constexpr char staticBoxes[] = "static_boxes";
inline constexpr char telemetryStride[] = "telemetry_stride";
inline constexpr char terrain[] = "terrain";
inline constexpr char timeStep[] = "time_step";
inline constexpr char travelAxis[] = "travel_axis";
inline constexpr char travelDistance[] = "travel_distance";
} // namespace rgn::test_lab::scenario_keys
