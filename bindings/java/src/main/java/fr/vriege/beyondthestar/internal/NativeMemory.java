package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.engine.GroundLodPolicy;
import fr.vriege.beyondthestar.navigation.engine.NavigationLink;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingState;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.navigation.movement.MovementCommand;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementProgress;
import fr.vriege.beyondthestar.navigation.movement.MovementProgressStatus;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.policy.HierarchyPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.KinematicPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.PathHeuristic;
import fr.vriege.beyondthestar.navigation.query.policy.PathPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.PostProcessPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.SearchPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TrajectoryPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TraversalPolicy;
import fr.vriege.beyondthestar.navigation.steering.SteeringConfig;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.time.Duration;
import java.util.ArrayList;
import java.util.List;

/** Structure codecs using {@link NativeAbi}. Not part of the public Java API. */
public final class NativeMemory {
    public static final int NATIVE_API_SIZE = NativeAbi.Size.NATIVE_API;
    public static final int VERSION_INFO_SIZE = NativeAbi.Size.VERSION_INFO;
    public static final int ERROR_INFO_SIZE = NativeAbi.Size.ERROR_INFO;
    public static final int VOLUME_CONFIG_SIZE = NativeAbi.Size.VOLUME_CONFIG;
    public static final int AGENT_PROFILE_SIZE = NativeAbi.Size.AGENT_PROFILE;
    public static final int PATH_QUERY_SIZE = NativeAbi.Size.PATH_QUERY;
    public static final int PATH_POINT_INFO_SIZE = NativeAbi.Size.PATH_POINT_INFO;
    public static final int PATH_INFO_SIZE = NativeAbi.Size.PATH_INFO;
    public static final int WORLD_CONFIG_SIZE = NativeAbi.Size.WORLD_CONFIG;
    public static final int SNAPSHOT_INFO_SIZE = NativeAbi.Size.SNAPSHOT_INFO;
    public static final int SCHEDULER_CONFIG_SIZE = NativeAbi.Size.SCHEDULER_CONFIG;
    public static final int SCHEDULER_STATS_SIZE = NativeAbi.Size.SCHEDULER_STATS;
    public static final int ASYNC_QUERY_SIZE = NativeAbi.Size.ASYNC_QUERY;
    public static final int TRAJECTORY_CONFIG_SIZE = NativeAbi.Size.TRAJECTORY_CONFIG;
    public static final int TRAJECTORY_INFO_SIZE = NativeAbi.Size.TRAJECTORY_INFO;
    public static final int TRAJECTORY_SAMPLE_SIZE = NativeAbi.Size.TRAJECTORY_SAMPLE;
    public static final int CONTROLLER_CONFIG_SIZE = NativeAbi.Size.CONTROLLER_CONFIG;
    public static final int MOVEMENT_PROGRESS_SIZE = NativeAbi.Size.MOVEMENT_PROGRESS;
    public static final int MOVEMENT_STATE_SIZE = NativeAbi.Size.MOVEMENT_STATE;
    public static final int MOVEMENT_COMMAND_SIZE = NativeAbi.Size.MOVEMENT_COMMAND;
    public static final int GROUND_SETTINGS_SIZE = NativeAbi.Size.GROUND_SETTINGS;
    public static final int GROUND_STREAMING_SETTINGS_SIZE = NativeAbi.Size.GROUND_STREAMING_SETTINGS;
    public static final int GROUND_STREAMING_UPDATE_SIZE = NativeAbi.Size.GROUND_STREAMING_UPDATE;
    public static final int GROUND_INFO_SIZE = NativeAbi.Size.GROUND_INFO;
    public static final int GROUND_DEBUG_INFO_SIZE = NativeAbi.Size.GROUND_DEBUG_INFO;
    public static final int GROUND_DEBUG_TILE_SIZE = NativeAbi.Size.GROUND_DEBUG_TILE;
    public static final int GROUND_DEBUG_POLYGON_SIZE = NativeAbi.Size.GROUND_DEBUG_POLYGON;
    public static final int GROUND_DEBUG_LINK_SIZE = NativeAbi.Size.GROUND_DEBUG_LINK;
    public static final int ENGINE_HANDLE_SIZE = NativeAbi.Size.ENGINE_HANDLE;
    public static final int ENGINE_CREATE_INFO_SIZE = NativeAbi.Size.ENGINE_CREATE_INFO;
    public static final int SURFACE_SETTINGS_SIZE = NativeAbi.Size.SURFACE_SETTINGS;
    public static final int ENGINE_REGION_INFO_SIZE = NativeAbi.Size.ENGINE_REGION_INFO;
    public static final int ENGINE_START_INFO_SIZE = NativeAbi.Size.ENGINE_START_INFO;
    public static final int ENGINE_FRAME_SIZE = NativeAbi.Size.ENGINE_FRAME;
    public static final int NAVIGATION_CONNECTION_SIZE = NativeAbi.Size.NAVIGATION_CONNECTION;
    public static final int ENGINE_RUNTIME_STATS_SIZE = NativeAbi.Size.ENGINE_RUNTIME_STATS;
    public static final int TEMPORARY_OBSTACLE_OBSERVATION_SIZE = NativeAbi.Size.TEMPORARY_OBSTACLE_OBSERVATION;

