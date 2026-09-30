package fr.vriege.beyondthestar.internal.query.policy;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.navigation.query.QueryPolicy;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.RetainedQueryPolicy;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;

/** Per-query owner. Global stubs stay alive; native retain/release pins only the query's Java state. */
public final class NativeQueryPolicy implements AutoCloseable {
    private static final MemorySegment EVALUATE = NativeCallbackOwner.stub(
            MethodHandles.lookup(),
            "evaluate",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class);
    private final NativeFunctions functions;
    private final NativeCallbackOwner owner;
    private MemorySegment handle = MemorySegment.NULL;
    private boolean closed;

    public NativeQueryPolicy(NativeFunctions functions, QueryPolicy policy) {
        this.functions = functions;
        owner = new NativeCallbackOwner(policy);
        if (policy == null) return;
        try (Arena arena = Arena.ofConfined()) {
            if (policy instanceof RetainedQueryPolicy retained) {
                handle = retained.borrow(functions, value -> functions.policy().queryPolicyRetain(value, arena));
                return;
            }
            int operations = 0;
            for (QueryPolicyOperation operation : policy.operations()) operations |= 1 << operation.ordinal();
            MemorySegment settings = NativeStructures.structure(arena, NativeAbi.QueryPolicySettings.SIZE);
            settings.set(JAVA_INT, NativeAbi.QueryPolicySettings.OPERATIONS, operations);
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.USER_DATA, owner.token());
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.EVALUATE, EVALUATE);
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.RETAIN, NativeCallbackOwner.RETAIN);
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.RELEASE, NativeCallbackOwner.RELEASE);
            handle = functions.policy().queryPolicyCreate(settings, arena);
        } catch (RuntimeException | Error failure) {
            owner.close();
            throw failure;
        }
    }

    public void attach(MemorySegment query, long offset) {
        query.set(ADDRESS, offset + NativeAbi.PathQuery.CUSTOM_POLICY, handle);
    }

    public void rethrowFailure() {
        owner.rethrowFailure("custom query policy failed");
    }

    @Override
    public void close() {
        if (closed) return;
        closed = true;
        if (!handle.equals(MemorySegment.NULL)) {
            functions.policy().queryPolicyDestroy(handle);
        }
        owner.close();
    }

    // Native passes a borrowed context and one float output, with these ABI-verified sizes.
    @SuppressWarnings("restricted")
    private static int evaluate(MemorySegment token, MemorySegment borrowed, MemorySegment output) {
        try {
            MemorySegment c = borrowed.reinterpret(NativeAbi.QueryPolicyContext.SIZE);
            QueryPolicyContext context = NativeQueryPolicyMemory.read(c);
            output.reinterpret(JAVA_FLOAT.byteSize())
                    .set(
                            JAVA_FLOAT,
                            0,
                            NativeCallbackOwner.callback(token, QueryPolicy.class)
                                    .evaluate(context));
            return 0;
        } catch (Throwable failure) {
            return NativeCallbackOwner.failed(token, failure);
        }
    }
}
