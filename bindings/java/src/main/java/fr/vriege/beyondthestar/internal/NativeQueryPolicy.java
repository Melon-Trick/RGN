package fr.vriege.beyondthestar.internal;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.navigation.query.QueryPolicy;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyContext;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.lang.invoke.MethodType;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.AtomicReference;

/** Per-query owner. Global stubs stay alive; native retain/release pins only the query's Java state. */
public final class NativeQueryPolicy implements AutoCloseable {
    private static final ConcurrentHashMap<Long, State> OWNERS = new ConcurrentHashMap<>();
    private static final QueryPolicyOperation[] OPERATIONS = QueryPolicyOperation.values();
    private static final AtomicLong NEXT_ID = new AtomicLong(1);
    private static final MemorySegment EVALUATE = stub(
            "evaluate",
            int.class,
            FunctionDescriptor.of(JAVA_INT, ADDRESS, ADDRESS, ADDRESS),
            MemorySegment.class,
            MemorySegment.class,
            MemorySegment.class);
    private static final MemorySegment RETAIN =
            stub("retain", void.class, FunctionDescriptor.ofVoid(ADDRESS), MemorySegment.class);
    private static final MemorySegment RELEASE =
            stub("release", void.class, FunctionDescriptor.ofVoid(ADDRESS), MemorySegment.class);
    private final NativeFunctions functions;
    private final State state;
    private final long id;
    private MemorySegment handle = MemorySegment.NULL;
    private boolean closed;

    private static final class State {
        final QueryPolicy policy;
        final AtomicInteger references = new AtomicInteger(1);
        final AtomicReference<Throwable> failure = new AtomicReference<>();

        State(QueryPolicy policy) {
            this.policy = policy;
        }
    }

    public NativeQueryPolicy(NativeFunctions functions, QueryPolicy policy) {
        this.functions = functions;
        state = policy == null ? null : new State(policy);
        id = state == null ? 0 : NEXT_ID.getAndIncrement();
        if (state == null) return;
        if (id <= 0) throw new IllegalStateException("query policy identity exhausted");
        OWNERS.put(id, state);
        try (Arena arena = Arena.ofConfined()) {
            int operations = 0;
            for (QueryPolicyOperation operation : policy.operations()) operations |= 1 << operation.ordinal();
            MemorySegment settings = NativeMemory.structure(arena, NativeAbi.QueryPolicySettings.SIZE);
            settings.set(JAVA_INT, NativeAbi.QueryPolicySettings.OPERATIONS, operations);
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.USER_DATA, MemorySegment.ofAddress(id));
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.EVALUATE, EVALUATE);
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.RETAIN, RETAIN);
            settings.set(ADDRESS, NativeAbi.QueryPolicySettings.RELEASE, RELEASE);
            handle = functions.queryPolicyCreate(settings, arena);
        } catch (RuntimeException | Error failure) {
            release(MemorySegment.ofAddress(id));
            throw failure;
        }
    }

    public void attach(MemorySegment query, long offset) {
        query.set(ADDRESS, offset + NativeAbi.PathQuery.CUSTOM_POLICY, handle);
    }

    public void rethrowFailure() {
        Throwable failure = state == null ? null : state.failure.get();
        if (failure != null) throw new IllegalStateException("custom query policy failed", failure);
    }

    @Override
    public void close() {
        if (closed) return;
        closed = true;
        if (state != null) {
            functions.queryPolicyDestroy(handle);
            release(MemorySegment.ofAddress(id));
        }
    }

    // The three stubs live for the process; only the retained owner registry is per-query.
    @SuppressWarnings("restricted")
    private static MemorySegment stub(String name, Class<?> result, FunctionDescriptor descriptor, Class<?>... args) {
        try {
            return Linker.nativeLinker()
                    .upcallStub(
                            MethodHandles.lookup()
                                    .findStatic(NativeQueryPolicy.class, name, MethodType.methodType(result, args)),
                            descriptor,
                            Arena.global());
        } catch (ReflectiveOperationException failure) {
            throw new ExceptionInInitializerError(failure);
        }
    }

    private static void retain(MemorySegment token) {
        State state = OWNERS.get(token.address());
        if (state != null) state.references.incrementAndGet();
    }

    private static void release(MemorySegment token) {
        State state = OWNERS.get(token.address());
        if (state != null && state.references.decrementAndGet() == 0) OWNERS.remove(token.address(), state);
    }

    // Native passes a borrowed context and one float output, with these ABI-verified sizes.
    @SuppressWarnings("restricted")
    private static int evaluate(MemorySegment token, MemorySegment borrowed, MemorySegment output) {
        State state = OWNERS.get(token.address());
        if (state == null) return 5;
        try {
            MemorySegment c = borrowed.reinterpret(NativeAbi.QueryPolicyContext.SIZE);
            QueryPolicyContext context = new QueryPolicyContext(
                    c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.DOMAIN),
                    c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.SOURCE),
                    c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.REVISION),
                    c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.REFERENCE_FRAME),
                    c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.FRAME_REVISION),
                    NativeMemory.readVec3(c, NativeAbi.QueryPolicyContext.FROM),
                    NativeMemory.readVec3(c, NativeAbi.QueryPolicyContext.TO),
                    c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.FROM_REFERENCE),
                    c.get(JAVA_LONG, NativeAbi.QueryPolicyContext.TO_REFERENCE),
                    OPERATIONS[c.get(JAVA_INT, NativeAbi.QueryPolicyContext.OPERATION)],
                    c.get(JAVA_FLOAT, NativeAbi.QueryPolicyContext.DEFAULT_VALUE));
            output.reinterpret(JAVA_FLOAT.byteSize()).set(JAVA_FLOAT, 0, state.policy.evaluate(context));
            return 0;
        } catch (Throwable failure) {
            state.failure.compareAndSet(null, failure);
            return 5;
        }
    }
}
