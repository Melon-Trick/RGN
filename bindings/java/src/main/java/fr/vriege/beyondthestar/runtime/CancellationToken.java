package fr.vriege.beyondthestar.runtime;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import java.lang.foreign.MemorySegment;

/** Monotonic native cancellation. Calling cancel concurrently with an executing borrowed call is
 * supported; closing a borrowed token is refused. Create a new token for a later operation. */
@SuppressWarnings("exports")
public final class CancellationToken extends NativeResource {
    /** Infrastructure owner.
     * @param runtime library
     * @param handle native token
     * @hidden */
    public CancellationToken(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }
    /** Requests cancellation of every native operation borrowing this token. */
    public void cancel() {
        withBorrowedHandle(value -> {
            nativeFunctions().execution().cancellationCancel(value);
            return null;
        });
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().execution().cancellationDestroy(value);
    }
}
