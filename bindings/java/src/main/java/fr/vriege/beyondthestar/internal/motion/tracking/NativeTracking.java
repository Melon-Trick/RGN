package fr.vriege.beyondthestar.internal.motion.tracking;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingInfo;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryTrackingStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/** Tracker transport and synchronous callback failure scope. */
public final class NativeTracking {
    private NativeTracking() {}

    public static MemorySegment settings(Arena arena, TrajectoryTrackingConfig config) {
        var out = NativeStructures.structure(arena, NativeAbi.TrajectoryTrackingSettings.SIZE);
        out.set(JAVA_FLOAT, NativeAbi.TrajectoryTrackingSettings.MAXIMUM_DEVIATION, config.maximumDeviation());
        out.set(
                JAVA_FLOAT,
                NativeAbi.TrajectoryTrackingSettings.TARGET_MOVEMENT_THRESHOLD,
                config.targetMovementThreshold());
        out.set(JAVA_FLOAT, NativeAbi.TrajectoryTrackingSettings.PROJECTION_SPACING, config.projectionSpacing());
        out.set(
                JAVA_LONG,
                NativeAbi.TrajectoryTrackingSettings.MAXIMUM_PROJECTION_SAMPLES,
                config.maximumProjectionSamples());
        return out;
    }

    public static TrajectoryTrackingInfo read(MemorySegment info) {
        return new TrajectoryTrackingInfo(
                TrajectoryTrackingStatus.values()[info.get(JAVA_INT, NativeAbi.TrajectoryTrackingInfo.STATUS)],
                info.get(JAVA_FLOAT, NativeAbi.TrajectoryTrackingInfo.PROJECTED_DISTANCE),
                info.get(JAVA_FLOAT, NativeAbi.TrajectoryTrackingInfo.DEVIATION));
    }

    public static TrajectoryTrackingInfo update(
            NativeFunctions functions, MemorySegment tracker, MemorySegment trajectory, Vec3 agent, Vec3 target) {
        return NativeCallbackOwner.invokeChecked(() -> {
            try (var arena = Arena.ofConfined()) {
                var position = arena.allocate(NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
                var destination = arena.allocate(NativeAbi.Size.VEC3, JAVA_FLOAT.byteAlignment());
                NativeGeometry.writeVec3(position, 0, agent);
                NativeGeometry.writeVec3(destination, 0, target);
                var info = NativeStructures.structure(arena, NativeAbi.TrajectoryTrackingInfo.SIZE);
                functions.tracking().trackerUpdate(tracker, trajectory, position, destination, info);
                return read(info);
            }
        });
    }
}
