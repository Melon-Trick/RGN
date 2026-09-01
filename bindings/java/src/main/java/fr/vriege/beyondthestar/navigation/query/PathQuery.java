package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import java.util.Objects;

/**
 * Immutable path-search request with spatial, clearance, smoothing and kinematic constraints.
 *
 * <p>For ordinary unconstrained navigation, start with {@link #between(Vec3, Vec3)} and derive a
 * copy using the convenience methods. The canonical record constructor exposes the complete ABI
 * for advanced integrations. Zero values disable optional constraints where documented by the
 * native ABI.</p>
 *
 * @param start world-space start position
 * @param goal world-space requested destination
 * @param agentRadius spherical clearance radius in world units; zero uses point clearance
 * @param algorithm global search algorithm
 * @param maximumExpandedNodes hard search-work budget
 * @param preferredClearance soft desired obstacle clearance
 * @param clearanceWeight contribution of clearance preference to path cost
 * @param maximumInterVolumeGap maximum gap crossed while connecting separate volumes
 * @param allowPartial whether the best reachable prefix may be returned when the goal is unreachable
 * @param smoothingSubdivisions number of native smoothing subdivisions; zero disables smoothing
 * @param initialDirection initial facing/travel direction for kinematic search
 * @param minimumTurningRadius minimum kinematic turn radius in world units
 * @param maximumTurnRadiansPerStep maximum heading change per search step
 * @param maximumPitchRadians maximum absolute pitch allowed by kinematic search
 * @param allowReverse whether kinematic search may generate reverse motion
 */
public record PathQuery(
        Vec3 start,
        Vec3 goal,
        float agentRadius,
        SearchAlgorithm algorithm,
        long maximumExpandedNodes,
        float preferredClearance,
        float clearanceWeight,
        float maximumInterVolumeGap,
        boolean allowPartial,
        int smoothingSubdivisions,
        Vec3 initialDirection,
        float minimumTurningRadius,
        float maximumTurnRadiansPerStep,
        float maximumPitchRadians,
        boolean allowReverse) {
    /**
     * Validates mandatory values and nonnegative search/kinematic constraints.
     *
     * @throws NullPointerException if a position, direction or algorithm is null
     * @throws IllegalArgumentException if a limit is negative or the node budget is not positive
     */
    public PathQuery {
        Objects.requireNonNull(start, "start");
        Objects.requireNonNull(goal, "goal");
        Objects.requireNonNull(algorithm, "algorithm");
        Objects.requireNonNull(initialDirection, "initialDirection");
        if (!Float.isFinite(agentRadius)
                || !Float.isFinite(preferredClearance)
                || !Float.isFinite(clearanceWeight)
                || !Float.isFinite(maximumInterVolumeGap)
                || !Float.isFinite(minimumTurningRadius)
                || !Float.isFinite(maximumTurnRadiansPerStep)
                || !Float.isFinite(maximumPitchRadians)
                || agentRadius < 0.0F
                || maximumExpandedNodes <= 0
                || preferredClearance < 0.0F
                || clearanceWeight < 0.0F
                || maximumInterVolumeGap < 0.0F
                || smoothingSubdivisions < 0
                || minimumTurningRadius < 0.0F
                || maximumTurnRadiansPerStep < 0.0F
                || maximumPitchRadians < 0.0F) {
            throw new IllegalArgumentException("path-query limits cannot be negative");
        }
    }

    /**
     * Creates an unconstrained Lazy Theta* request with conservative search limits.
     *
     * @param start world-space start
     * @param goal world-space destination
     * @return immutable request with a 250,000-node budget and no smoothing/clearance preference
     */
    public static PathQuery between(Vec3 start, Vec3 goal) {
        return new PathQuery(
                start,
                goal,
                0.0F,
                SearchAlgorithm.LAZY_THETA_STAR,
                250_000L,
                0.0F,
                0.0F,
                0.0F,
                false,
                0,
                Vec3.FORWARD,
                0.0F,
                (float) Math.PI,
                (float) (Math.PI / 2.0),
                false);
    }

    /**
     * Returns a copy with the hard collision radius required by the querying agent.
     *
     * <p>Ground navigation rejects a radius larger than the one baked into its mesh. Callers
     * should therefore build the mesh for the largest supported agent and use this method to
     * declare the actual querying agent.</p>
     *
     * @param radius nonnegative collision radius in world units
     * @return modified immutable query
     */
    public PathQuery withAgentRadius(float radius) {
        return new PathQuery(
                start,
                goal,
                radius,
                algorithm,
                maximumExpandedNodes,
                preferredClearance,
                clearanceWeight,
                maximumInterVolumeGap,
                allowPartial,
                smoothingSubdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse);
    }

    /**
     * Returns a copy with a soft clearance objective.
     *
     * @param preferred desired obstacle distance in world units
     * @param weight nonnegative cost weight; zero records the preference without penalizing cost
     * @return modified immutable query
     */
    public PathQuery withClearance(float preferred, float weight) {
        return new PathQuery(
                start,
                goal,
                agentRadius,
                algorithm,
                maximumExpandedNodes,
                preferred,
                weight,
                maximumInterVolumeGap,
                allowPartial,
                smoothingSubdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse);
    }

    /**
     * Returns a copy with native path smoothing enabled or disabled.
     *
     * @param subdivisions nonnegative subdivision count; zero disables smoothing
     * @return modified immutable query
     */
    public PathQuery withSmoothing(int subdivisions) {
        return new PathQuery(
                start,
                goal,
                agentRadius,
                algorithm,
                maximumExpandedNodes,
                preferredClearance,
                clearanceWeight,
                maximumInterVolumeGap,
                allowPartial,
                subdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse);
    }
}
