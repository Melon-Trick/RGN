package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/**
 * Bounded process-local policy for one high-level navigation engine.
 *
 * @param maximumDiagnosticRecords maximum native diagnostic records retained by the engine
 * @param workerCount Engine scheduler workers and per-call formation query concurrency
 * @param maximumQueuedJobs shared Engine queue capacity
 * @param maximumCachedPaths exact-query cache capacity per provider
 * @param maximumCachedPathBytes retained path-cache payload bytes shared by all Engine regions; zero disables caching
 * @param maximumRetainedBytes shared cache/Ground-source/mesh/plan/corridor/action-execution/registered-link payload and
 *                            multi-domain/Surface and SVO fine/coarse search/reconstruction scratch budget;
 *                            includes registry/graph index and checkpoint containers; excludes
 *                            owner/control-block overhead, generation reports/export buffers,
 *                            nested paths/results, clearance caches and other provider/build/fitting scratch.
 *                            World projection scratch participates, while neighbour output is caller-owned.
 *                            Empty native containers may require storage: a ceiling too low for them can
 *                            refuse Engine creation with OUT_OF_MEMORY, including a zero ceiling.
 * @param localRebuildPriority base priority for local world rebuilds
 * @param nearAgentPriorityBoost rebuild priority added beside active agents
 * @param nearAgentDistance distance over which the rebuild boost falls to zero
 * @param stationaryObstacleSpeed maximum speed considered stationary
 * @param stationaryObstacleSeconds time before a stationary obstacle is integrated
 * @param temporaryObstaclePadding safety padding around integrated obstacles
 */
public record NavigationEngineConfig(
        long maximumDiagnosticRecords,
        long workerCount,
        long maximumQueuedJobs,
        long maximumCachedPaths,
        long maximumCachedPathBytes,
        long maximumRetainedBytes,
        int localRebuildPriority,
        int nearAgentPriorityBoost,
        float nearAgentDistance,
        float stationaryObstacleSpeed,
        float stationaryObstacleSeconds,
        float temporaryObstaclePadding) {
    /** Validates the diagnostic retention bound. */
    public NavigationEngineConfig {
        if (maximumDiagnosticRecords <= 0 || workerCount <= 0 || maximumQueuedJobs <= 0) {
            throw new IllegalArgumentException("Engine resource limits must be positive");
        }
        if (maximumCachedPaths < 0
                || maximumCachedPathBytes < 0
                || maximumRetainedBytes < 0
                || nearAgentPriorityBoost < 0) {
            throw new IllegalArgumentException("Engine cache and priority boost cannot be negative");
        }
        if (!Float.isFinite(nearAgentDistance)
                || nearAgentDistance <= 0.0F
                || !Float.isFinite(stationaryObstacleSpeed)
                || stationaryObstacleSpeed < 0.0F
                || !Float.isFinite(stationaryObstacleSeconds)
                || stationaryObstacleSeconds <= 0.0F
                || !Float.isFinite(temporaryObstaclePadding)
                || temporaryObstaclePadding < 0.0F) {
            throw new IllegalArgumentException("Engine distances and obstacle policy are invalid");
        }
    }

    /**
     * Changes the shared payload and participating query scratch ceiling without rewriting unrelated policies.
     * @param bytes shared payload and query scratch byte budget; zero disallows admission
     * @return validated configuration; excludes constraints, graphs, nested paths/results and other provider/build/fitting scratch
     */
    public NavigationEngineConfig withMaximumRetainedBytes(long bytes) {
        return withResources(workerCount, bytes);
    }

    /** Configure scheduler workers and bounded parallel formation queries.
     * Synchronous formation calls use separate scoped consumers and join them before publication.
     * @param count positive worker count, including the formation caller
     * @return validated configuration
     */
    public NavigationEngineConfig withWorkers(long count) {
        return withResources(count, maximumRetainedBytes);
    }

    private NavigationEngineConfig withResources(long workers, long bytes) {
        return new NavigationEngineConfig(
                maximumDiagnosticRecords,
                workers,
                maximumQueuedJobs,
                maximumCachedPaths,
                maximumCachedPathBytes,
                bytes,
                localRebuildPriority,
                nearAgentPriorityBoost,
                nearAgentDistance,
                stationaryObstacleSpeed,
                stationaryObstacleSeconds,
                temporaryObstaclePadding);
    }

    /**
     * Returns production defaults.
     *
     * @return configuration retaining at most 4096 records
     */
    public static NavigationEngineConfig defaults() {
        return new NavigationEngineConfig(
                NavigationDefaults.Runtime.Engine.MAXIMUM_DIAGNOSTIC_RECORDS,
                NavigationDefaults.Runtime.Scheduler.WORKER_COUNT,
                NavigationDefaults.Runtime.Scheduler.MAXIMUM_QUEUED_QUERIES,
                NavigationDefaults.Runtime.Engine.MAXIMUM_CACHED_PATHS,
                NavigationDefaults.Runtime.Engine.MAXIMUM_CACHED_PATH_BYTES,
                NavigationDefaults.Runtime.Engine.MAXIMUM_RETAINED_BYTES,
                NavigationDefaults.Runtime.Engine.LOCAL_REBUILD_PRIORITY,
                NavigationDefaults.Runtime.Engine.NEAR_AGENT_PRIORITY_BOOST,
                NavigationDefaults.Runtime.Engine.NEAR_AGENT_DISTANCE,
                NavigationDefaults.Runtime.Engine.STATIONARY_OBSTACLE_SPEED,
                NavigationDefaults.Runtime.Engine.STATIONARY_OBSTACLE_SECONDS,
                NavigationDefaults.Runtime.Engine.TEMPORARY_OBSTACLE_PADDING);
    }
}
