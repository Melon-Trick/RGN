package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/**
 * Optional physical envelope for a semantic connection between navigation regions.
 *
 * @param motion traversal model
 * @param entryDirection required source direction for constrained motion
 * @param exitDirection expected destination direction
 * @param directionToleranceRadians accepted angular error
 * @param minimumSpeed minimum traversal speed
 * @param maximumSpeed maximum traversal speed
 * @param durationSeconds expected traversal duration
 * @param gravity acceleration applied to ballistic traversal
 * @param guidePoints ordered path used by guided traversal
 */
public record NavigationLinkConstraint(
        NavigationTransitionMotion motion,
        Vec3 entryDirection,
        Vec3 exitDirection,
        float directionToleranceRadians,
        float minimumSpeed,
        float maximumSpeed,
        float durationSeconds,
        Vec3 gravity,
        List<Vec3> guidePoints) {
    /** Validates the complete motion envelope and defensively copies guide points. */
    public NavigationLinkConstraint {
        Objects.requireNonNull(motion, "motion");
        Objects.requireNonNull(entryDirection, "entryDirection");
        Objects.requireNonNull(exitDirection, "exitDirection");
        Objects.requireNonNull(gravity, "gravity");
        guidePoints = List.copyOf(guidePoints);
        if (!Float.isFinite(directionToleranceRadians)
                || directionToleranceRadians < 0.0F
                || directionToleranceRadians > (float) Math.PI
                || !Float.isFinite(minimumSpeed)
                || minimumSpeed < 0.0F
                || !Float.isFinite(maximumSpeed)
                || maximumSpeed < minimumSpeed
                || !Float.isFinite(durationSeconds)
                || durationSeconds < 0.0F) {
            throw new IllegalArgumentException("invalid navigation-link constraint");
        }
        if (motion == NavigationTransitionMotion.BALLISTIC
                && (durationSeconds == 0.0F || maximumSpeed == 0.0F || entryDirection.lengthSquared() <= 0.5F)) {
            throw new IllegalArgumentException("ballistic links require direction, speed and duration");
        }
        if (motion == NavigationTransitionMotion.GUIDED && (maximumSpeed == 0.0F || guidePoints.size() < 2)) {
            throw new IllegalArgumentException("guided links require speed and at least two guide points");
        }
    }

    /** Configures a shared physical envelope without publishing a link.
     * @param configure callback-local chained settings
     * @return immutable validated envelope */
    public static NavigationLinkConstraint configure(Consumer<NavigationLinkPhysics> configure) {
        var setup = new NavigationLinkPhysics();
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
    }

    /**
     * Returns the zero-configuration constraint used by ordinary host-controlled links.
     *
     * @return immutable unconstrained traversal policy
     */
    public static NavigationLinkConstraint unconstrained() {
        return new NavigationLinkConstraint(
                NavigationTransitionMotion.UNCONSTRAINED,
                Vec3.ZERO,
                Vec3.ZERO,
                (float) Math.PI,
                0.0F,
                0.0F,
                0.0F,
                Vec3.ZERO,
                List.of());
    }
}
