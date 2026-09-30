package fr.vriege.beyondthestar.internal.framework.ownership;

import static java.lang.foreign.ValueLayout.ADDRESS;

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
import java.util.function.Supplier;

/** Shared retained state for native callbacks; process-lifetime stubs never borrow a closing arena. */
public final class NativeCallbackOwner implements AutoCloseable {
    private static final ConcurrentHashMap<Long, State> OWNERS = new ConcurrentHashMap<>();
    private static final AtomicLong NEXT_ID = new AtomicLong(1);
    private static final ThreadLocal<AtomicReference<Throwable>> CALL_FAILURE = new ThreadLocal<>();
    public static final MemorySegment RETAIN =
            stub(MethodHandles.lookup(), "retain", void.class, FunctionDescriptor.ofVoid(ADDRESS), MemorySegment.class);
    public static final MemorySegment RELEASE = stub(
            MethodHandles.lookup(), "release", void.class, FunctionDescriptor.ofVoid(ADDRESS), MemorySegment.class);
    private final long id;
    private final State state;
    private boolean closed;

    private static final class State {
        final Object callback;
        final AtomicInteger references = new AtomicInteger(1);
        final AtomicReference<Throwable> failure = new AtomicReference<>();

        State(Object callback) {
            this.callback = callback;
        }
    }

    public NativeCallbackOwner(Object callback) {
        state = callback == null ? null : new State(callback);
        id = state == null ? 0 : NEXT_ID.getAndIncrement();
        if (state != null) {
            if (id <= 0) throw new IllegalStateException("native callback identity exhausted");
            OWNERS.put(id, state);
        }
    }

    public MemorySegment token() {
        return MemorySegment.ofAddress(id);
    }

    public static <T> T callback(MemorySegment token, Class<T> type) {
        State state = OWNERS.get(token.address());
        if (state == null) throw new IllegalStateException("native callback owner released");
        return type.cast(state.callback);
    }

    public static int failed(MemorySegment token, Throwable failure) {
        State state = OWNERS.get(token.address());
        if (state != null) state.failure.compareAndSet(null, failure);
        var current = CALL_FAILURE.get();
        if (current != null) current.compareAndSet(null, failure);
        return 5;
    }

    // Synchronous invocation scope also works for handles resolved from a native registry.
    // Restore an enclosing scope when a callback invokes another independent native model.
    public static <T> T invoke(Supplier<T> operation) {
        return invoke(operation, false);
    }

    // Streaming accounts for individual loader failures and still returns native success.
    // Report the current call's host exception without poisoning a later retry.
    public static <T> T invokeChecked(Supplier<T> operation) {
        return invoke(operation, true);
    }

    private static <T> T invoke(Supplier<T> operation, boolean checkSuccessfulCall) {
        var previous = CALL_FAILURE.get();
        var current = new AtomicReference<Throwable>();
        CALL_FAILURE.set(current);
        try {
            T result = operation.get();
            if (checkSuccessfulCall && current.get() != null)
                throw new IllegalStateException("native host callback failed", current.get());
            return result;
        } catch (RuntimeException | Error failure) {
            if (current.get() != null) throw new IllegalStateException("native host callback failed", current.get());
            throw failure;
        } finally {
            if (previous == null) CALL_FAILURE.remove();
            else CALL_FAILURE.set(previous);
        }
    }

    public void rethrowOriginalFailure() {
        Throwable failure = state == null ? null : state.failure.get();
        if (failure instanceof RuntimeException exception) throw exception;
        if (failure instanceof Error error) throw error;
        if (failure != null) throw new IllegalStateException("collision callback failed", failure);
    }

    public void rethrowFailure(String message) {
        Throwable failure = state == null ? null : state.failure.get();
        if (failure != null) throw new IllegalStateException(message, failure);
    }

    @Override
    public void close() {
        if (!closed) {
            closed = true;
            release(token());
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
    // Stubs use Arena.global; their native retain/release protocol owns only the registry entry.
    @SuppressWarnings("restricted")
    public static MemorySegment stub(
            MethodHandles.Lookup lookup,
            String name,
            Class<?> result,
            FunctionDescriptor descriptor,
            Class<?>... args) {
        try {
            return Linker.nativeLinker()
                    .upcallStub(
                            lookup.findStatic(lookup.lookupClass(), name, MethodType.methodType(result, args)),
                            descriptor,
                            Arena.global());
        } catch (ReflectiveOperationException failure) {
            throw new ExceptionInInitializerError(failure);
        }
    }
}
