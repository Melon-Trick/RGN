package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.query.policy.PathPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TraversalPolicy;
import java.util.Objects;
import java.util.function.Consumer;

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
 * @param policy complete heuristic, traversal, post-processing, trajectory, hierarchy and
 *     kinematic policy
 * @param observer retained optional expansion observer; null disables telemetry
 * @param customPolicy optional shared spatial callbacks, null for backend defaults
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
        boolean allowReverse,
        PathPolicy policy,
        QueryPolicy customPolicy,
        QueryObserver observer) {
    /** Compatibility constructor without observation.
     * @param start existing query setting
     * @param goal existing query setting
     * @param agentRadius existing query setting
     * @param algorithm existing query setting
     * @param maximumExpandedNodes existing query setting
     * @param preferredClearance existing query setting
     * @param clearanceWeight existing query setting
     * @param maximumInterVolumeGap existing query setting
     * @param allowPartial existing query setting
     * @param smoothingSubdivisions existing query setting
     * @param initialDirection existing query setting
     * @param minimumTurningRadius existing query setting
     * @param maximumTurnRadiansPerStep existing query setting
     * @param maximumPitchRadians existing query setting
     * @param allowReverse existing query setting
     * @param customPolicy existing callbacks
     * @param policy existing query setting
     */
    public PathQuery(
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
            boolean allowReverse,
            PathPolicy policy,
            QueryPolicy customPolicy) {
        this(
                start,
                goal,
                agentRadius,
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
                allowReverse,
                policy,
                customPolicy,
                null);
    }
    /** Compatibility constructor without custom callbacks.
     * @param start existing query setting
     * @param goal existing query setting
     * @param agentRadius existing query setting
     * @param algorithm existing query setting
     * @param maximumExpandedNodes existing query setting
     * @param preferredClearance existing query setting
     * @param clearanceWeight existing query setting
     * @param maximumInterVolumeGap existing query setting
     * @param allowPartial existing query setting
     * @param smoothingSubdivisions existing query setting
     * @param initialDirection existing query setting
     * @param minimumTurningRadius existing query setting
     * @param maximumTurnRadiansPerStep existing query setting
     * @param maximumPitchRadians existing query setting
     * @param allowReverse existing query setting
     * @param policy existing query setting
     */
    public PathQuery(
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
            boolean allowReverse,
            PathPolicy policy) {
        this(
                start,
                goal,
                agentRadius,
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
                allowReverse,
                policy,
                null);
    }
    /**
     * Compatibility constructor for ABI 1.9 callers using the original query surface.
     *
     * @param start world-space start position
     * @param goal world-space requested destination
     * @param agentRadius spherical clearance radius in world units
     * @param algorithm global search algorithm
     * @param maximumExpandedNodes hard search-work budget
     * @param preferredClearance soft desired obstacle clearance
     * @param clearanceWeight contribution of clearance preference to path cost
     * @param maximumInterVolumeGap maximum gap crossed while connecting volumes
     * @param allowPartial whether a reachable prefix may be returned
     * @param smoothingSubdivisions native smoothing subdivision count
     * @param initialDirection initial facing or travel direction
     * @param minimumTurningRadius minimum kinematic turn radius
     * @param maximumTurnRadiansPerStep maximum heading change per search step
     * @param maximumPitchRadians maximum absolute pitch
     * @param allowReverse whether reverse kinematic motion is allowed
     */
    public PathQuery(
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
        this(
                start,
                goal,
                agentRadius,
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
                allowReverse,
                PathPolicy.defaults());
    }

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
        Objects.requireNonNull(policy, "policy");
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
     * @return immutable request using the generated balanced policy
     */
    public static PathQuery between(Vec3 start, Vec3 goal) {
        return new PathQuery(
                start,
                goal,
                NavigationDefaults.Pathfinding.Traversal.AGENT_RADIUS,
                SearchAlgorithm.values()[NavigationDefaults.Pathfinding.Search.ALGORITHM - 1],
                NavigationDefaults.Pathfinding.Search.MAXIMUM_EXPANDED_NODES,
                NavigationDefaults.Pathfinding.Traversal.PREFERRED_CLEARANCE,
                NavigationDefaults.Pathfinding.Traversal.CLEARANCE_WEIGHT,
                NavigationDefaults.Pathfinding.Routing.MAXIMUM_INTER_VOLUME_GAP,
                NavigationDefaults.Pathfinding.Search.ALLOW_PARTIAL,
                NavigationDefaults.Pathfinding.PostProcess.SMOOTHING_SUBDIVISIONS,
                Vec3.FORWARD,
                NavigationDefaults.Pathfinding.Kinematic.MINIMUM_TURNING_RADIUS,
                NavigationDefaults.Pathfinding.Kinematic.MAXIMUM_TURN_RADIANS_PER_STEP,
                NavigationDefaults.Pathfinding.Kinematic.MAXIMUM_PITCH_RADIANS,
                NavigationDefaults.Pathfinding.Kinematic.ALLOW_REVERSE,
                PathPolicy.defaults());
    }

    /** Returns a query with an explicit native strategy.
     * @param start requested departure
     * @param goal requested destination
     * @param configure configuration callback
     * @return configured immutable query
     */
    public static PathQuery between(Vec3 start, Vec3 goal, Consumer<QuerySetup> configure) {
        return QuerySetup.configured(start, goal, configure);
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
                allowReverse,
                policy,
                customPolicy,
                observer);
    }

    /** Returns a copy using the selected native search strategy.
     * @param value native algorithm
     * @return modified immutable query
     */
    public PathQuery withAlgorithm(SearchAlgorithm value) {
        return new PathQuery(
                start,
                goal,
                agentRadius,
                value,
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
                allowReverse,
                policy,
                customPolicy,
                observer);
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
                allowReverse,
                policy,
                customPolicy,
                observer);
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
                allowReverse,
                policy,
                customPolicy,
                observer);
    }

    /**
     * Returns a copy with a complete endpoint-independent policy.
     *
     * @param value replacement policy
     * @return modified immutable query
     */
    public PathQuery withPolicy(PathPolicy value) {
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
                smoothingSubdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse,
                value,
                customPolicy,
                observer);
    }

    /**
     * Returns a copy with a different fine-search work budget.
     *
     * @param value positive maximum expanded-node count
     * @return modified immutable query
     */
    public PathQuery withMaximumExpandedNodes(long value) {
        return new PathQuery(
                start,
                goal,
                agentRadius,
                algorithm,
                value,
                preferredClearance,
                clearanceWeight,
                maximumInterVolumeGap,
                allowPartial,
                smoothingSubdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse,
                policy,
                customPolicy,
                observer);
    }

    /**
     * Returns a copy selecting whether the best reachable prefix may be returned.
     *
     * @param enabled true to accept a partial route when the requested goal is unreachable
     * @return modified immutable query
     */
    public PathQuery withPartialResults(boolean enabled) {
        return new PathQuery(
                start,
                goal,
                agentRadius,
                algorithm,
                maximumExpandedNodes,
                preferredClearance,
                clearanceWeight,
                maximumInterVolumeGap,
                enabled,
                smoothingSubdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse,
                policy,
                customPolicy,
                observer);
    }
    /** Replaces custom callbacks; null restores backend defaults.
     * @param value immutable thread-safe policy, or null
     * @return modified request
     */
    public PathQuery withCustomPolicy(QueryPolicy value) {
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
                smoothingSubdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse,
                policy,
                value,
                observer);
    }
    /** Replaces the complete native traversal cost policy.
     * @param value immutable step/slope/action costs
     * @return modified query */
    public PathQuery withTraversal(TraversalPolicy value) {
        return withPolicy(new PathPolicy(
                policy.search(),
                Objects.requireNonNull(value),
                policy.postProcessing(),
                policy.trajectory(),
                policy.hierarchy(),
                policy.kinematic()));
    }
    /** Replaces optional observation.
     * @param value observer or null
     * @return modified query
     */
    public PathQuery withObserver(QueryObserver value) {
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
                smoothingSubdivisions,
                initialDirection,
                minimumTurningRadius,
                maximumTurnRadiansPerStep,
                maximumPitchRadians,
                allowReverse,
                policy,
                customPolicy,
                value);
    }
}
