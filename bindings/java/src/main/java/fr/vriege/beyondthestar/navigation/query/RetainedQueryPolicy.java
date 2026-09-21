package fr.vriege.beyondthestar.navigation.query;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeQueryPolicyMemory;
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
        nativeFunctions().queryPolicyDestroy(value);
    }

    @Override
    public Set<QueryPolicyOperation> operations() {
        return operations;
    }

    @Override
    public float evaluate(QueryPolicyContext context) {
        return withBorrowedHandle(value -> {
            try (var arena = Arena.ofConfined()) {
                var input = NativeMemory.structure(arena, NativeAbi.QueryPolicyContext.SIZE);
                NativeQueryPolicyMemory.write(input, context);
                var output = arena.allocate(JAVA_FLOAT);
                nativeFunctions().queryPolicyEvaluate(value, input, output);
                return output.get(JAVA_FLOAT, 0);
            }
        });
    }
}
