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
        Objects.requireNonNull(configuration, "configuration");
        Objects.requireNonNull(terrain, "terrain");
        Objects.requireNonNull(expectedSource, "expectedSource");
        Objects.requireNonNull(initial, "initial");
        Objects.requireNonNull(centerOffset, "centerOffset");
        Objects.requireNonNull(target, "target");
        Objects.requireNonNull(routing, "routing");
        Objects.requireNonNull(visibility, "visibility");
        Objects.requireNonNull(execution, "execution");
        modes = List.copyOf(Objects.requireNonNull(modes, "modes"));
        if (maximumPairChecks < 0) throw new IllegalArgumentException("pair quota must be unsigned");
    }

    /** Creates named synchronous inputs without defaults, native work or permission.
     * Every field is required, including an explicitly chosen zero clearance or revision.
     * Borrowed resources must remain live through native preparation, as for the constructor.
     * @return a mutable construction builder */
    public static Builder builder() {
        return new Builder();
    }

    /** Named construction of one immutable member; this builder owns no native resource.
     * It may be reused. A successful build copies the mode list through the canonical
     * constructor; later builder/list changes cannot change an already built member.
     * No behavior, budget, identity or world value is inferred from another field.
     */
    public static final class Builder {
        private long identity;
        private long intentionRevision;
        private MovementController configuration;
        private RetainedTrajectoryConstraint terrain;
        private TrajectoryConstraintStamp expectedSource;
        private MovementState initial;
        private Vec3 centerOffset;
        private Vec3 target;
        private float bodyRadius;
        private float clearanceRadius;
        private float arrivalPrecision;
        private IncrementalConfig routing;
        private StationaryVisibilityPolicy visibility;
        private long maximumPairChecks;
        private List<MovementPredictionMode> modes;
        private ExecutionControl execution;
        // Presence is structural, not a behavioral default. Zero can be an explicit
        // input, so primitive fields cannot use their value as an omission sentinel.
        private boolean identitySet;
        private boolean intentionRevisionSet;
        private boolean bodyRadiusSet;
        private boolean clearanceRadiusSet;
        private boolean arrivalPrecisionSet;
        private boolean maximumPairChecksSet;

        private Builder() {}

        /** Sets host actor identity.
         * @param value explicit input
         * @return this builder */
        public Builder identity(long value) {
            identity = value;
            identitySet = true;
            return this;
        }

        /** Sets host intention revision.
         * @param value explicit input
         * @return this builder */
        public Builder intentionRevision(long value) {
            intentionRevision = value;
            intentionRevisionSet = true;
            return this;
        }

        /** Sets borrowed profile and controller settings.
         * @param value explicit input
         * @return this builder */
        public Builder configuration(MovementController value) {
            configuration = value;
            return this;
        }

        /** Sets explicit retained Ground oracle.
         * @param value explicit input
         * @return this builder */
        public Builder terrain(RetainedTrajectoryConstraint value) {
            terrain = value;
            return this;
        }

        /** Sets caller frozen world stamp.
         * @param value explicit input
         * @return this builder */
        public Builder expectedSource(TrajectoryConstraintStamp value) {
            expectedSource = value;
            return this;
        }

        /** Sets complete physical state at exact rest.
         * @param value explicit input
         * @return this builder */
        public Builder initial(MovementState value) {
            initial = value;
            return this;
        }

        /** Sets physical center relative to the anchor.
         * @param value explicit input
         * @return this builder */
        public Builder centerOffset(Vec3 value) {
            centerOffset = value;
            return this;
        }

        /** Sets requested endpoint.
         * @param value explicit input
         * @return this builder */
        public Builder target(Vec3 value) {
            target = value;
            return this;
        }

        /** Sets enclosing physical sphere radius.
         * @param value explicit input
         * @return this builder */
        public Builder bodyRadius(float value) {
            bodyRadius = value;
            bodyRadiusSet = true;
            return this;
        }

        /** Sets explicit extra terrain clearance, including zero.
         * @param value explicit input
         * @return this builder */
        public Builder clearanceRadius(float value) {
            clearanceRadius = value;
            clearanceRadiusSet = true;
            return this;
        }

        /** Sets endpoint precision.
         * @param value explicit input
         * @return this builder */
        public Builder arrivalPrecision(float value) {
            arrivalPrecision = value;
            arrivalPrecisionSet = true;
            return this;
        }

        /** Sets native routing limits and shared ledger.
         * @param value explicit input
         * @return this builder */
        public Builder routing(IncrementalConfig value) {
            routing = value;
            return this;
        }

        /** Sets explicit visibility representation.
         * @param value explicit input
         * @return this builder */
        public Builder visibility(StationaryVisibilityPolicy value) {
            visibility = value;
            return this;
        }

        /** Sets member cumulative geometric quota.
         * @param value explicit input
         * @return this builder */
        public Builder maximumPairChecks(long value) {
            maximumPairChecks = value;
            maximumPairChecksSet = true;
            return this;
        }

        /** Sets ordered authorized modes, copied at build.
         * @param value explicit input
         * @return this builder */
        public Builder modes(List<MovementPredictionMode> value) {
            modes = value;
            return this;
        }

        /** Sets member execution control.
         * @param value explicit input
         * @return this builder */
        public Builder execution(ExecutionControl value) {
            execution = value;
            return this;
        }

        /** Builds named inputs using the canonical member validation and list snapshot.
         * No world callback, native call, reservation or movement occurs.
         * @return immutable member with exactly the supplied values
         * @throws IllegalStateException if a primitive input was omitted
         * @throws NullPointerException if a reference input or mode is null
         * @throws IllegalArgumentException if the geometric quota is negative */
        public StationaryCohortMember build() {
            requireSet(identitySet, "identity");
            requireSet(intentionRevisionSet, "intentionRevision");
            requireSet(bodyRadiusSet, "bodyRadius");
            requireSet(clearanceRadiusSet, "clearanceRadius");
            requireSet(arrivalPrecisionSet, "arrivalPrecision");
            requireSet(maximumPairChecksSet, "maximumPairChecks");
            return new StationaryCohortMember(
                    identity,
                    intentionRevision,
                    configuration,
                    terrain,
                    expectedSource,
                    initial,
                    centerOffset,
                    target,
                    bodyRadius,
                    clearanceRadius,
                    arrivalPrecision,
                    routing,
                    visibility,
                    maximumPairChecks,
                    modes,
                    execution);
        }

        private static void requireSet(boolean supplied, String field) {
            if (!supplied) throw new IllegalStateException("Missing required cohort field: " + field);
        }
    }
}
