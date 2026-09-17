package fr.vriege.beyondthestar.navigation.world;

/** Copied native counters.
 * @param chunks native chunks
 * @param chunksEvaluated native chunksEvaluated
 * @param chunksRebuilt native chunksRebuilt
 * @param chunksReused native chunksReused
 * @param volumes native volumes
 * @param boundaryVoxels native boundaryVoxels
 * @param connections native connections
 * @param spatialBuckets native spatialBuckets
 * @param candidatePairsTested native candidatePairsTested
 * @param workersUsed native workersUsed
 */
public record ChunkBuildStats(
        long chunks,
        long chunksEvaluated,
        long chunksRebuilt,
        long chunksReused,
        long volumes,
        long boundaryVoxels,
        long connections,
        long spatialBuckets,
        long candidatePairsTested,
        long workersUsed) {}
