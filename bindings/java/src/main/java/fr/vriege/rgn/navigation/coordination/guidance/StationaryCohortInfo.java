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
        Optional<StationaryCohortGrant> grant) {}
