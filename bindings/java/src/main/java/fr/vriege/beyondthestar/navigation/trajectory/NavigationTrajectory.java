package fr.vriege.beyondthestar.navigation.trajectory;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;

/**
 * Continuous, distance-parametrized trajectory fitted through a discrete path.
 *
 * <p>The native runtime constructs curve segments, subdivides them according to chord/deviation
 * limits and repairs samples that violate volume clearance. Sampling by distance is suitable for
 * deterministic followers because it is independent of rendering frame rate. The returned tangent
 * and facing are navigation recommendations; a host physics or animation system decides how to
 * realize them.</p>
 *
 * <p>This object retains its source path and volume. Close the trajectory before either source.</p>
 */
@SuppressWarnings("exports")
public final class NavigationTrajectory extends NativeResource {
    @SuppressWarnings("unused")
    private NavigationPath retainedPath;

    @SuppressWarnings("unused")
    private NavigationVolume retainedVolume;

    /**
     * Infrastructure constructor used by volume trajectory fitting.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @param retainedPath source path retained for this trajectory
     * @param retainedVolume source volume retained for this trajectory
     * @hidden
     */
    public NavigationTrajectory(
            NativeFunctions nativeFunctions,
            MemorySegment handle,
            NavigationPath retainedPath,
            NavigationVolume retainedVolume) {
        super(nativeFunctions, handle);
        this.retainedPath = retainedPath;
        this.retainedVolume = retainedVolume;
    }

    /**
     * Reads fitted length, segment/sample counts and source volume revision.
     *
     * @return immutable trajectory metadata
     * @throws IllegalStateException if this trajectory is closed
     * @throws NativeException if metadata cannot be read
     */
    public TrajectoryInfo info() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeMemory.structure(arena, NativeMemory.TRAJECTORY_INFO_SIZE);
            nativeFunctions().trajectoryInfo(handle(), info);
            return new TrajectoryInfo(
                    info.get(JAVA_FLOAT, NativeAbi.TrajectoryInfo.LENGTH),
                    info.get(JAVA_LONG, NativeAbi.TrajectoryInfo.SEGMENT_COUNT),
                    info.get(JAVA_LONG, NativeAbi.TrajectoryInfo.SAMPLE_COUNT),
                    info.get(JAVA_LONG, NativeAbi.TrajectoryInfo.VOLUME_REVISION));
        }
    }

    /**
     * Samples the curve at a distance from its beginning.
     *
     * <p>Use {@code 0} for the first sample and {@link TrajectoryInfo#length()} for the end. Values
     * beyond the fitted length follow native ABI validation/clamping semantics and should not be
     * relied upon by callers.</p>
     *
     * @param distance nonnegative distance in world units from trajectory start
     * @return position, tangent, facing, normalized progress, curvature and segment index
     * @throws IllegalArgumentException if {@code distance} is negative
     * @throws IllegalStateException if this trajectory is closed
     * @throws NativeException if the distance cannot be sampled
     */
    public TrajectorySample sample(float distance) {
        if (distance < 0.0F) {
            throw new IllegalArgumentException("distance cannot be negative");
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment sample = NativeMemory.structure(arena, NativeMemory.TRAJECTORY_SAMPLE_SIZE);
            nativeFunctions().trajectorySample(handle(), distance, sample);
            return new TrajectorySample(
                    NativeMemory.readVec3(sample, NativeAbi.TrajectorySample.POSITION),
                    NativeMemory.readVec3(sample, NativeAbi.TrajectorySample.TANGENT),
                    NativeMemory.readVec3(sample, NativeAbi.TrajectorySample.FACING),
                    sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.DISTANCE),
                    sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.NORMALIZED_DISTANCE),
                    sample.get(JAVA_FLOAT, NativeAbi.TrajectorySample.CURVATURE),
                    sample.get(JAVA_LONG, NativeAbi.TrajectorySample.SEGMENT));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().trajectoryDestroy(current);
    }

    @Override
    protected void afterClose() {
        retainedPath = null;
        retainedVolume = null;
    }
}
