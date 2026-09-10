package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.ArrayList;
import java.util.List;
import java.util.OptionalLong;

/** Failed atomic LOD build, retaining native phase and attempted-level diagnostics. */
public final class GroundLodBuildException extends NativeException {
    private static final long serialVersionUID = 1L;
    /** Last native build phase reached. */
    private final GroundLodBuildStage stage;
    /** Failed level index, or -1 for a failure shared by all levels. */
    private final long failedLevel;
    /** Triangle count captured before the failure. */
    private final long inputTriangleCount;
    /** Diagnostic results for the levels attempted before failure. */
    private final ArrayList<GroundStreamingUpdate> attemptedUpdates;

    GroundLodBuildException(
            NativeException cause,
            GroundLodBuildStage stage,
            long failedLevel,
            long inputTriangleCount,
            List<GroundStreamingUpdate> attemptedUpdates) {
        super(cause.status(), cause.getMessage());
        initCause(cause);
        this.stage = stage;
        this.failedLevel = failedLevel;
        this.inputTriangleCount = inputTriangleCount;
        this.attemptedUpdates = new ArrayList<>(List.copyOf(attemptedUpdates));
    }

    /** Returns the last native phase reached.
     * @return failing phase
     */
    public GroundLodBuildStage stage() {
        return stage;
    }

    /** Returns the zero-based failed level, absent for shared capture/publication failures.
     * @return failed level when the failure is local to one level
     */
    public OptionalLong failedLevel() {
        return failedLevel == -1 ? OptionalLong.empty() : OptionalLong.of(failedLevel);
    }

    /** Returns the native capture count (or the count proving an input-budget overflow).
     * @return captured or rejected input count
     */
    public long inputTriangleCount() {
        return inputTriangleCount;
    }

    /** Returns the attempted build prefix, including a failed build when one was attempted.
     * These updates describe private construction, not partially published regions.
     * @return immutable per-level telemetry
     */
    public List<GroundStreamingUpdate> attemptedUpdates() {
        return List.copyOf(attemptedUpdates);
    }
}
