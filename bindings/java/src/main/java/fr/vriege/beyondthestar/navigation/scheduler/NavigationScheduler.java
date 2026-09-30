package fr.vriege.beyondthestar.navigation.scheduler;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.internal.query.NativeQueryCodec;
import fr.vriege.beyondthestar.internal.query.policy.NativeQueryPolicy;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.NavigationQuery;
import fr.vriege.beyondthestar.navigation.world.NavigationSnapshot;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.time.Duration;
import java.util.Objects;

/**
 * Bounded native worker pool for prioritized, cancellable path requests.
 *
 * <p>One scheduler should service many requests. Queue capacity provides backpressure and each
 * {@link AsyncPathQuery} may impose separate queue-wait and execution budgets. Submission copies
 * request settings and the returned {@link NavigationQuery} retains its source snapshot.</p>
 *
 * <p>Closing a scheduler releases this handle. Its worker pool remains alive while retained by a navigator. The application should first stop submissions,
 * cancel or await outstanding queries, close their handles, and only then close the scheduler.</p>
 */
@SuppressWarnings("exports")
public final class NavigationScheduler extends NativeResource {
    /**
     * Infrastructure constructor used by the SDK facade.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @hidden
     */
    public NavigationScheduler(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /**
     * Submits one path request against an immutable snapshot.
     *
     * @param snapshot open snapshot created by the same SDK instance
     * @param query path request, priority and latency budgets
     * @return an owned query handle immediately after native acceptance
     * @throws NullPointerException if an argument is null
     * @throws IllegalArgumentException if the snapshot belongs to another SDK instance
     * @throws NativeException with {@link NativeStatus#BUDGET_EXCEEDED} when the queue rejects the
     *     request, or another status for invalid settings/allocation failures
     */
    public NavigationQuery submit(NavigationSnapshot snapshot, AsyncPathQuery query) {
        Objects.requireNonNull(snapshot, "snapshot");
        Objects.requireNonNull(query, "query");
        requireSameLibrary(snapshot);
        return NativeQueries.withObserver(
                nativeFunctions(), query.path().observer(), observer -> submitBorrowed(snapshot, query, observer));
    }

    private NavigationQuery submitBorrowed(NavigationSnapshot snapshot, AsyncPathQuery query, MemorySegment observer) {
        try (NativeQueryPolicy policy =
                        new NativeQueryPolicy(nativeFunctions(), query.path().customPolicy());
                Arena arena = Arena.ofConfined()) {
            MemorySegment nativeQuery = NativeStructures.structure(arena, NativeAbi.Size.ASYNC_QUERY);
            NativeQueryCodec.writeAsyncQuery(nativeQuery, query);
            policy.attach(nativeQuery, NativeAbi.AsyncQuery.PATH);
            nativeQuery.set(ADDRESS, NativeAbi.AsyncQuery.OBSERVER, observer);
            MemorySegment result =
                    nativeFunctions().scheduler().schedulerSubmit(handle(), handleOf(snapshot), nativeQuery, arena);
            return new NavigationQuery(nativeFunctions(), result, snapshot);
        }
    }

    /**
     * Captures current queue depth, lifetime counters and accumulated timing.
     *
     * <p>Counters are observational and may change immediately in a concurrent application. Use
     * them for telemetry and capacity planning rather than synchronization.</p>
     *
     * @return immutable scheduler statistics
     * @throws IllegalStateException if this scheduler is closed
     * @throws NativeException if statistics cannot be read
     */
    public SchedulerStats stats() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment stats = NativeStructures.structure(arena, NativeAbi.Size.SCHEDULER_STATS);
            nativeFunctions().scheduler().schedulerStats(handle(), stats);
            return new SchedulerStats(
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.QUEUED),
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.RUNNING),
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.SUBMITTED),
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.COMPLETED),
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.CANCELLED),
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.TIMED_OUT),
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.REJECTED),
                    stats.get(JAVA_LONG, NativeAbi.SchedulerStats.QUEUE_HIGH_WATERMARK),
                    Duration.ofNanos(stats.get(JAVA_LONG, NativeAbi.SchedulerStats.TOTAL_QUEUE_WAIT_NANOSECONDS)),
                    Duration.ofNanos(stats.get(JAVA_LONG, NativeAbi.SchedulerStats.TOTAL_EXECUTION_NANOSECONDS)));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().scheduler().schedulerDestroy(current);
    }
}
