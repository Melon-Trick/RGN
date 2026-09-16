package fr.vriege.beyondthestar.navigation.steering;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;
import java.util.function.Consumer;

/** Callback-local fluent settings, with no terminal builder call. */
public final class SteeringSetup {
    private SteeringMode mode;
    private Vec3 target;
    private Vec3 targetVelocity;
    private Vec3 up;
    private float maximumSpeed;
    private float stoppingDistance;
    private float slowingDistance;
    private float safeDistance;
    private float predictionSeconds;
    private float orbitRadius;
    private float responseSeconds;
    private boolean clockwise;

    private SteeringSetup() {
        var d = SteeringConfig.defaults();
        mode = d.mode();
        target = d.target();
        targetVelocity = d.targetVelocity();
        up = d.up();
        maximumSpeed = d.maximumSpeed();
        stoppingDistance = d.stoppingDistance();
        slowingDistance = d.slowingDistance();
        safeDistance = d.safeDistance();
        predictionSeconds = d.predictionSeconds();
        orbitRadius = d.orbitRadius();
        responseSeconds = d.responseSeconds();
        clockwise = d.clockwise();
    }

    /** Sets selected native behavior.
     * @param value selected native behavior
     * @return this configuration
     */
    public SteeringSetup mode(SteeringMode value) {
        mode = value;
        return this;
    }

    /** Sets observed target position in world units.
     * @param value observed target position in world units
     * @return this configuration
     */
    public SteeringSetup target(Vec3 value) {
        target = value;
        return this;
    }

    /** Sets observed target velocity in world units per second.
     * @param value observed target velocity in world units per second
     * @return this configuration
     */
    public SteeringSetup targetVelocity(Vec3 value) {
        targetVelocity = value;
        return this;
    }

    /** Sets nonzero normal of the orbit plane.
     * @param value nonzero normal of the orbit plane
     * @return this configuration
     */
    public SteeringSetup up(Vec3 value) {
        up = value;
        return this;
    }

    /** Sets nonnegative speed cap in world units per second.
     * @param value nonnegative speed cap in world units per second
     * @return this configuration
     */
    public SteeringSetup maximumSpeed(float value) {
        maximumSpeed = value;
        return this;
    }

    /** Sets arrival dead zone in world units.
     * @param value arrival dead zone in world units
     * @return this configuration
     */
    public SteeringSetup stoppingDistance(float value) {
        stoppingDistance = value;
        return this;
    }

    /** Sets braking distance in world units, greater than the stopping distance.
     * @param value braking distance in world units, greater than the stopping distance
     * @return this configuration
     */
    public SteeringSetup slowingDistance(float value) {
        slowingDistance = value;
        return this;
    }

    /** Sets distance at which fleeing stops, in world units.
     * @param value distance at which fleeing stops, in world units
     * @return this configuration
     */
    public SteeringSetup safeDistance(float value) {
        safeDistance = value;
        return this;
    }

    /** Sets maximum prediction horizon in seconds.
     * @param value maximum prediction horizon in seconds
     * @return this configuration
     */
    public SteeringSetup predictionSeconds(float value) {
        predictionSeconds = value;
        return this;
    }

    /** Sets positive desired orbit radius in world units.
     * @param value positive desired orbit radius in world units
     * @return this configuration
     */
    public SteeringSetup orbitRadius(float value) {
        orbitRadius = value;
        return this;
    }

    /** Sets positive orbit correction response time in seconds.
     * @param value positive orbit correction response time in seconds
     * @return this configuration
     */
    public SteeringSetup responseSeconds(float value) {
        responseSeconds = value;
        return this;
    }

    /** Sets whether to orbit clockwise about up.
     * @param value whether to orbit clockwise about up
     * @return this configuration
     */
    public SteeringSetup clockwise(boolean value) {
        clockwise = value;
        return this;
    }

    /** Applies a callback to fresh defaults.
     * @param configure configuration callback
     * @return validated immutable policy
     */
    public static SteeringConfig configured(Consumer<SteeringSetup> configure) {
        var setup = new SteeringSetup();
        Objects.requireNonNull(configure).accept(setup);
        return new SteeringConfig(
                setup.mode,
                setup.target,
                setup.targetVelocity,
                setup.up,
                setup.maximumSpeed,
                setup.stoppingDistance,
                setup.slowingDistance,
                setup.safeDistance,
                setup.predictionSeconds,
                setup.orbitRadius,
                setup.responseSeconds,
                setup.clockwise);
    }
}
