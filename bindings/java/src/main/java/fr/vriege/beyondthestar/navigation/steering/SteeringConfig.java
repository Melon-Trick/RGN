package fr.vriege.beyondthestar.navigation.steering;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;

/**
 * Local intent policy; safety is enforced by the subsequent avoidance and world constraints.
 * @param mode selected native behavior
 * @param target observed target position in world units
 * @param targetVelocity observed target velocity in world units per second
 * @param up nonzero normal of the orbit plane
 * @param maximumSpeed nonnegative speed cap in world units per second
 * @param stoppingDistance arrival dead zone in world units
 * @param slowingDistance braking distance in world units, greater than the stopping distance
 * @param safeDistance distance at which fleeing stops, in world units
 * @param predictionSeconds maximum prediction horizon in seconds
 * @param orbitRadius positive desired orbit radius in world units
 * @param responseSeconds positive orbit correction response time in seconds
 * @param clockwise whether to orbit clockwise about up
 */
public record SteeringConfig(
        SteeringMode mode,
        Vec3 target,
        Vec3 targetVelocity,
        Vec3 up,
        float maximumSpeed,
        float stoppingDistance,
        float slowingDistance,
        float safeDistance,
        float predictionSeconds,
        float orbitRadius,
        float responseSeconds,
        boolean clockwise) {
    /** Validates finite observations and the documented policy ranges. */
    public SteeringConfig {
        Objects.requireNonNull(mode);
        Objects.requireNonNull(target);
        Objects.requireNonNull(targetVelocity);
        Objects.requireNonNull(up);
        if (up.equals(Vec3.ZERO)
                || !Float.isFinite(maximumSpeed)
                || maximumSpeed < 0
                || !Float.isFinite(stoppingDistance)
                || stoppingDistance < 0
                || !Float.isFinite(slowingDistance)
                || slowingDistance <= stoppingDistance
                || !Float.isFinite(safeDistance)
                || safeDistance <= 0
                || !Float.isFinite(predictionSeconds)
                || predictionSeconds < 0
                || !Float.isFinite(orbitRadius)
                || orbitRadius <= 0
                || !Float.isFinite(responseSeconds)
                || responseSeconds <= 0) throw new IllegalArgumentException("invalid steering policy");
    }

    /** Returns the shared default policy.
     * @return schema-defined local intent defaults */
    public static SteeringConfig defaults() {
        return new SteeringConfig(
                SteeringMode.ARRIVE,
                Vec3.ZERO,
                Vec3.ZERO,
                new Vec3(0, 0, 1),
                NavigationDefaults.Steering.Intent.MAXIMUM_SPEED,
                NavigationDefaults.Steering.Intent.STOPPING_DISTANCE,
                NavigationDefaults.Steering.Intent.SLOWING_DISTANCE,
                NavigationDefaults.Steering.Intent.SAFE_DISTANCE,
                NavigationDefaults.Steering.Intent.PREDICTION_SECONDS,
                NavigationDefaults.Steering.Intent.ORBIT_RADIUS,
                NavigationDefaults.Steering.Intent.RESPONSE_SECONDS,
                false);
    }
}
