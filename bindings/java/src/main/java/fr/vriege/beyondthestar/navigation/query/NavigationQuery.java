package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.navigation.world.NavigationSnapshot;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.time.Duration;
import java.util.Objects;

/**
 * Cancellable handle to one asynchronous path request.
 *
 * <p>The handle exposes a native state machine. Waiting does not consume the result, and
 * {@link #result()} returns an independently owned copy whenever the completed result remains
 * available. Closing the handle releases query bookkeeping; it does not close paths already copied
 * from it.</p>
 *
 * <p>Cancellation is cooperative. A request that has completed or passed the cancellable phase may
 * return {@code false} from {@link #cancel()}.</p>
 */
@SuppressWarnings("exports")
public final class NavigationQuery extends NativeResource {
    @SuppressWarnings("unused")
    private NavigationSnapshot retainedSnapshot;

    /**
     * Infrastructure constructor used by the scheduler binding.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @param retainedSnapshot snapshot retained for the query lifetime
     * @hidden
     */
    public NavigationQuery(NativeFunctions nativeFunctions, MemorySegment handle, NavigationSnapshot retainedSnapshot) {
        super(nativeFunctions, handle);
        this.retainedSnapshot = retainedSnapshot;
    }

    /**
     * Returns the nonzero process-local scheduler identifier for diagnostics and tracing.
     *
     * @return native query identifier
     * @throws IllegalStateException if this handle is closed
     */
    public long id() {
        return nativeFunctions().scheduler().queryId(handle());
    }

    /**
     * Reads the latest native lifecycle state without blocking.
     *
     * @return known state, or {@link QueryState#UNKNOWN} for a value introduced by a newer ABI
     * @throws IllegalStateException if this handle is closed
     */
    public QueryState state() {
        return QueryState.fromNative(nativeFunctions().scheduler().queryState(handle()));
    }

    /**
     * Requests cooperative cancellation.
     *
     * @return {@code true} when cancellation was accepted; {@code false} when the request can no
     *     longer be cancelled
     * @throws IllegalStateException if this handle is closed
     * @throws NativeException for native failures other than a non-cancellable state
     */
    public boolean cancel() {
        int status = nativeFunctions().scheduler().queryCancel(handle());
        if (status == NativeStatus.NOT_READY.nativeValue()) {
            return false;
        }
        nativeFunctions().check(status);
        return true;
    }

    /**
     * Waits up to a caller-controlled duration for a terminal native state.
     *
     * <p>A zero duration is a poll. Returning {@code false} does not change the query and does not
     * mean the query's own runtime budget expired. The duration is converted to whole milliseconds;
     * sub-millisecond positive values therefore behave as a zero-duration poll.</p>
     *
     * @param timeout maximum caller wait, never negative
     * @return {@code true} if the query reached a terminal state; {@code false} if this wait elapsed
     * @throws NullPointerException if {@code timeout} is null
     * @throws IllegalArgumentException if it is negative or cannot fit the native millisecond field
     * @throws IllegalStateException if this handle is closed
     * @throws NativeException for native failures other than an elapsed wait
     */
    public boolean await(Duration timeout) {
        Objects.requireNonNull(timeout, "timeout");
        if (timeout.isNegative()) {
            throw new IllegalArgumentException("timeout cannot be negative");
        }
        long milliseconds;
        try {
            milliseconds = timeout.toMillis();
        } catch (ArithmeticException exception) {
            throw new IllegalArgumentException("timeout does not fit the native ABI", exception);
        }
        int status = nativeFunctions().scheduler().queryWait(handle(), milliseconds);
        if (status == NativeStatus.NOT_READY.nativeValue()) {
            return false;
        }
        nativeFunctions().check(status);
        return true;
    }

    /**
     * Copies the successful native result into an independently owned path.
     *
     * <p>Call after {@link #await(Duration)} returns {@code true} and {@link #state()} reports
     * {@link QueryState#SUCCEEDED}. A terminal failed, cancelled or timed-out query has no path.</p>
     *
     * @return an owned path that remains valid after this query is closed
     * @throws NativeException with {@link NativeStatus#NOT_READY} if no successful result is
     *     available
     * @throws IllegalStateException if this handle is closed
     */
    public NavigationPath result() {
        try (Arena arena = Arena.ofConfined()) {
            return new NavigationPath(
                    nativeFunctions(), nativeFunctions().scheduler().queryResult(handle(), arena));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().scheduler().queryDestroy(current);
    }

    @Override
    protected void afterClose() {
        retainedSnapshot = null;
    }
}
