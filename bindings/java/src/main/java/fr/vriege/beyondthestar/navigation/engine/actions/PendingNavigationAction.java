package fr.vriege.beyondthestar.navigation.engine.actions;

import fr.vriege.beyondthestar.navigation.engine.NavigationEngineAgent;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanAction;
import java.util.Objects;

/**
 * Immutable complete host request. Capturing it does not execute movement or advance time.
 * Retaining it after cancellation is safe, but its acknowledgement will be rejected.
 * @param agent originating agent; acknowledgement by any other agent is rejected
 * @param executionId exact native execution identity
 * @param requestId owning movement request
 * @param segmentIndex continuous segment immediately before the action
 * @param elapsedSeconds elapsed native update time at capture
 * @param timeoutSeconds native execution timeout
 * @param traversal exact endpoints, provenance and motion envelope, including copied guide points
 * @param brakingRequested immutable braking intent for this execution or isolated forecast
 * @param requireLandingSupport physical support requirement captured with this execution
 */
public record PendingNavigationAction(
        NavigationEngineAgent agent,
        long executionId,
        long requestId,
        long segmentIndex,
        float elapsedSeconds,
        float timeoutSeconds,
        MotionPlanAction traversal,
        boolean requireLandingSupport,
        boolean brakingRequested) {
    /** Compatibility constructor without a braking intent.
     * @param agent originating agent; acknowledgement by any other agent is rejected
     * @param executionId exact native execution identity
     * @param requestId owning movement request
     * @param segmentIndex continuous segment immediately before the action
     * @param elapsedSeconds elapsed native update time at capture
     * @param timeoutSeconds native execution timeout
     * @param traversal exact endpoints, provenance and motion envelope, including copied guide points
     * @param requireLandingSupport physical support requirement captured with this execution
     */
    public PendingNavigationAction(
            NavigationEngineAgent agent,
            long executionId,
            long requestId,
            long segmentIndex,
            float elapsedSeconds,
            float timeoutSeconds,
            MotionPlanAction traversal,
            boolean requireLandingSupport) {
        this(
                agent,
                executionId,
                requestId,
                segmentIndex,
                elapsedSeconds,
                timeoutSeconds,
                traversal,
                requireLandingSupport,
                false);
    }

    /** Requires a complete action payload. */
    public PendingNavigationAction {
        Objects.requireNonNull(agent, "agent");
        Objects.requireNonNull(traversal, "traversal");
    }
}