    private static final int STRUCT_VERSION = 1;

    private NativeMemory() {}

    static {
        if (ADDRESS.byteSize() != NativeAbi.POINTER_SIZE) {
            throw new UnsupportedOperationException("BeyondTheStars Java binding requires a 64-bit runtime");
        }
    }

    public static MemorySegment writeVoxelCoordinates(Arena arena, List<VoxelCoordinate> coordinates) {
        var out = arena.allocate(Math.multiplyExact((long) coordinates.size(), NativeAbi.Size.INT3), 4);
        for (int i = 0; i < coordinates.size(); i++) {
            var p = coordinates.get(i);
            long offset = (long) i * NativeAbi.Size.INT3;
            out.set(JAVA_INT, offset + NativeAbi.Int3.X, p.x());
            out.set(JAVA_INT, offset + NativeAbi.Int3.Y, p.y());
            out.set(JAVA_INT, offset + NativeAbi.Int3.Z, p.z());
        }
        return out;
    }

    public static VoxelCoordinate readVoxelCoordinate(MemorySegment source, long offset) {
        return new VoxelCoordinate(
                source.get(JAVA_INT, offset + NativeAbi.Int3.X),
                source.get(JAVA_INT, offset + NativeAbi.Int3.Y),
                source.get(JAVA_INT, offset + NativeAbi.Int3.Z));
    }

    public static List<VoxelCoordinate> readVoxelCoordinates(MemorySegment in, long count) {
        var result = new ArrayList<VoxelCoordinate>(Math.toIntExact(count));
        for (long i = 0; i < count; i++) result.add(readVoxelCoordinate(in, i * NativeAbi.Size.INT3));
        return List.copyOf(result);
    }

    public static List<Vec3> readVec3List(MemorySegment in, long count) {
        var result = new ArrayList<Vec3>(Math.toIntExact(count));
        for (long i = 0; i < count; ++i) result.add(readVec3(in, i * NativeAbi.Size.VEC3));
        return List.copyOf(result);
    }

