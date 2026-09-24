package fr.vriege.beyondthestar.navigation.coordination;

import java.util.Objects;

/** A proposed reachable matching and its atomic physical admission outcome.
 * Both statuses must succeed before the group starts. Assignment agent identities are
 * one-based indices in the submitted observation list.
 * @param placement matching based on per-agent fine paths and physical duration
 * @param admission schedule publication and failure diagnostics
 */
public record FormationExecution(FormationResult placement, ReservationRecovery admission) {
    /** Validates owned outcomes.
     * @param placement matching
     * @param admission physical publication
     */
    public FormationExecution {
        Objects.requireNonNull(placement);
        Objects.requireNonNull(admission);
    }
}
