package fr.vriege.beyondthestar.navigation.avoidance;

import fr.vriege.beyondthestar.navigation.query.PathResultStatus;

/** Atomic native admission and independent forecast diagnostics.
 * A reactive admission can retain a geometric forecast refusal. Cancellation, staleness,
 * unsupported inputs and budget refusals never masquerade as successful forecasts.
 * @param admission actual published composition
 * @param status forecast outcome
 * @param forecastStatus underlying physical schedule status
 * @param reactive actual-step/reactive solver report
 * @param agent forecast participant associated with the diagnostic
 * @param otherAgent conflicting participant, when available
 * @param forecastSteps measured shared forecast work for this call
 * @param pairChecks measured continuous pair checks for this call
 * @param retainedBytes retained private cache payload
 * @param conflictSeconds relative predicted conflict instant
 * @param reusedRefusal reports a prior refusal during retry pacing, without a new forecast */
public record AvoidanceIntentResult(
        AvoidanceAdmission admission,
        AvoidanceIntentStatus status,
        PathResultStatus forecastStatus,
        AvoidanceStepResult reactive,
        long agent,
        long otherAgent,
        long forecastSteps,
        long pairChecks,
        long retainedBytes,
        double conflictSeconds,
        boolean reusedRefusal) {
    /** Reports whether every participant's next state was published.
     * @return true for any admitted composition */
    public boolean applied() {
        return admission != AvoidanceAdmission.NONE;
    }
}