    public static MemorySegment writeVec3List(Arena arena, List<Vec3> inputs) {
        var data = arena.allocate((long) inputs.size() * NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
        for (int i = 0; i < inputs.size(); ++i) writeVec3(data, (long) i * NativeAbi.Size.VEC3, inputs.get(i));
        return data;
    }

    public static MemorySegment structure(Arena arena, int size) {
        MemorySegment result = arena.allocate(size, 8);
        initializeHeader(result, size);
        return result;
    }

    static void initializeHeader(MemorySegment target, int size) {
        target.set(JAVA_INT, NativeAbi.StructureHeader.SIZE, size);
        target.set(JAVA_INT, NativeAbi.StructureHeader.VERSION, STRUCT_VERSION);
    }

    public static VolumeConfig readVolumeConfig(MemorySegment data, long offset) {
        var value = data.asSlice(offset, NativeAbi.Size.VOLUME_CONFIG);
        return new VolumeConfig(
                readBounds(value, NativeAbi.VolumeConfig.BOUNDS),
                value.get(JAVA_FLOAT, NativeAbi.VolumeConfig.VOXEL_SIZE),
                value.get(JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_VOXELS),
                value.get(JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_DISTANCE_FIELD_VOXELS),
                value.get(JAVA_FLOAT, NativeAbi.VolumeConfig.MAXIMUM_PROPAGATED_DISTANCE),
                value.get(JAVA_FLOAT, NativeAbi.VolumeConfig.OBSTACLE_PADDING));
    }

    public static void writeVolumeConfig(MemorySegment target, VolumeConfig config) {
        writeBounds(target, NativeAbi.VolumeConfig.BOUNDS, config.bounds());
        target.set(JAVA_FLOAT, NativeAbi.VolumeConfig.VOXEL_SIZE, config.voxelSize());
        target.set(JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_VOXELS, config.maximumVoxels());
        target.set(
                JAVA_LONG, NativeAbi.VolumeConfig.MAXIMUM_DISTANCE_FIELD_VOXELS, config.maximumDistanceFieldVoxels());
        target.set(JAVA_FLOAT, NativeAbi.VolumeConfig.MAXIMUM_PROPAGATED_DISTANCE, config.maximumPropagatedDistance());
        target.set(JAVA_FLOAT, NativeAbi.VolumeConfig.OBSTACLE_PADDING, config.obstaclePadding());
    }

    /** Reads a complete value policy; callback owners are separate from this snapshot. */
    public static PathQuery readPathQuery(MemorySegment source, long offset) {
        var policy = new PathPolicy(
                new SearchPolicy(
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.HEURISTIC) == 1
                                ? PathHeuristic.EUCLIDEAN
                                : PathHeuristic.MANHATTAN,
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.HEURISTIC_WEIGHT),
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.CONNECTIVITY)),
                new TraversalPolicy(source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.FIXED_TRAVERSAL_COST)),
                new PostProcessPolicy(
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.SHORTCUT_PATH) != 0,
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.POST_PROCESS_COST_TOLERANCE),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.CORRIDOR_SAMPLE_SPACING),
                        source.get(JAVA_LONG, offset + NativeAbi.PathQuery.MAXIMUM_CORRIDOR_CELLS)),
                new TrajectoryPolicy(
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_SPEED),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION)),
                new HierarchyPolicy(
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.HIERARCHY_ENABLED) != 0,
                        source.get(JAVA_LONG, offset + NativeAbi.PathQuery.HIERARCHY_MINIMUM_DISTANCE_VOXELS),
                        source.get(JAVA_LONG, offset + NativeAbi.PathQuery.HIERARCHY_MAXIMUM_EXPANDED_NODES)),
                new KinematicPolicy(
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.VERTICAL_MOVEMENT_COST_MULTIPLIER),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.REVERSE_COST_MULTIPLIER),
                        source.get(JAVA_INT, offset + NativeAbi.PathQuery.REQUIRE_GOAL_DIRECTION) != 0,
                        readVec3(source, offset + NativeAbi.PathQuery.GOAL_DIRECTION),
                        source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.GOAL_DIRECTION_TOLERANCE_RADIANS)));
        return new PathQuery(
                readVec3(source, offset + NativeAbi.PathQuery.START),
                readVec3(source, offset + NativeAbi.PathQuery.GOAL),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.AGENT_RADIUS),
                SearchAlgorithm.values()[source.get(JAVA_INT, offset + NativeAbi.PathQuery.ALGORITHM) - 1],
                source.get(JAVA_LONG, offset + NativeAbi.PathQuery.MAXIMUM_EXPANDED_NODES),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.PREFERRED_CLEARANCE),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.CLEARANCE_WEIGHT),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_INTER_VOLUME_GAP),
                source.get(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_PARTIAL) != 0,
                source.get(JAVA_INT, offset + NativeAbi.PathQuery.SMOOTHING_SUBDIVISIONS),
                readVec3(source, offset + NativeAbi.PathQuery.INITIAL_DIRECTION),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MINIMUM_TURNING_RADIUS),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_TURN_PER_STEP),
                source.get(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_PITCH),
                source.get(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_REVERSE) != 0,
                policy);
    }

    public static void writePathQuery(MemorySegment target, long offset, PathQuery query) {
        target.set(JAVA_INT, offset, PATH_QUERY_SIZE);
        target.set(JAVA_INT, offset + 4, STRUCT_VERSION);
        writeVec3(target, offset + NativeAbi.PathQuery.START, query.start());
        writeVec3(target, offset + NativeAbi.PathQuery.GOAL, query.goal());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.AGENT_RADIUS, query.agentRadius());
        int algorithm =
                switch (query.algorithm()) {
                    case A_STAR -> 1;
                    case THETA_STAR -> 2;
                    case LAZY_THETA_STAR -> 3;
                    case KINEMATIC_A_STAR -> 4;
                    case DIJKSTRA -> 5;
                };
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.ALGORITHM, algorithm);
        target.set(JAVA_LONG, offset + NativeAbi.PathQuery.MAXIMUM_EXPANDED_NODES, query.maximumExpandedNodes());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.PREFERRED_CLEARANCE, query.preferredClearance());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.CLEARANCE_WEIGHT, query.clearanceWeight());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_INTER_VOLUME_GAP, query.maximumInterVolumeGap());
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_PARTIAL, query.allowPartial() ? 1 : 0);
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.SMOOTHING_SUBDIVISIONS, query.smoothingSubdivisions());
        writeVec3(target, offset + NativeAbi.PathQuery.INITIAL_DIRECTION, query.initialDirection());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MINIMUM_TURNING_RADIUS, query.minimumTurningRadius());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_TURN_PER_STEP, query.maximumTurnRadiansPerStep());
        target.set(JAVA_FLOAT, offset + NativeAbi.PathQuery.MAXIMUM_PITCH, query.maximumPitchRadians());
        target.set(JAVA_INT, offset + NativeAbi.PathQuery.ALLOW_REVERSE, query.allowReverse() ? 1 : 0);
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.HEURISTIC,
                query.policy().search().heuristic() == PathHeuristic.EUCLIDEAN ? 1 : 2);
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.CONNECTIVITY,
                query.policy().search().connectivity());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.HEURISTIC_WEIGHT,
                query.policy().search().heuristicWeight());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.FIXED_TRAVERSAL_COST,
                query.policy().traversal().fixedTraversalCost());
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.SHORTCUT_PATH,
                query.policy().postProcessing().shortcutPath() ? 1 : 0);
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.POST_PROCESS_COST_TOLERANCE,
                query.policy().postProcessing().costTolerance());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.CORRIDOR_SAMPLE_SPACING,
                query.policy().postProcessing().corridorSampleSpacing());
        target.set(
                JAVA_LONG,
                offset + NativeAbi.PathQuery.MAXIMUM_CORRIDOR_CELLS,
                query.policy().postProcessing().maximumCorridorCells());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_SPEED,
                query.policy().trajectory().maximumSpeed());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.TRAJECTORY_MAXIMUM_LATERAL_ACCELERATION,
                query.policy().trajectory().maximumLateralAcceleration());
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.HIERARCHY_ENABLED,
                query.policy().hierarchy().enabled() ? 1 : 0);
        target.set(
                JAVA_LONG,
                offset + NativeAbi.PathQuery.HIERARCHY_MINIMUM_DISTANCE_VOXELS,
                query.policy().hierarchy().minimumDistanceVoxels());
        target.set(
                JAVA_LONG,
                offset + NativeAbi.PathQuery.HIERARCHY_MAXIMUM_EXPANDED_NODES,
                query.policy().hierarchy().maximumExpandedNodes());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.VERTICAL_MOVEMENT_COST_MULTIPLIER,
                query.policy().kinematic().verticalMovementCostMultiplier());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.REVERSE_COST_MULTIPLIER,
                query.policy().kinematic().reverseCostMultiplier());
        target.set(
                JAVA_INT,
                offset + NativeAbi.PathQuery.REQUIRE_GOAL_DIRECTION,
                query.policy().kinematic().requireGoalDirection() ? 1 : 0);
        writeVec3(
                target,
                offset + NativeAbi.PathQuery.GOAL_DIRECTION,
                query.policy().kinematic().goalDirection());
        target.set(
                JAVA_FLOAT,
                offset + NativeAbi.PathQuery.GOAL_DIRECTION_TOLERANCE_RADIANS,
                query.policy().kinematic().goalDirectionToleranceRadians());
    }

    public static void writeAgentProfile(Arena arena, MemorySegment target, AgentProfile profile) {
        writeLongArray(
                arena, target, NativeAbi.AgentProfile.DOMAINS, NativeAbi.AgentProfile.DOMAIN_COUNT, profile.domains());
        writeLongArray(
                arena, target, NativeAbi.AgentProfile.ACTIONS, NativeAbi.AgentProfile.ACTION_COUNT, profile.actions());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.RADIUS, profile.radius());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.HEIGHT, profile.height());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_SPEED, profile.maximumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_ACCELERATION, profile.maximumAcceleration());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_DECELERATION, profile.maximumDeceleration());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_JERK, profile.maximumJerk());
        target.set(JAVA_FLOAT, NativeAbi.AgentProfile.MAXIMUM_TURN_RATE, profile.maximumTurnRateRadians());
        target.set(JAVA_INT, NativeAbi.AgentProfile.MOVE_ONLY_FORWARD, profile.moveOnlyInFacingDirection() ? 1 : 0);
    }

    public static void writeTraversalCosts(MemorySegment target, long offset, TraversalPolicy costs) {
        target.set(JAVA_FLOAT, offset + NativeAbi.TraversalCosts.SLOPE_WEIGHT, costs.slopeWeight());
        target.set(JAVA_FLOAT, offset + NativeAbi.TraversalCosts.ACTION_WEIGHT, costs.actionWeight());
    }

    public static void writeAsyncQuery(MemorySegment target, AsyncPathQuery query) {
        writePathQuery(target, NativeAbi.AsyncQuery.PATH, query.path());
        target.set(JAVA_INT, NativeAbi.StructureHeader.VERSION, 3);
        writeTraversalCosts(
                target, NativeAbi.AsyncQuery.COSTS, query.path().policy().traversal());
        target.set(JAVA_INT, NativeAbi.AsyncQuery.PRIORITY, query.priority());
        target.set(JAVA_LONG, NativeAbi.AsyncQuery.MAXIMUM_QUEUE_WAIT, milliseconds(query.maximumQueueWait()));
        target.set(JAVA_LONG, NativeAbi.AsyncQuery.MAXIMUM_RUNTIME, milliseconds(query.maximumRuntime()));
    }

    public static void writeTrajectoryConfig(MemorySegment target, TrajectoryConfig config) {
        target.set(JAVA_FLOAT, NativeAbi.TrajectoryConfig.AGENT_RADIUS, config.agentRadius());
        target.set(JAVA_FLOAT, NativeAbi.TrajectoryConfig.TANGENT_SCALE, config.tangentScale());
        target.set(JAVA_FLOAT, NativeAbi.TrajectoryConfig.MAXIMUM_CHORD_LENGTH, config.maximumChordLength());
        target.set(JAVA_FLOAT, NativeAbi.TrajectoryConfig.MAXIMUM_CURVE_DEVIATION, config.maximumCurveDeviation());
        target.set(JAVA_LONG, NativeAbi.TrajectoryConfig.MAXIMUM_SAMPLES, config.maximumSamples());
        target.set(JAVA_LONG, NativeAbi.TrajectoryConfig.MAXIMUM_REPAIR_ITERATIONS, config.maximumRepairIterations());
    }

    public static void writeSmoothingConfig(MemorySegment smoothing, SmoothingConfig policy) {
        smoothing.set(JAVA_INT, NativeAbi.SmoothingConfig.MODE, policy.mode().nativeValue());
        smoothing.set(JAVA_FLOAT, NativeAbi.SmoothingConfig.MAXIMUM_KNOT_OFFSET, policy.maximumKnotOffset());
        smoothing.set(JAVA_FLOAT, NativeAbi.SmoothingConfig.PREFERRED_CLEARANCE, policy.preferredClearance());
        smoothing.set(JAVA_FLOAT, NativeAbi.SmoothingConfig.CURVATURE_WEIGHT, policy.curvatureWeight());
        smoothing.set(JAVA_FLOAT, NativeAbi.SmoothingConfig.CLEARANCE_WEIGHT, policy.clearanceWeight());
        smoothing.set(JAVA_INT, NativeAbi.SmoothingConfig.ITERATIONS, policy.iterations());
    }

    public static void writeControllerConfig(MemorySegment target, MovementControllerConfig config) {
        target.set(JAVA_FLOAT, NativeAbi.ControllerConfig.ARRIVAL_TOLERANCE, config.arrivalTolerance());
        target.set(JAVA_LONG, NativeAbi.ControllerConfig.MAXIMUM_PREDICTION_STEPS, config.maximumPredictionSteps());
        target.set(JAVA_FLOAT, NativeAbi.ControllerConfig.WAYPOINT_TOLERANCE, config.waypointTolerance());
        target.set(JAVA_FLOAT, NativeAbi.ControllerConfig.LOOK_AHEAD_DISTANCE, config.lookAheadDistance());
        target.set(JAVA_FLOAT, NativeAbi.ControllerConfig.SLOWDOWN_DISTANCE, config.slowdownDistance());
        target.set(JAVA_FLOAT, NativeAbi.ControllerConfig.MINIMUM_PROGRESS_DISTANCE, config.minimumProgressDistance());
        target.set(JAVA_FLOAT, NativeAbi.ControllerConfig.STALL_TIMEOUT_SECONDS, config.stallTimeoutSeconds());
        target.set(
                JAVA_FLOAT,
                NativeAbi.ControllerConfig.MAXIMUM_PROGRESS_SAMPLE_SECONDS,
                config.maximumProgressSampleSeconds());
        MemorySegment motion =
                target.asSlice(NativeAbi.ControllerConfig.MOTION_PLAN, NativeAbi.Size.MOTION_PLAN_CONFIG);
        initializeHeader(motion, NativeAbi.Size.MOTION_PLAN_CONFIG);
        MemorySegment fitting = motion.asSlice(NativeAbi.MotionPlanConfig.FITTING, NativeAbi.Size.TRAJECTORY_CONFIG);
        initializeHeader(fitting, NativeAbi.Size.TRAJECTORY_CONFIG);
        writeTrajectoryConfig(fitting, config.motionPlan().fitting());
        motion.set(
                JAVA_LONG,
                NativeAbi.MotionPlanConfig.MAXIMUM_STEERING_REFINEMENTS,
                config.motionPlan().maximumSteeringRefinements());
        motion.set(
                JAVA_FLOAT,
                NativeAbi.MotionPlanConfig.MAXIMUM_SURFACE_DEVIATION,
                config.motionPlan().maximumSurfaceDeviation());
        motion.set(
                JAVA_LONG,
                NativeAbi.MotionPlanConfig.MAXIMUM_CORRIDOR_TRIANGLES,
                config.motionPlan().maximumCorridorTriangles());
        var routing = motion.asSlice(NativeAbi.MotionPlanConfig.ROUTING, 16);
        var preferences = config.motionPlan().routing();
        routing.set(JAVA_FLOAT, NativeAbi.RoutePreferences.EXTRA_CLEARANCE, preferences.extraClearance());
        routing.set(JAVA_FLOAT, NativeAbi.RoutePreferences.CLEARANCE_WEIGHT, preferences.clearanceWeight());
        routing.set(JAVA_FLOAT, NativeAbi.RoutePreferences.SLOPE_WEIGHT, preferences.slopeWeight());
        routing.set(JAVA_FLOAT, NativeAbi.RoutePreferences.ACTION_WEIGHT, preferences.actionWeight());
        var policy = config.motionPlan().smoothing();
        var smoothing = motion.asSlice(NativeAbi.MotionPlanConfig.SMOOTHING, 24);
        writeSmoothingConfig(smoothing, policy);
    }

    public static void writeMovementState(MemorySegment target, MovementState state) {
        writeVec3(target, NativeAbi.MovementState.POSITION, state.position());
        writeVec3(target, NativeAbi.MovementState.VELOCITY, state.velocity());
        writeVec3(target, NativeAbi.MovementState.ACCELERATION, state.acceleration());
        writeVec3(target, NativeAbi.MovementState.FORWARD, state.forward());
        writeVec3(target, NativeAbi.MovementState.UP, state.up());
        target.set(JAVA_INT, NativeAbi.MovementState.SUPPORT, state.support().nativeValue());
    }

    public static void writeEngineHandle(MemorySegment target, long offset, int index, int generation) {
        target.set(JAVA_INT, offset + NativeAbi.EngineHandle.INDEX, index);
        target.set(JAVA_INT, offset + NativeAbi.EngineHandle.GENERATION, generation);
    }

    public static void writeNavigationLink(Arena arena, MemorySegment target, NavigationLink link) {
        writeEngineHandle(
                target,
                NativeAbi.NavigationConnection.FROM_REGION,
                link.from().index(),
                link.from().generation());
        writeEngineHandle(
                target,
                NativeAbi.NavigationConnection.TO_REGION,
                link.to().index(),
                link.to().generation());
        writeVec3(target, NativeAbi.NavigationConnection.ENTRY, link.entry());
        writeVec3(target, NativeAbi.NavigationConnection.EXIT, link.exit());
        target.set(JAVA_LONG, NativeAbi.NavigationConnection.ACTION, link.action());
        target.set(JAVA_LONG, NativeAbi.NavigationConnection.USER_DATA, link.userData());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.TRAVERSAL_COST, link.traversalCost());
        target.set(JAVA_INT, NativeAbi.NavigationConnection.BIDIRECTIONAL, link.bidirectional() ? 1 : 0);
        target.set(JAVA_INT, NativeAbi.NavigationConnection.ENABLED, link.enabled() ? 1 : 0);

        NavigationLinkConstraint constraint = link.constraint();
        int motion =
                switch (constraint.motion()) {
                    case UNCONSTRAINED -> 0;
                    case BALLISTIC -> 1;
                    case GUIDED -> 2;
                };
        target.set(JAVA_INT, NativeAbi.NavigationConnection.MOTION, motion);
        writeVec3(target, NativeAbi.NavigationConnection.ENTRY_DIRECTION, constraint.entryDirection());
        writeVec3(target, NativeAbi.NavigationConnection.EXIT_DIRECTION, constraint.exitDirection());
        target.set(
                JAVA_FLOAT,
                NativeAbi.NavigationConnection.DIRECTION_TOLERANCE_RADIANS,
                constraint.directionToleranceRadians());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.MINIMUM_SPEED, constraint.minimumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.MAXIMUM_SPEED, constraint.maximumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.NavigationConnection.DURATION, constraint.durationSeconds());
        writeVec3(target, NativeAbi.NavigationConnection.GRAVITY, constraint.gravity());

        List<Vec3> guidePoints = constraint.guidePoints();
        if (guidePoints.isEmpty()) {
            target.set(ADDRESS, NativeAbi.NavigationConnection.GUIDE_POINTS, MemorySegment.NULL);
        } else {
            MemorySegment nativeGuidePoints =
                    arena.allocate((long) guidePoints.size() * NativeAbi.Size.VEC3, Float.BYTES);
            for (int index = 0; index < guidePoints.size(); ++index) {
                writeVec3(nativeGuidePoints, (long) index * NativeAbi.Size.VEC3, guidePoints.get(index));
            }
            target.set(ADDRESS, NativeAbi.NavigationConnection.GUIDE_POINTS, nativeGuidePoints);
        }
        target.set(JAVA_LONG, NativeAbi.NavigationConnection.GUIDE_POINT_COUNT, guidePoints.size());
    }

    public static void writeSurfaceConfig(MemorySegment target, SurfaceNavigationConfig config) {
        target.set(
                JAVA_FLOAT, NativeAbi.SurfaceSettings.MAXIMUM_PROJECTION_DISTANCE, config.maximumProjectionDistance());
        target.set(JAVA_FLOAT, NativeAbi.SurfaceSettings.EDGE_WELD_TOLERANCE, config.edgeWeldTolerance());
        target.set(
                JAVA_FLOAT, NativeAbi.SurfaceSettings.MAXIMUM_NORMAL_ANGLE_DEGREES, config.maximumNormalAngleDegrees());
        target.set(JAVA_FLOAT, NativeAbi.SurfaceSettings.NORMAL_CHANGE_COST, config.normalChangeCost());
        target.set(JAVA_LONG, NativeAbi.SurfaceSettings.MAXIMUM_TRIANGLES, config.maximumTriangles());
        target.set(JAVA_LONG, NativeAbi.SurfaceSettings.MAXIMUM_EDGES, config.maximumEdges());
    }

    public static MovementCommand readMovementCommand(MemorySegment source, long offset) {
        return new MovementCommand(
                readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_DIRECTION),
                readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_VELOCITY),
                readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_ACCELERATION),
                readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_JERK),
                readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_FORWARD),
                readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_UP),
                readVec3(source, offset + NativeAbi.MovementCommand.TARGET),
                source.get(JAVA_FLOAT, offset + NativeAbi.MovementCommand.DESIRED_SPEED),
                source.get(JAVA_FLOAT, offset + NativeAbi.MovementCommand.REMAINING_DISTANCE),
                source.get(JAVA_LONG, offset + NativeAbi.MovementCommand.PATH_POINT_INDEX),
                source.get(JAVA_INT, offset + NativeAbi.MovementCommand.REACHED_PATH_END) != 0,
                source.get(JAVA_INT, offset + NativeAbi.MovementCommand.VALID) != 0);
    }

    public static MovementProgress readMovementProgress(MemorySegment source) {
        return readMovementProgress(source, 0L);
    }

    public static MovementProgress readMovementProgress(MemorySegment source, long offset) {
        return new MovementProgress(
                MovementProgressStatus.fromNative(source.get(JAVA_INT, offset + NativeAbi.MovementProgress.STATUS)),
                source.get(JAVA_LONG, offset + NativeAbi.MovementProgress.PATH_POINT_INDEX),
                source.get(JAVA_FLOAT, offset + NativeAbi.MovementProgress.SECONDS_WITHOUT_PROGRESS),
                source.get(JAVA_FLOAT, offset + NativeAbi.MovementProgress.REFERENCE_REMAINING_DISTANCE));
    }

    public static void writeGroundConfig(MemorySegment target, GroundNavigationConfig config) {
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_INSPECTION_CELLS, config.maximumInspectionCells());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.CELL_SIZE, config.cellSize());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.CELL_HEIGHT, config.cellHeight());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_WALKABLE_SLOPE, config.maximumWalkableSlopeDegrees());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.AGENT_HEIGHT, config.agentHeight());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.AGENT_RADIUS, config.agentRadius());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_CLIMB, config.maximumClimb());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_EDGE_LENGTH, config.maximumEdgeLength());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_EDGE_ERROR, config.maximumEdgeError());
        target.set(JAVA_INT, NativeAbi.GroundSettings.MINIMUM_REGION_SIZE, config.minimumRegionSize());
        target.set(JAVA_INT, NativeAbi.GroundSettings.MERGED_REGION_SIZE, config.mergedRegionSize());
        target.set(JAVA_INT, NativeAbi.GroundSettings.MAXIMUM_VERTICES_PER_POLYGON, config.maximumVerticesPerPolygon());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.DETAIL_SAMPLE_DISTANCE, config.detailSampleDistance());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.DETAIL_SAMPLE_MAXIMUM_ERROR, config.detailSampleMaximumError());
        target.set(JAVA_INT, NativeAbi.GroundSettings.SPAN_MERGE_THRESHOLD, config.spanMergeThreshold());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_TRIANGLES, config.maximumTriangles());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_CELL_COUNT, config.maximumCellCount());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_PATH_POLYGONS, config.maximumPathPolygons());
        target.set(
                JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_STRAIGHT_PATH_POINTS, config.maximumStraightPathPoints());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_JUMP_RISE, config.maximumJumpRise());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_JUMP_DISTANCE, config.maximumJumpDistance());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_GENERATED_LINKS, config.maximumGeneratedLinks());
        target.set(JAVA_FLOAT, NativeAbi.GroundSettings.MAXIMUM_FALL_DISTANCE, config.maximumFallDistance());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.CANDIDATE_LINK_OVERSAMPLING, config.candidateLinkOversampling());
        target.set(JAVA_LONG, NativeAbi.GroundSettings.MAXIMUM_CANDIDATE_LINKS, config.maximumCandidateLinks());
        target.set(
                JAVA_LONG,
                NativeAbi.GroundSettings.MAXIMUM_REJECTED_LINK_DIAGNOSTICS,
                config.maximumRejectedLinkDiagnostics());
        target.set(
                JAVA_INT,
                NativeAbi.GroundSettings.REGION_PARTITIONING,
                config.regionPartitioning().nativeValue());
    }

    public static void writeGroundStreamingConfig(MemorySegment target, GroundStreamingConfig config) {
        writeGroundStreamingConfig(target, config, GroundLodPolicy.defaults());
    }

    public static void writeGroundStreamingConfig(
            MemorySegment target, GroundStreamingConfig config, GroundLodPolicy policy) {
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.TILE_SIZE, config.tileSize());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.TILE_BORDER, config.tileBorder());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.COARSE_CELL_SCALE, config.coarseCellScale());
        target.set(JAVA_LONG, NativeAbi.GroundStreamingSettings.MAXIMUM_TILES, config.maximumTiles());
        target.set(
                JAVA_LONG, NativeAbi.GroundStreamingSettings.MAXIMUM_INPUT_TRIANGLES, config.maximumInputTriangles());
        target.set(
                JAVA_LONG,
                NativeAbi.GroundStreamingSettings.MAXIMUM_TRIANGLE_REFERENCES,
                config.maximumTriangleReferences());
        target.set(
                JAVA_INT,
                NativeAbi.GroundStreamingSettings.ASYNCHRONOUS_REFINEMENT,
                config.asynchronousRefinement() ? 1 : 0);
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.MINIMUM_AGENT_RADIUS, policy.minimumAgentRadius());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.MAXIMUM_AGENT_RADIUS, policy.maximumAgentRadius());
        target.set(JAVA_FLOAT, NativeAbi.GroundStreamingSettings.TRAVERSAL_COST_SCALE, policy.traversalCostScale());
        target.set(JAVA_INT, NativeAbi.GroundStreamingSettings.DETAIL_LEVEL, policy.detailLevel());
        target.set(JAVA_LONG, NativeAbi.GroundStreamingSettings.MAXIMUM_CACHED_PATHS, policy.maximumCachedPaths());
    }

    public static GroundStreamingState readGroundStreamingState(MemorySegment source) {
        return new GroundStreamingState(
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.REVISION),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.ACTIVE_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.COARSE_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingState.PENDING_REFINEMENT_COUNT),
                NativeStatus.fromNative(source.get(JAVA_INT, NativeAbi.GroundStreamingState.REFINEMENT_STATUS)));
    }

    public static GroundStreamingUpdate readGroundStreamingUpdate(MemorySegment source) {
        return new GroundStreamingUpdate(
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.REVISION),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.INPUT_TRIANGLE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.ACTIVE_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.UNCHANGED_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.REBUILT_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.REMOVED_TILE_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.PENDING_REFINEMENT_COUNT),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.PARTITION_NANOSECONDS),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.COARSE_BUILD_NANOSECONDS),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.PUBLICATION_NANOSECONDS),
                source.get(JAVA_LONG, NativeAbi.GroundStreamingUpdate.TOTAL_NANOSECONDS));
    }

    public static void writeBounds(MemorySegment target, long offset, Bounds3 bounds) {
        writeVec3(target, offset + NativeAbi.Aabb.MIN, bounds.min());
        writeVec3(target, offset + NativeAbi.Aabb.MAX, bounds.max());
    }

    public static Bounds3 readBounds(MemorySegment source, long offset) {
        return new Bounds3(
                readVec3(source, offset + NativeAbi.Aabb.MIN), readVec3(source, offset + NativeAbi.Aabb.MAX));
    }

    public static void writeSteering(MemorySegment target, SteeringConfig config) {
        target.set(JAVA_INT, NativeAbi.SteeringIntent.MODE, config.mode().nativeValue());
        writeVec3(target, NativeAbi.SteeringIntent.TARGET, config.target());
        writeVec3(target, NativeAbi.SteeringIntent.TARGET_VELOCITY, config.targetVelocity());
        writeVec3(target, NativeAbi.SteeringIntent.UP, config.up());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.MAXIMUM_SPEED, config.maximumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.STOPPING_DISTANCE, config.stoppingDistance());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.SLOWING_DISTANCE, config.slowingDistance());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.SAFE_DISTANCE, config.safeDistance());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.PREDICTION_SECONDS, config.predictionSeconds());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.ORBIT_RADIUS, config.orbitRadius());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.RESPONSE_SECONDS, config.responseSeconds());
        target.set(JAVA_INT, NativeAbi.SteeringIntent.CLOCKWISE, config.clockwise() ? 1 : 0);
    }

    public static void writeVec3(MemorySegment target, long offset, Vec3 value) {
        target.set(JAVA_FLOAT, offset + NativeAbi.Vec3.X, value.x());
        target.set(JAVA_FLOAT, offset + NativeAbi.Vec3.Y, value.y());
        target.set(JAVA_FLOAT, offset + NativeAbi.Vec3.Z, value.z());
    }

    public static Vec3 readVec3(MemorySegment source, long offset) {
        return new Vec3(
                source.get(JAVA_FLOAT, offset + NativeAbi.Vec3.X),
                source.get(JAVA_FLOAT, offset + NativeAbi.Vec3.Y),
                source.get(JAVA_FLOAT, offset + NativeAbi.Vec3.Z));
    }

    private static void writeLongArray(
            Arena arena, MemorySegment target, long addressOffset, long countOffset, List<Long> values) {
        if (values.isEmpty()) {
            target.set(ADDRESS, addressOffset, MemorySegment.NULL);
            target.set(JAVA_LONG, countOffset, 0L);
            return;
        }
        MemorySegment array = arena.allocate(JAVA_LONG, values.size());
        for (int index = 0; index < values.size(); index++) {
            array.setAtIndex(JAVA_LONG, index, values.get(index));
        }
        target.set(ADDRESS, addressOffset, array);
        target.set(JAVA_LONG, countOffset, values.size());
    }

    private static long milliseconds(Duration duration) {
        try {
            return duration.toMillis();
        } catch (ArithmeticException exception) {
            throw new IllegalArgumentException("duration does not fit the native ABI", exception);
        }
    }
}
