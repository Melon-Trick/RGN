package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.query.policy.PathPolicy;
import fr.vriege.beyondthestar.navigation.query.policy.TraversalPolicy;
import java.util.Objects;
import java.util.function.Consumer;

/** Callback-local fluent query selection, with no terminal builder call. */
public final class QuerySetup {
    private PathQuery query;

    private QuerySetup(Vec3 start, Vec3 goal) {
        query = PathQuery.between(start, goal);
    }

    /** Sets complete policy to copy.
     * @param value complete policy to copy
     * @return this configuration
     */
    public QuerySetup settings(PathQuery value) {
        query = Objects.requireNonNull(value);
        return this;
    }

    /** Sets native search strategy.
     * @param value native search strategy
     * @return this configuration
     */
    public QuerySetup algorithm(SearchAlgorithm value) {
        query = query.withAlgorithm(value);
        return this;
    }

    /** Sets positive search expansion budget.
     * @param value positive search expansion budget
     * @return this configuration
     */
    public QuerySetup maximumExpandedNodes(long value) {
        query = query.withMaximumExpandedNodes(value);
        return this;
    }

    /** Sets nonnegative body clearance in world units.
     * @param value nonnegative body clearance in world units
     * @return this configuration
     */
    public QuerySetup radius(float value) {
        query = query.withAgentRadius(value);
        return this;
    }

    /** Sets search and post-processing policy.
     * @param value search and post-processing policy
     * @return this configuration
     */
    public QuerySetup policy(PathPolicy value) {
        query = query.withPolicy(value);
        return this;
    }

    /**
     * Requests owned corridor cells for any navigation domain.
     * @param maximumCells nonnegative budget; zero preserves legacy extraction
     * @return this configuration
     */
    public QuerySetup corridor(long maximumCells) {
        var value = query.policy();
        return policy(new PathPolicy(
                value.search(),
                value.traversal(),
                value.postProcessing().withMaximumCorridorCells(maximumCells),
                value.trajectory(),
                value.hierarchy(),
                value.kinematic()));
    }

    /** Installs shared spatial callbacks.
     * @param value immutable thread-safe policy, null to clear
     * @return this configuration
     */
    public QuerySetup customPolicy(QueryPolicy value) {
        query = query.withCustomPolicy(value);
        return this;
    }
    /** Configures filter, cost and heuristic callbacks without a terminal call.
     * @param configure callback selection
     * @return this configuration
     */
    public QuerySetup callbacks(Consumer<QueryPolicySetup> configure) {
        return customPolicy(QueryPolicySetup.configured(configure));
    }

    /** Selects all native step, slope and action costs.
     * @param value immutable traversal costs
     * @return this configuration */
    public QuerySetup traversal(TraversalPolicy value) {
        query = query.withTraversal(value);
        return this;
    }
    /** Attaches optional expansion telemetry.
     * @param value observer, null to disable
     * @return this configuration
     */
    public QuerySetup observer(QueryObserver value) {
        query = query.withObserver(value);
        return this;
    }

    static PathQuery configured(Vec3 start, Vec3 goal, Consumer<QuerySetup> configure) {
        var setup = new QuerySetup(start, goal);
        Objects.requireNonNull(configure).accept(setup);
        return setup.query;
    }
}
