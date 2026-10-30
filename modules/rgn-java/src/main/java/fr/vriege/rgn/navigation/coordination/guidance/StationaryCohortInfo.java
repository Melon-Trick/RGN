package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.navigation.movement.MovementPreparationStatus;
import java.util.Optional;

/** Immutable cumulative work; a successful private preparation is not publication authority.
 * @param status native outcome
 * @param members retained members, zero on refusal
 * @param orders visited trials including rejected ones; certified impossible prefix subtrees are pruned
 * @param candidates candidate preparations attempted
 * @param certificates complete-order certificates attempted, excluding the initial occupancy check
 * @param physicalSteps cumulative physical forecast steps
 * @param certificateChecks cumulative geometric checks including initial occupancy
 * @param observedAdmittedBytes shared-ledger checkpoint, not peak or RSS
 * @param beginSeconds common absolute begin, meaningful on success
 * @param endSeconds common occupied horizon, meaningful on success
 * @param exhaustedOrderSpace every permutation was tried or excluded by a certified reusable prefix refusal
 * @param grant retained explicit grant on success only
 * @param initialConflict first witnessed initial tube conflict, present on that refusal only
 */
public record StationaryCohortInfo(
        MovementPreparationStatus status,
        long members,
        long orders,
        long candidates,
        long certificates,
        long physicalSteps,
        long certificateChecks,
        long observedAdmittedBytes,
        double beginSeconds,
        double endSeconds,
        boolean exhaustedOrderSpace,
        Optional<StationaryCohortGrant> grant,
        Optional<StationaryCohortInitialConflict> initialConflict) {
    /** Compatible construction for diagnostics without an initial-conflict receipt.
     * @param status native outcome
     * @param members retained members
     * @param orders visited trials
     * @param candidates candidate preparations
     * @param certificates complete-order certificates
     * @param physicalSteps cumulative forecast work
     * @param certificateChecks cumulative geometric work
     * @param observedAdmittedBytes shared-ledger checkpoint
     * @param beginSeconds common begin on success
     * @param endSeconds common end on success
     * @param exhaustedOrderSpace every order tried or excluded
     * @param grant retained grant on success
     */
    public StationaryCohortInfo(
            MovementPreparationStatus status,
            long members,
            long orders,
            long candidates,
            long certificates,
            long physicalSteps,
            long certificateChecks,
            long observedAdmittedBytes,
            double beginSeconds,
            double endSeconds,
            boolean exhaustedOrderSpace,
            Optional<StationaryCohortGrant> grant) {
        this(
                status,
                members,
                orders,
                candidates,
                certificates,
                physicalSteps,
                certificateChecks,
                observedAdmittedBytes,
                beginSeconds,
                endSeconds,
                exhaustedOrderSpace,
                grant,
                Optional.empty());
    }
}
