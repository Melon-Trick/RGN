package fr.vriege.beyondthestar.navigation.trajectory;

import java.util.Objects;
import java.util.Optional;

/**
 * Immutable native fitting diagnostics, readable even for a discrete fallback.
 * @param fittingStatus outcome, including NOT_ATTEMPTED for unmet prerequisites
 * @param constraintStamp constraint submitted to fitting; empty if none was submitted
 */
public record MotionPlanDiagnostics(
        TrajectoryFittingStatus fittingStatus, Optional<TrajectoryConstraintStamp> constraintStamp) {
    /** Validates the diagnostic container without reinterpreting native policy. */
    public MotionPlanDiagnostics {
        Objects.requireNonNull(fittingStatus, "fittingStatus");
        Objects.requireNonNull(constraintStamp, "constraintStamp");
    }
}
