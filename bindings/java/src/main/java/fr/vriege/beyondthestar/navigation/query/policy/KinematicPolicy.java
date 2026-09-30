package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;

/**
 * Kinematic costs and optional final-facing constraint.
 *
 * @param verticalMovementCostMultiplier cost multiplier for vertical travel
 * @param reverseCostMultiplier cost multiplier for reverse travel
 * @param requireGoalDirection whether the final direction is constrained
 * @param goalDirection requested final direction
 * @param goalDirectionToleranceRadians accepted angular error at the goal
 */
public record KinematicPolicy(
        float verticalMovementCostMultiplier,
        float reverseCostMultiplier,
        boolean requireGoalDirection,
        Vec3 goalDirection,
        float goalDirectionToleranceRadians) {
    /** Validates finite cost multipliers and the optional goal direction. */
    public KinematicPolicy {
        Objects.requireNonNull(goalDirection, "goalDirection");
        if (!Float.isFinite(verticalMovementCostMultiplier)
                || verticalMovementCostMultiplier < 1.0F
                || !Float.isFinite(reverseCostMultiplier)
                || reverseCostMultiplier < 1.0F
                || !Float.isFinite(goalDirectionToleranceRadians)
                || goalDirectionToleranceRadians < 0.0F
                || goalDirectionToleranceRadians > Math.PI
                || goalDirection.lengthSquared() <= 1.0e-8F) {
            throw new IllegalArgumentException("invalid kinematic path policy");
        }
    }

    /**
     * Creates the balanced kinematic policy.
     *
     * @return the generated balanced kinematic policy
     */
    public static KinematicPolicy defaults() {
        return new KinematicPolicy(
                NavigationDefaults.Pathfinding.Kinematic.VERTICAL_MOVEMENT_COST_MULTIPLIER,
                NavigationDefaults.Pathfinding.Kinematic.REVERSE_COST_MULTIPLIER,
                NavigationDefaults.Pathfinding.Kinematic.REQUIRE_GOAL_DIRECTION,
                Vec3.FORWARD,
                NavigationDefaults.Pathfinding.Kinematic.GOAL_DIRECTION_TOLERANCE_RADIANS);
    }
}
