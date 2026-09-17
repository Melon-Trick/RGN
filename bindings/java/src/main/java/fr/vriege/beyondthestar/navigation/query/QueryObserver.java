package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.function.Function;

/** Retained native search observer. Closing this handle does not cancel queued observations.
 * Callbacks can run on workers and must be thread-safe. Observation never changes a route;
 * callback exceptions are retained and reported by {@link #checkFailure()}, even after close.
 * Ground and Surface reject observation until they supply meaningful expansion telemetry.
 */
@SuppressWarnings("exports")
public final class QueryObserver extends NativeResource {
    private final Runnable checkFailure, release;
    /** Infrastructure constructor.
     * @param functions runtime
     * @param handle owned observer
     * @param checkFailure retained error reader
     * @param release Java ownership release
     * @hidden
     */
    public QueryObserver(NativeFunctions functions, MemorySegment handle, Runnable checkFailure, Runnable release) {
        super(functions, handle);
        this.checkFailure = checkFailure;
        this.release = release;
    }
    /** Reports the first callback exception. Does not clear it or affect navigation.
     * @throws IllegalStateException if a callback failed
     */
    public void checkFailure() {
        checkFailure.run();
    }
    /** Borrows this observer for native query admission.
     * @param functions runtime
     * @param operation admission operation
     * @param <T> operation result
     * @return operation result
     * @hidden
     */
    public <T> T borrow(NativeFunctions functions, Function<MemorySegment, T> operation) {
        if (functions != nativeFunctions()) throw new IllegalArgumentException("observer belongs to another runtime");
        return withBorrowedHandle(operation);
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().queryObserverDestroy(current);
    }

    @Override
    protected void afterClose() {
        release.run();
    }
}
