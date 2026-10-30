package fr.vriege.rgn.navigation.models;

import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import java.util.Objects;
import java.util.Optional;

/**
 * Immutable facts supplied by the native producer for this call only. A source stamp
 * does not certify host contacts, actuation or fresh observation validity. This receipt
 * grants no authority and must not be reused to apply a previous proposal.
 * @param origin actual native producer, independent of completion and model work
 * @param constraint prepared-segment source when supplied by the native owner
 */
public record DrivenStepReceipt(DrivenStepOrigin origin, Optional<TrajectoryConstraintStamp> constraint) {
    /** Requires explicit origin and optional source metadata. */
    public DrivenStepReceipt {
        Objects.requireNonNull(origin, "origin");
        Objects.requireNonNull(constraint, "constraint");
    }
}
