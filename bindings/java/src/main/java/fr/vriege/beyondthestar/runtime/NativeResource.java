package fr.vriege.beyondthestar.runtime;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Function;

/** Shared deterministic ownership contract for every opaque ABI handle. */
@SuppressWarnings("exports")
public abstract class NativeResource implements AutoCloseable {
    private final NativeFunctions nativeFunctions;
    private final AtomicReference<MemorySegment> handle;
    private final Thread closeOwner;
    private int borrowedCalls;

    protected NativeResource(NativeFunctions nativeFunctions, MemorySegment handle) {
        this(nativeFunctions, handle, null);
    }

    /** Retains an optional destruction owner; borrowing may still occur on other threads.
     * @param nativeFunctions loaded runtime
     * @param handle owned native handle
     * @param closeOwner thread allowed to perform the first close, or null for unrestricted close
     */
    protected NativeResource(NativeFunctions nativeFunctions, MemorySegment handle, Thread closeOwner) {
        this.nativeFunctions = nativeFunctions;
        this.handle = new AtomicReference<>(handle);
        this.closeOwner = closeOwner;
    }

    protected final NativeFunctions nativeFunctions() {
        return nativeFunctions;
    }

    protected final MemorySegment handle() {
        MemorySegment current = handle.get();
        if (current.address() == 0L) {
            throw new IllegalStateException(getClass().getSimpleName() + " is closed");
        }
        return current;
    }

    /** Returns another resource's live handle after enforcing SDK-instance ownership. */
    protected final MemorySegment handleOf(NativeResource other) {
        requireSameLibrary(other);
        return other.handle();
    }

    /** Enforces that two resources were created by the same loaded native runtime. */
    protected final void requireSameLibrary(NativeResource other) {
        if (nativeFunctions != other.nativeFunctions) {
            throw new IllegalArgumentException("resource belongs to another native library instance");
        }
    }

    /**
     * Reports whether this Java owner has already released its native handle.
     *
     * <p>This is an observational convenience, not a cross-thread synchronization primitive. The
     * application must not race {@link #close()} against another operation.</p>
     *
     * @return {@code true} once native destruction has been attempted; otherwise {@code false}
     */
    public final boolean isClosed() {
        return handle.get().address() == 0L;
    }

    /**
     * Releases the owned native handle exactly once.
     *
     * <p>The method is idempotent. It does not close other independently owned resources, even when
     * this object retained them to enforce a lifetime dependency.</p>
     * @throws IllegalStateException if an operation still borrows this resource or the calling thread
     * is not its designated destruction owner; a refusal leaves the handle open
     */
    @Override
    public final void close() {
        MemorySegment current;
        synchronized (this) {
            if (handle.get().address() == 0L) return;
            if (closeOwner != null && Thread.currentThread() != closeOwner) {
                throw new IllegalStateException("resource must be closed by its owning thread");
            }
            if (borrowedCalls != 0) {
                throw new IllegalStateException("cannot close a resource during a host callback operation");
            }
            current = handle.getAndSet(MemorySegment.NULL);
        }
        // Publish closure before cleanup. Destruction may join a callback thread that
        // needs this monitor to observe the closed handle and refuse a new borrow.
        if (current.address() != 0L) {
            try {
                destroy(current);
            } finally {
                afterClose();
            }
        }
    }

    protected abstract void destroy(MemorySegment current);

    /** Prevents reentrant close while a synchronous foreign call can invoke host callbacks.
     * This does not make unrelated resource operations thread-safe.
     */
    protected final <T> T withBorrowedHandle(Function<MemorySegment, T> operation) {
        MemorySegment current = acquireBorrow();
        try {
            return operation.apply(current);
        } finally {
            releaseBorrow();
        }
    }

    private synchronized MemorySegment acquireBorrow() {
        var current = handle();
        borrowedCalls++;
        return current;
    }

    private synchronized void releaseBorrow() {
        borrowedCalls--;
    }

    /** Borrows a complete group without recursive calls or holding locks during callbacks.
     * @param functions runtime
     * @param resources ordered resources, including repeated handles if required
     * @param operation operation receiving handles in the same order
     * @param <T> result type
     * @return operation result
     * @hidden
     */
    public static <T> T borrowAll(
            NativeFunctions functions,
            List<? extends NativeResource> resources,
            Function<List<MemorySegment>, T> operation) {
        List<NativeResource> owners = List.copyOf(resources);
        var handles = new ArrayList<MemorySegment>(owners.size());
        try {
            for (var owner : owners) {
                if (owner.nativeFunctions != functions)
                    throw new IllegalArgumentException("resource belongs to another runtime");
                handles.add(owner.acquireBorrow());
            }
            return operation.apply(List.copyOf(handles));
        } finally {
            for (int i = handles.size() - 1; i >= 0; --i) owners.get(i).releaseBorrow();
        }
    }

    /** Borrows a resource for native admission.
     * @param functions runtime
     * @param operation admission operation
     * @param <T> operation result
     * @return operation result
     * @hidden
     */
    public final <T> T borrow(NativeFunctions functions, Function<MemorySegment, T> operation) {
        if (functions != nativeFunctions()) throw new IllegalArgumentException("resource belongs to another runtime");
        return withBorrowedHandle(operation);
    }

    protected void afterClose() {}
}
