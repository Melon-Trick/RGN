package fr.vriege.beyondthestar.navigation.scheduler;

import java.time.Duration;

/**
 * Scheduler gauges, monotonic lifetime counters and accumulated timing.
 *
 * @param queued requests currently accepted but not executing
 * @param running requests currently executing
 * @param submitted total accepted submissions
 * @param completed total successfully completed submissions
 * @param cancelled total submissions ending by cancellation
 * @param timedOut total submissions ending by a configured deadline
 * @param rejected total submissions rejected by admission/backpressure
 * @param queueHighWatermark largest observed simultaneous queue depth
 * @param totalQueueWait accumulated time spent queued by started requests
 * @param totalExecution accumulated worker execution time
 */
public record SchedulerStats(
        long queued,
        long running,
        long submitted,
        long completed,
        long cancelled,
        long timedOut,
        long rejected,
        long queueHighWatermark,
        Duration totalQueueWait,
        Duration totalExecution) {}
