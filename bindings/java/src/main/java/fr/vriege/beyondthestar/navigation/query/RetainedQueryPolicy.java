package fr.vriege.beyondthestar.navigation.query;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.coordination.traffic.NativeTrafficForecasts;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.query.policy.NativeQueryPolicyMemory;
import fr.vriege.beyondthestar.navigation.engine.TrafficConfig;
import fr.vriege.beyondthestar.navigation.engine.TrafficForecast;
import fr.vriege.beyondthestar.navigation.engine.TrafficResult;
import fr.vriege.beyondthestar.runtime.ExecutionControl;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Set;

/** Immutable native policy. Queries retain it directly without per-edge Java callbacks. */
@SuppressWarnings("exports")
public final class RetainedQueryPolicy extends NativeResource implements QueryPolicy {
    private final Set<QueryPolicyOperation> operations;
    /** Infrastructure owner.
     * @param functions runtime
     * @param handle owned policy
     * @param operations native supported operations
     * @hidden */
    public RetainedQueryPolicy(NativeFunctions functions, MemorySegment handle, Set<QueryPolicyOperation> operations) {
        super(functions, handle);
        this.operations = Set.copyOf(operations);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().policy().queryPolicyDestroy(value);
    }

    @Override
    public Set<QueryPolicyOperation> operations() {
        return operations;
    }

    @Override
    public float evaluate(QueryPolicyContext context) {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var input = NativeStructures.structure(arena, NativeAbi.QueryPolicyContext.SIZE);
                NativeQueryPolicyMemory.write(input, context);
                var output = arena.allocate(JAVA_FLOAT);
                nativeFunctions().policy().queryPolicyEvaluate(value, input, output);
                return output.get(JAVA_FLOAT, 0);
            }
        });
    }
    /** Compares two captured futures using this same traffic snapshot.
     * @param current current physical future
     * @param candidate alternate physical future from the same observation and goal
     * @param settings work quotas and minimum gain
     * @return native decision, without route or reservation mutation */
    public TrafficResult compareTrafficForecasts(
            TrafficForecast current, TrafficForecast candidate, TrafficConfig settings) {
        return compareTrafficForecasts(current, candidate, settings, ExecutionControl.defaults());
    }
    /** Compares with shared cancellation, deadline and allocation admission.
     * @param current current future
     * @param candidate alternate future
     * @param settings work quotas and minimum gain
     * @param execution operation control
     * @return native decision; caller revalidates generations before switching */
    public TrafficResult compareTrafficForecasts(
            TrafficForecast current, TrafficForecast candidate, TrafficConfig settings, ExecutionControl execution) {
        return withBorrowedHandle(policy ->
                NativeTrafficForecasts.compare(nativeFunctions(), policy, current, candidate, settings, execution));
    }
}
