package fr.vriege.beyondthestar.navigation.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/**
 * Immutable native execution plan for the active provider segment, not the whole multi-domain route.
 * It remains readable after replanning or Engine destruction. Close it to release its shared native
 * curve and corridor. Java does not fit curves or infer which polygons were selected.
 */
@SuppressWarnings("exports")
public final class MotionPlan extends NativeResource {
    /**
     * Infrastructure constructor.
     * @param functions native library instance
     * @param handle independently owned plan handle
     * @hidden
     */
    public MotionPlan(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /**
     * Reads the plan's certification and curve metadata without materializing samples.
     *
     * @return certification status and curve metadata
     */
    public MotionPlanInfo info() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment status = arena.allocate(JAVA_INT);
            MemorySegment curve = NativeMemory.structure(arena, NativeMemory.TRAJECTORY_INFO_SIZE);
            nativeFunctions().motionPlanInfo(handle(), status, curve);
            return new MotionPlanInfo(
                    MotionPlanStatus.fromNative(status.get(JAVA_INT, 0)), TrajectoryCodec.readInfo(curve));
        }
    }

    /**
     * Reads the fitter outcome and constraint identity, including failed attempts.
     * @return immutable diagnostics independent of the plan's subsequent closure
     */
    public MotionPlanDiagnostics diagnostics() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment output = NativeMemory.structure(arena, NativeAbi.Size.MOTION_PLAN_DIAGNOSTICS);
            nativeFunctions().motionPlanDiagnostics(handle(), output);
            return TrajectoryCodec.readDiagnostics(output);
        }
    }

    /**
     * Samples only a certified curve. Discrete fallbacks return native NOT_READY.
     * @param distance finite nonnegative distance from the segment start
     * @return curve position and differential properties
     */
    public TrajectorySample sample(float distance) {
        TrajectoryCodec.requireDistance(distance);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment sample = NativeMemory.structure(arena, NativeMemory.TRAJECTORY_SAMPLE_SIZE);
            nativeFunctions().motionPlanSample(handle(), distance, sample);
            return TrajectoryCodec.readSample(sample);
        }
    }

    /**
     * Copies the original discrete path and its retained metadata.
     *
     * @return independently owned original path; caller closes it
     */
    public NavigationPath sourcePath() {
        try (Arena arena = Arena.ofConfined()) {
            return new NavigationPath(nativeFunctions(), nativeFunctions().motionPlanPath(handle(), arena));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().motionPlanDestroy(current);
    }
}
