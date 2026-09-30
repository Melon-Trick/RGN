package fr.vriege.beyondthestar.navigation.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.action.NativeActionCodec;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.Optional;

/**
 * Immutable native execution plan with independently inspectable provider segments and departures.
 * Composite plans have no single sampleable curve; sample each certified segment instead.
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
            MemorySegment curve = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_INFO);
            nativeFunctions().trajectory().motionPlanInfo(handle(), status, curve);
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
            MemorySegment output = NativeStructures.structure(arena, NativeAbi.Size.MOTION_PLAN_DIAGNOSTICS);
            nativeFunctions().trajectory().motionPlanDiagnostics(handle(), output);
            return TrajectoryCodec.readDiagnostics(output);
        }
    }

    /**
     * Reads the number of provider-local segments without copying any geometry.
     * @return segment count, one for a standalone leaf
     */
    public long segmentCount() {
        try (Arena arena = Arena.ofConfined()) {
            return nativeFunctions().trajectory().motionPlanSegmentCount(handle(), arena);
        }
    }

    /**
     * Captures a provider-local leaf independently of the parent lifetime.
     * @param index zero-based segment index
     * @return closeable leaf and its range in this plan's original path
     */
    public MotionPlanSegment segment(long index) {
        if (index < 0) {
            throw new IllegalArgumentException("segment index must be nonnegative");
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.MOTION_PLAN_SEGMENT_INFO);
            MotionPlan leaf = new MotionPlan(
                    nativeFunctions(), nativeFunctions().trajectory().motionPlanSegment(handle(), index, info, arena));
            try {
                return new MotionPlanSegment(TrajectoryCodec.readSegmentInfo(info), leaf);
            } catch (RuntimeException | Error failure) {
                leaf.close();
                throw failure;
            }
        }
    }

    /**
     * Copies the explicit departure and its motion envelope, without running the action.
     * @param index segment preceding the departure
     * @return empty for the final segment; otherwise immutable action data
     */
    public Optional<MotionPlanAction> departure(long index) {
        if (index < 0) {
            throw new IllegalArgumentException("segment index must be nonnegative");
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.MOTION_PLAN_ACTION_INFO);
            if (!nativeFunctions().trajectory().motionPlanDeparture(handle(), index, info)) {
                return Optional.empty();
            }
            int count = Math.toIntExact(info.get(JAVA_LONG, NativeAbi.MotionPlanActionInfo.GUIDE_POINT_COUNT));
            ArrayList<Vec3> guide = new ArrayList<>(count);
            MemorySegment point = arena.allocate(NativeAbi.Size.VEC3);
            for (int i = 0; i < count; i++) {
                nativeFunctions().trajectory().motionPlanDepartureGuidePoint(handle(), index, i, point);
                guide.add(NativeGeometry.readVec3(point, 0));
            }
            return Optional.of(NativeActionCodec.readAction(info, guide));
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
            MemorySegment sample = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_SAMPLE);
            nativeFunctions().trajectory().motionPlanSample(handle(), distance, sample);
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
            return new NavigationPath(
                    nativeFunctions(), nativeFunctions().trajectory().motionPlanPath(handle(), arena));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().trajectory().motionPlanDestroy(current);
    }
}
