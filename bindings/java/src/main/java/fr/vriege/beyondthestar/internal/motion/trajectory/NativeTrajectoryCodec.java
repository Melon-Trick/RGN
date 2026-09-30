package fr.vriege.beyondthestar.internal.motion.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by trajectory. */
public final class NativeTrajectoryCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeTrajectoryCodec() {}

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
}
