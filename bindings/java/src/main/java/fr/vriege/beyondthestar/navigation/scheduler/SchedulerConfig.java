package fr.vriege.beyondthestar.navigation.scheduler;

/**
 * Worker and queue limits for asynchronous pathfinding.
 *
 * @param workerCount number of native worker threads; size from measured CPU/query contention
 * @param maximumQueuedQueries hard accepted-but-not-running request limit used for backpressure
 */
public record SchedulerConfig(int workerCount, long maximumQueuedQueries) {
    /**
     * Validates positive worker and queue counts.
     *
     * @throws IllegalArgumentException if either limit is not positive
     */
    public SchedulerConfig {
        if (workerCount <= 0 || maximumQueuedQueries <= 0) {
            throw new IllegalArgumentException("scheduler limits must be positive");
        }
    }

    /**
     * Returns a small scheduler appropriate for development and low-concurrency hosts.
     *
     * @return two workers and a 1,024-query queue
     */
    public static SchedulerConfig defaults() {
        return new SchedulerConfig(2, 1_024L);
    }
}
