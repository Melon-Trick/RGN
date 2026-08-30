package fr.vriege.beyondthestar;

import java.time.Duration;
import java.util.Objects;

/**
 * Path request plus scheduler priority and independent latency budgets.
 *
 * <p>Higher integer priorities are selected before lower priorities according to the native
 * scheduler policy. A zero duration disables that specific budget under ABI 1.2. Queue wait and
 * runtime are measured separately so a busy server can distinguish starvation from an expensive
 * search.</p>
 *
 * @param path immutable spatial/search request copied at submission
 * @param priority scheduler priority used relative to other queued requests
 * @param maximumQueueWait maximum time accepted in queue; zero disables this budget
 * @param maximumRuntime maximum native execution time; zero disables this budget
 */
public record AsyncPathQuery(
    PathQuery path,
    int priority,
    Duration maximumQueueWait,
    Duration maximumRuntime
) {
    /**
     * Validates required values and nonnegative budgets.
     *
     * @throws NullPointerException if a path or duration is null
     * @throws IllegalArgumentException if a duration is negative
     */
    public AsyncPathQuery {
        Objects.requireNonNull(path, "path");
        Objects.requireNonNull(maximumQueueWait, "maximumQueueWait");
        Objects.requireNonNull(maximumRuntime, "maximumRuntime");
        if (maximumQueueWait.isNegative() || maximumRuntime.isNegative()) {
            throw new IllegalArgumentException("query budgets cannot be negative");
        }
    }

    /**
     * Wraps a path request with neutral priority and no scheduler deadlines.
     *
     * @param path synchronous-style path request
     * @return asynchronous request without queue/runtime budgets
     */
    public static AsyncPathQuery of(PathQuery path) {
        return new AsyncPathQuery(path, 0, Duration.ZERO, Duration.ZERO);
    }
}
