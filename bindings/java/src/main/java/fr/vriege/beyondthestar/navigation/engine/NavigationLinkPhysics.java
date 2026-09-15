package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;
import java.util.Objects;

/** Callback-local configuration. The owning API validates and publishes after the callback returns. */
public final class NavigationLinkPhysics {
    private NavigationTransitionMotion motion;
    private Vec3 entryDirection;
    private Vec3 exitDirection;
    private float directionToleranceRadians;
    private float minimumSpeed;
    private float maximumSpeed;
    private float durationSeconds;
    private Vec3 gravity;
    private List<Vec3> guidePoints;

    NavigationLinkPhysics() {
        settings(NavigationLinkConstraint.unconstrained());
    }

    /** Starts from a complete existing policy; subsequent setters override only selected fields.
     * @param value existing validated policy
     * @return this configuration
     */
    public NavigationLinkPhysics settings(NavigationLinkConstraint value) {
        Objects.requireNonNull(value, "value");
        motion = value.motion();
        entryDirection = value.entryDirection();
        exitDirection = value.exitDirection();
        directionToleranceRadians = value.directionToleranceRadians();
        minimumSpeed = value.minimumSpeed();
        maximumSpeed = value.maximumSpeed();
        durationSeconds = value.durationSeconds();
        gravity = value.gravity();
        guidePoints = value.guidePoints();
        return this;
    }

    /** Sets motion; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics motion(NavigationTransitionMotion value) {
        motion = Objects.requireNonNull(value, "value");
        return this;
    }

    /** Sets entryDirection; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics entryDirection(Vec3 value) {
        entryDirection = Objects.requireNonNull(value, "value");
        return this;
    }

    /** Sets exitDirection; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics exitDirection(Vec3 value) {
        exitDirection = Objects.requireNonNull(value, "value");
        return this;
    }

    /** Sets directionToleranceRadians; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics directionToleranceRadians(float value) {
        directionToleranceRadians = value;
        return this;
    }

    /** Sets minimumSpeed; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics minimumSpeed(float value) {
        minimumSpeed = value;
        return this;
    }

    /** Sets maximumSpeed; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics maximumSpeed(float value) {
        maximumSpeed = value;
        return this;
    }

    /** Sets durationSeconds; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics durationSeconds(float value) {
        durationSeconds = value;
        return this;
    }

    /** Sets gravity; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics gravity(Vec3 value) {
        gravity = Objects.requireNonNull(value, "value");
        return this;
    }

    /** Sets guidePoints; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationLinkPhysics guidePoints(List<Vec3> value) {
        guidePoints = List.copyOf(value);
        return this;
    }

    NavigationLinkConstraint snapshot() {
        return new NavigationLinkConstraint(
                motion,
                entryDirection,
                exitDirection,
                directionToleranceRadians,
                minimumSpeed,
                maximumSpeed,
                durationSeconds,
                gravity,
                guidePoints);
    }
}
