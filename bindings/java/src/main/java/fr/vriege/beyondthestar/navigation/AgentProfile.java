package fr.vriege.beyondthestar.navigation;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.List;

/**
 * Physical limits and application-defined traversal identifiers for an agent.
 *
 * <p>Domain and action identifiers are intentionally opaque. A host may define domains such as
 * ground, atmosphere or water and actions such as a door interaction, rail transition, jump,
 * teleport or project-specific traversal. This SDK neither reserves nor interprets identifier
 * values.</p>
 *
 * @param domains immutable copy of allowed application-defined domain identifiers
 * @param actions immutable copy of allowed application-defined transition/action identifiers
 * @param radius horizontal/spherical clearance radius in world units
 * @param height agent height in world units
 * @param maximumSpeed maximum commanded linear speed
 * @param maximumAcceleration maximum commanded linear acceleration
 * @param maximumDeceleration maximum commanded braking magnitude
 * @param maximumJerk maximum acceleration change per second
 * @param maximumTurnRateRadians maximum heading change per second, in radians
 * @param moveOnlyInFacingDirection whether lateral/reverse velocity is forbidden
 */
public record AgentProfile(
        List<Long> domains,
        List<Long> actions,
        float radius,
        float height,
        float maximumSpeed,
        float maximumAcceleration,
        float maximumDeceleration,
        float maximumJerk,
        float maximumTurnRateRadians,
        boolean moveOnlyInFacingDirection) {
    /**
     * Defensively copies traversal identifiers and validates nonnegative physical limits.
     *
     * @throws NullPointerException if either identifier list is null or contains invalid access
     * @throws IllegalArgumentException if a physical limit is negative
     */
    public AgentProfile {
        domains = List.copyOf(domains);
        actions = List.copyOf(actions);
        if (!Float.isFinite(radius)
                || !Float.isFinite(height)
                || !Float.isFinite(maximumSpeed)
                || !Float.isFinite(maximumAcceleration)
                || !Float.isFinite(maximumDeceleration)
                || !Float.isFinite(maximumJerk)
                || !Float.isFinite(maximumTurnRateRadians)
                || radius < 0.0F
                || height < 0.0F
                || maximumSpeed < 0.0F
                || maximumAcceleration < 0.0F
                || maximumDeceleration < 0.0F
                || maximumJerk < 0.0F
                || maximumTurnRateRadians < 0.0F) {
            throw new IllegalArgumentException("agent limits cannot be negative");
        }
    }

    /**
     * Returns a permissive generic-agent profile with no domain/action filtering.
     *
     * @return height 1.8, speed 2, acceleration 8, deceleration 12 and default turn/jerk limits
     */
    public static AgentProfile defaults() {
        return new AgentProfile(
                List.of(NavigationDomains.GROUND),
                List.of(),
                0.0F,
                NavigationDefaults.Runtime.Agent.HEIGHT,
                NavigationDefaults.Runtime.Agent.MAXIMUM_SPEED,
                NavigationDefaults.Runtime.Agent.MAXIMUM_ACCELERATION,
                NavigationDefaults.Runtime.Agent.MAXIMUM_DECELERATION,
                NavigationDefaults.Runtime.Agent.MAXIMUM_JERK,
                NavigationDefaults.Runtime.Agent.MAXIMUM_TURN_RATE_RADIANS,
                false);
    }

    /**
     * Copies this physical profile with a different domain allow-list.
     *
     * @param allowedDomains stable domain identifiers accepted by the agent
     * @return immutable profile preserving every action and motion limit
     */
    public AgentProfile withDomains(List<Long> allowedDomains) {
        return new AgentProfile(
                allowedDomains,
                actions,
                radius,
                height,
                maximumSpeed,
                maximumAcceleration,
                maximumDeceleration,
                maximumJerk,
                maximumTurnRateRadians,
                moveOnlyInFacingDirection);
    }
}
