package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.movement.MovementController;
import fr.vriege.rgn.navigation.movement.MovementPredictionMode;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import fr.vriege.rgn.runtime.ExecutionControl;
import java.util.List;
import java.util.Objects;

/** Synchronous input captured natively before the first world callback.
 * The configuration controller supplies profile/settings only; no path is required or reused.
 * Callers serialize mutation of its native configuration during preparation.
 * @param identity host actor identity
 * @param intentionRevision host intention revision, to revalidate before publication
 * @param configuration controller supplying profile/tracking/fitting settings
 * @param terrain explicit retained immutable Ground oracle
 * @param expectedSource caller's frozen world stamp
 * @param initial complete physical state at exact rest
 * @param centerOffset physical reservation center relative to the anchor
 * @param target requested endpoint
 * @param bodyRadius enclosing body sphere, at least profile radius
 * @param clearanceRadius nonnegative extra clearance of the compatible terrain oracle; baked Ground may use zero
 * @param arrivalPrecision endpoint precision, no larger than controller arrival tolerance
 * @param routing routing limits and compatible optional ledger
 * @param visibility native visibility representation
 * @param maximumPairChecks member's cumulative geometric quota
 * @param modes explicit ordered authorized prediction modes
 * @param execution member control, combined with the collective control
 */
public record StationaryCohortMember(
        long identity,
        long intentionRevision,
        MovementController configuration,
        RetainedTrajectoryConstraint terrain,
        TrajectoryConstraintStamp expectedSource,
        MovementState initial,
        Vec3 centerOffset,
        Vec3 target,
        float bodyRadius,
        float clearanceRadius,
        float arrivalPrecision,
        IncrementalConfig routing,
        StationaryVisibilityPolicy visibility,
        long maximumPairChecks,
        List<MovementPredictionMode> modes,
        ExecutionControl execution) {
    /** Freezes the list; native owns the complete configuration before callbacks. */
    public StationaryCohortMember {
        Objects.requireNonNull(configuration);
        Objects.requireNonNull(terrain);
        Objects.requireNonNull(expectedSource);
        Objects.requireNonNull(initial);
        Objects.requireNonNull(centerOffset);
        Objects.requireNonNull(target);
        Objects.requireNonNull(routing);
        Objects.requireNonNull(visibility);
        Objects.requireNonNull(execution);
        modes = List.copyOf(modes);
        if (maximumPairChecks < 0) throw new IllegalArgumentException("pair quota must be unsigned");
    }
}
