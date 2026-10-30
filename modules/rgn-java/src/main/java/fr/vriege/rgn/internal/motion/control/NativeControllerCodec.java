package fr.vriege.rgn.internal.motion.control;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.motion.trajectory.NativeTrajectoryCodec;
import fr.vriege.rgn.navigation.movement.MovementCommand;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementProgress;
import fr.vriege.rgn.navigation.movement.MovementProgressStatus;
import fr.vriege.rgn.navigation.movement.MovementState;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by control. */
public final class NativeControllerCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeControllerCodec() {}

    public static void writeControllerConfig(MemorySegment target, MovementControllerConfig config) {
        target.set(JAVA_FLOAT, NativeAbi.ControllerConfig.ARRIVAL_TOLERANCE, config.arrivalTolerance());
        target.set(
                JAVA_INT,
                NativeAbi.ControllerConfig.PREDICTION_MODE,
                config.predictionMode().nativeValue());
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
        NativeStructures.initializeHeader(motion, NativeAbi.Size.MOTION_PLAN_CONFIG);
        MemorySegment fitting = motion.asSlice(NativeAbi.MotionPlanConfig.FITTING, NativeAbi.Size.TRAJECTORY_CONFIG);
        NativeStructures.initializeHeader(fitting, NativeAbi.Size.TRAJECTORY_CONFIG);
        NativeTrajectoryCodec.writeTrajectoryConfig(fitting, config.motionPlan().fitting());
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
        NativeTrajectoryCodec.writeSmoothingConfig(smoothing, policy);
    }

    public static void writeMovementState(MemorySegment target, MovementState state) {
        NativeGeometry.writeVec3(target, NativeAbi.MovementState.POSITION, state.position());
        NativeGeometry.writeVec3(target, NativeAbi.MovementState.VELOCITY, state.velocity());
        NativeGeometry.writeVec3(target, NativeAbi.MovementState.ACCELERATION, state.acceleration());
        NativeGeometry.writeVec3(target, NativeAbi.MovementState.FORWARD, state.forward());
        NativeGeometry.writeVec3(target, NativeAbi.MovementState.UP, state.up());
        target.set(JAVA_INT, NativeAbi.MovementState.SUPPORT, state.support().nativeValue());
    }

    public static MovementCommand readMovementCommand(MemorySegment source, long offset) {
        return new MovementCommand(
                NativeGeometry.readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_DIRECTION),
                NativeGeometry.readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_VELOCITY),
                NativeGeometry.readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_ACCELERATION),
                NativeGeometry.readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_JERK),
                NativeGeometry.readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_FORWARD),
                NativeGeometry.readVec3(source, offset + NativeAbi.MovementCommand.DESIRED_UP),
                NativeGeometry.readVec3(source, offset + NativeAbi.MovementCommand.TARGET),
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
}
