package fr.vriege.beyondthestar.navigation.query;

import java.util.EnumSet;
import java.util.Set;

/** Immutable, thread-safe spatial search extension. Do not mutate or reenter a provider from a callback.
 * Failures invalidate the query. Callbacks can execute on native worker threads.
 */
@FunctionalInterface
public interface QueryPolicy {
    /** Evaluates one operation.
     * @param context immutable spatial context
     * @return filter 0/1, or finite nonnegative cost/heuristic
     */
    float evaluate(QueryPolicyContext context);
    /** Selects implemented operations. Dijkstra never evaluates the heuristic.
     * @return operations enabled for the query
     */
    default Set<QueryPolicyOperation> operations() {
        return EnumSet.allOf(QueryPolicyOperation.class);
    }
}
