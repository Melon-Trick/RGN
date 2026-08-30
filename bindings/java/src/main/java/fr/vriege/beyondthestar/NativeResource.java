package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.internal.NativeFunctions;
import java.lang.foreign.MemorySegment;
import java.util.concurrent.atomic.AtomicReference;

/** Shared deterministic ownership contract for every opaque ABI handle. */
abstract class NativeResource implements AutoCloseable {
    private final NativeFunctions nativeFunctions;
    private final AtomicReference<MemorySegment> handle;

    NativeResource(NativeFunctions nativeFunctions, MemorySegment handle) {
        this.nativeFunctions = nativeFunctions;
        this.handle = new AtomicReference<>(handle);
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

    /**
     * Reports whether this Java owner has already released its native handle.
     *
     * <p>This is an observational convenience, not a cross-thread synchronization primitive. The
     * application must not race {@link #close()} against another operation.</p>
     *
     * @return {@code true} after the first successful/attempted close; otherwise {@code false}
     */
    public final boolean isClosed() {
        return handle.get().address() == 0L;
    }

    /**
     * Releases the owned native handle exactly once.
     *
     * <p>The method is idempotent. It does not close other independently owned resources, even when
     * this object retained them to enforce a lifetime dependency.</p>
     */
    @Override
    public final void close() {
        MemorySegment current = handle.getAndSet(MemorySegment.NULL);
        if (current.address() != 0L) {
            try {
                destroy(current);
            } finally {
                afterClose();
            }
        }
    }

    protected abstract void destroy(MemorySegment current);

    protected void afterClose() {}
}
