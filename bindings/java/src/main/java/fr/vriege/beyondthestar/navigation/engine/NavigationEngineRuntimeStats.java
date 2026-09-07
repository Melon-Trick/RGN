package fr.vriege.beyondthestar.navigation.engine;

/**
 * Unified scheduling, automatic-repath and exact-query cache counters.
 *
 * @param queuedJobs jobs waiting for a native worker
 * @param runningJobs jobs currently executing
 * @param submittedJobs jobs accepted since Engine creation
 * @param completedJobs jobs completed since Engine creation
 * @param cancelledJobs jobs cancelled since Engine creation
 * @param automaticRepaths routes automatically recalculated after local invalidation
 * @param localInvalidations accepted world-change notifications
 * @param cachedPaths exact paths currently retained
 * @param cacheHits exact-query cache hits
 * @param cacheMisses exact-query cache misses
 * @param cacheEvictions paths evicted by capacity policy
 * @param cacheInvalidations paths removed after world changes
 * @param cacheRetainedBytes retained cache payload, excluding allocator metadata and caller results
 * @param retainedPayloadBytes shared cache/Ground/owned-plan/deduplicated-corridor,
 *                             multi-domain graph/index/checkpoint and live query scratch reservations;
 *                             not process RSS
 */
public record NavigationEngineRuntimeStats(
        long queuedJobs,
        long runningJobs,
        long submittedJobs,
        long completedJobs,
        long cancelledJobs,
        long automaticRepaths,
        long localInvalidations,
        long cachedPaths,
        long cacheHits,
        long cacheMisses,
        long cacheEvictions,
        long cacheInvalidations,
        long cacheRetainedBytes,
        long retainedPayloadBytes) {}
