package fr.vriege.beyondthestar.navigation.engine;

/**
 * Agent compatibility, preference and cache policy for one overlapping Ground resolution.
 *
 * @param minimumAgentRadius smallest compatible agent radius
 * @param maximumAgentRadius largest compatible agent radius
 * @param traversalCostScale positive selection-cost multiplier; lower compatible values win
 * @param detailLevel diagnostic detail identity
 * @param maximumCachedPaths exact-query cache capacity for this level, or zero for Engine default
 */
public record GroundLodPolicy(
        float minimumAgentRadius,
        float maximumAgentRadius,
        float traversalCostScale,
        int detailLevel,
        long maximumCachedPaths) {
    /** Validates radius interval, cost and cache capacity. */
    public GroundLodPolicy {
        if (!Float.isFinite(minimumAgentRadius)
                || minimumAgentRadius < 0.0F
                || Float.isNaN(maximumAgentRadius)
                || maximumAgentRadius < minimumAgentRadius
                || !Float.isFinite(traversalCostScale)
                || traversalCostScale <= 0.0F
                || detailLevel < 0
                || maximumCachedPaths < 0L) {
            throw new IllegalArgumentException("invalid Ground LOD policy");
        }
    }

    /**
     * Returns an unrestricted single-resolution policy.
     *
     * @return default policy
     */
    public static GroundLodPolicy defaults() {
        return new GroundLodPolicy(0.0F, Float.MAX_VALUE, 1.0F, 0, 0L);
    }
}
