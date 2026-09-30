package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import java.lang.foreign.MemorySegment;
import java.util.Objects;

/** Borrowed load invocation. Completion retains the native payload immediately. */
@SuppressWarnings("exports")
public final class ChunkLoadRequest implements AutoCloseable {
    private final NativeFunctions runtime;
    private final MemorySegment request;
    private final Thread thread = Thread.currentThread();
    private volatile boolean closed;
    /** Infrastructure constructor.
     * @param runtime native runtime
     * @param request borrowed request
     * @hidden */
    public ChunkLoadRequest(NativeFunctions runtime, MemorySegment request) {
        this.runtime = runtime;
        this.request = request;
    }
    /** Retains this chunk; its Java handle may be closed immediately afterwards.
     * Duplicate completions poison the native load invocation.
     * @param chunk open chunk from the same runtime */
    public void complete(NavigationChunk chunk) {
        if (closed || Thread.currentThread() != thread)
            throw new IllegalStateException("chunk request escaped its callback");
        Objects.requireNonNull(chunk).borrow(runtime, value -> {
            runtime.archive().chunkLoadComplete(request, value);
            return null;
        });
    }
    /** Ends borrowed access; used by the callback bridge. */
    @Override
    public void close() {
        closed = true;
    }
}
