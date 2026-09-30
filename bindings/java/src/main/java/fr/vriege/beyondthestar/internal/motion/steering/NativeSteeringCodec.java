package fr.vriege.beyondthestar.internal.motion.steering;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.steering.SteeringConfig;
import java.lang.foreign.MemorySegment;

/** Internal ABI codec owned by steering. */
public final class NativeSteeringCodec {
    static {
        NativeStructures.requireSupportedRuntime();
    }

    private NativeSteeringCodec() {}

    public static void writeSteering(MemorySegment target, SteeringConfig config) {
        target.set(JAVA_INT, NativeAbi.SteeringIntent.MODE, config.mode().nativeValue());
        NativeGeometry.writeVec3(target, NativeAbi.SteeringIntent.TARGET, config.target());
        NativeGeometry.writeVec3(target, NativeAbi.SteeringIntent.TARGET_VELOCITY, config.targetVelocity());
        NativeGeometry.writeVec3(target, NativeAbi.SteeringIntent.UP, config.up());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.MAXIMUM_SPEED, config.maximumSpeed());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.STOPPING_DISTANCE, config.stoppingDistance());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.SLOWING_DISTANCE, config.slowingDistance());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.SAFE_DISTANCE, config.safeDistance());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.PREDICTION_SECONDS, config.predictionSeconds());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.ORBIT_RADIUS, config.orbitRadius());
        target.set(JAVA_FLOAT, NativeAbi.SteeringIntent.RESPONSE_SECONDS, config.responseSeconds());
        target.set(JAVA_INT, NativeAbi.SteeringIntent.CLOCKWISE, config.clockwise() ? 1 : 0);
    }
}
