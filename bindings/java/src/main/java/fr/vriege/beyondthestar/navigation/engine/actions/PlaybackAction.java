package fr.vriege.beyondthestar.navigation.engine.actions;

import fr.vriege.beyondthestar.navigation.engine.NavigationPlayback;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanAction;
import java.util.Objects;

/** Immutable request scoped to an isolated playback, never a live agent acknowledgement.
 * @param playback originating playback
 * @param executionId execution identity
 * @param requestId route request identity
 * @param segmentIndex current segment
 * @param elapsedSeconds elapsed action time
 * @param timeoutSeconds configured action timeout
 * @param traversal action envelope
 * @param brakingRequested immutable braking intent for this execution or isolated forecast
 * @param requireLandingSupport whether landing requires support
 */
public record PlaybackAction(
        NavigationPlayback playback,
        long executionId,
        long requestId,
        long segmentIndex,
        float elapsedSeconds,
        float timeoutSeconds,
        MotionPlanAction traversal,
        boolean requireLandingSupport,
        boolean brakingRequested) {
    /** Compatibility constructor without a braking intent.
     * @param playback originating playback
     * @param executionId execution identity
     * @param requestId route request identity
     * @param segmentIndex current segment
     * @param elapsedSeconds elapsed action time
     * @param timeoutSeconds configured action timeout
     * @param traversal action envelope
     * @param requireLandingSupport whether landing requires support
     */
    public PlaybackAction(
            NavigationPlayback playback,
            long executionId,
            long requestId,
            long segmentIndex,
            float elapsedSeconds,
            float timeoutSeconds,
            MotionPlanAction traversal,
            boolean requireLandingSupport) {
        this(
                playback,
                executionId,
                requestId,
                segmentIndex,
                elapsedSeconds,
                timeoutSeconds,
                traversal,
                requireLandingSupport,
                false);
    }

    /** Validates ownership and payload. */
    public PlaybackAction {
        Objects.requireNonNull(playback, "playback");
        Objects.requireNonNull(traversal, "traversal");
    }
}
