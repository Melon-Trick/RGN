package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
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
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_INFO);
            nativeFunctions().trajectory().trajectoryInfo(handle(), info);
            return TrajectoryCodec.readInfo(info);
        }
    }

    /**
     * Samples the curve at a distance from its beginning.
     *
     * <p>Use {@code 0} for the first sample and {@link TrajectoryInfo#length()} for the end. Values
     * beyond the fitted length follow native ABI validation/clamping semantics and should not be
     * relied upon by callers.</p>
     *
     * @param distance finite nonnegative distance in world units from trajectory start
     * @return position, tangent, facing, normalized progress, curvature and segment index
     * @throws IllegalArgumentException if {@code distance} is non-finite or negative
     * @throws IllegalStateException if this trajectory is closed
     * @throws NativeException if the distance cannot be sampled
     */
    public TrajectorySample sample(float distance) {
        TrajectoryCodec.requireDistance(distance);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment sample = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_SAMPLE);
            nativeFunctions().trajectory().trajectorySample(handle(), distance, sample);
            return TrajectoryCodec.readSample(sample);
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().trajectory().trajectoryDestroy(current);
    }

    @Override
    protected void afterClose() {
        retainedPath = null;
        retainedVolume = null;
    }
    /** Samples one native fitted span at its local curve parameter.
     * @param span zero-based fitted span index
     * @param parameter finite local parameter in [0,1]
     * @return native position, derivatives and arc-distance metadata */
    public TrajectorySample sampleSpan(long span, float parameter) {
        if (span < 0 || !Float.isFinite(parameter) || parameter < 0 || parameter > 1)
            throw new IllegalArgumentException("invalid span sample");
        try (var arena = Arena.ofConfined()) {
            var sample = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_SAMPLE);
            nativeFunctions().trajectory().trajectorySampleSpan(handle(), span, parameter, sample);
            return TrajectoryCodec.readSample(sample);
        }
    }
}
