package fr.vriege.beyondthestar.navigation.query;

import java.util.EnumMap;
import java.util.Map;
import java.util.Objects;
import java.util.Set;
import java.util.function.Consumer;
import java.util.function.Predicate;

/** Callback-local policy configuration; no terminal builder call. */
public final class QueryPolicySetup {
    /** Float-valued search callback. */
    @FunctionalInterface
    public interface Scalar {
        /** Evaluates a graph edge or heuristic.
         * @param context spatial context
         * @return finite nonnegative value
         */
        float evaluate(QueryPolicyContext context);
    }

    private final EnumMap<QueryPolicyOperation, Scalar> callbacks = new EnumMap<>(QueryPolicyOperation.class);

    private QueryPolicySetup() {}
    /** Filters directed segments.
     * @param value allowed-segment predicate
     * @return this configuration
     */
    public QueryPolicySetup filter(Predicate<QueryPolicyContext> value) {
        Objects.requireNonNull(value);
        callbacks.put(QueryPolicyOperation.FILTER, c -> value.test(c) ? 1F : 0F);
        return this;
    }
    /** Replaces graph edge cost.
     * @param value cost callback
     * @return this configuration
     */
    public QueryPolicySetup traversalCost(Scalar value) {
        callbacks.put(QueryPolicyOperation.TRAVERSAL_COST, Objects.requireNonNull(value));
        return this;
    }
    /** Replaces the heuristic, unused by Dijkstra.
     * @param value admissible heuristic
     * @return this configuration
     */
    public QueryPolicySetup heuristic(Scalar value) {
        callbacks.put(QueryPolicyOperation.HEURISTIC, Objects.requireNonNull(value));
        return this;
    }

    static QueryPolicy configured(Consumer<QueryPolicySetup> configure) {
        var setup = new QueryPolicySetup();
        Objects.requireNonNull(configure).accept(setup);
        Map<QueryPolicyOperation, Scalar> saved = Map.copyOf(setup.callbacks);
        return new QueryPolicy() {
            @Override
            public Set<QueryPolicyOperation> operations() {
                return saved.keySet();
            }

            @Override
            public float evaluate(QueryPolicyContext c) {
                Scalar callback = saved.get(c.operation());
                return callback == null ? c.defaultValue() : callback.evaluate(c);
            }
        };
    }
}
