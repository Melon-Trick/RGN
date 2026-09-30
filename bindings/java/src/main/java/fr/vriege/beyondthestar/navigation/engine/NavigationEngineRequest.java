package fr.vriege.beyondthestar.navigation.engine;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.time.Duration;
import java.util.Objects;

/** Owned, cancellable handle to a request planned by the native Engine scheduler. */
@SuppressWarnings("exports")
public final class NavigationEngineRequest extends NativeResource {
    NavigationEngineRequest(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /**
     * Returns the native diagnostic identity.
     *
     * @return nonzero request identity
     */
    public long id() {
        return nativeFunctions().engineQueries().engineRequestId(handle());
    }

    /**
     * Reads the current lifecycle without blocking.
     *
     * @return current native state
     */
    public NavigationEngineRequestState state() {
        return NavigationEngineRequestState.fromNative(
                nativeFunctions().engineQueries().engineRequestState(handle()));
    }

    /**
     * Requests cooperative cancellation.
     *
     * @return whether cancellation was accepted
     */
    public boolean cancel() {
        int status = nativeFunctions().engineQueries().engineRequestCancel(handle());
        if (status == NativeStatus.NOT_READY.nativeValue()) {
            return false;
        }
        nativeFunctions().check(status);
        return true;
    }

    /**
     * Waits for a terminal native state without consuming the result.
     *
     * @param timeout maximum caller wait
     * @return {@code true} when terminal, or {@code false} when this wait elapsed
     */
    public boolean await(Duration timeout) {
        Objects.requireNonNull(timeout, "timeout");
        if (timeout.isNegative()) {
            throw new IllegalArgumentException("timeout cannot be negative");
        }
        final long milliseconds;
        try {
            milliseconds = timeout.toMillis();
        } catch (ArithmeticException exception) {
            throw new IllegalArgumentException("timeout does not fit the native ABI", exception);
        }
        int status = nativeFunctions().engineQueries().engineRequestWait(handle(), milliseconds);
        if (status == NativeStatus.NOT_READY.nativeValue()) {
            return false;
        }
        nativeFunctions().check(status);
        return true;
    }

    /**
     * Reads completed request metadata.
     *
     * @return accepted movement request metadata
     */
    public NavigationEngineStart result() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_START_INFO);
            nativeFunctions().engineQueries().engineRequestResult(handle(), result);
            return new NavigationEngineStart(
                    result.get(JAVA_LONG, NativeAbi.EngineStartInfo.REQUEST_ID),
                    NativeStatus.fromNative(result.get(JAVA_INT, NativeAbi.EngineStartInfo.PATH_STATUS)));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().engineQueries().engineRequestDestroy(current);
    }
}
