package fr.vriege.beyondthestar.navigation.engine.actions;

import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanAction;

/** Immutable request from an isolated forecast, with no live acknowledgement handle.
 * @param executionId isolated execution identity
 * @param requestId captured route request
 * @param segmentIndex segment before departure
 * @param elapsedSeconds current isolated action clock, before this tick
 * @param timeoutSeconds execution timeout
 * @param traversal complete envelope and provenance
 * @param requireLandingSupport whether a supported landing must be observed
 */
public record ActionPredictionContext(
        long executionId,
        long requestId,
        long segmentIndex,
        float elapsedSeconds,
        float timeoutSeconds,
        MotionPlanAction traversal,
        boolean requireLandingSupport) {}
