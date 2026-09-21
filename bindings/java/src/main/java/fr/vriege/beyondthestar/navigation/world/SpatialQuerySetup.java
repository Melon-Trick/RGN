package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;

/** Fluent spatial limits initialized from shared defaults. */
public final class SpatialQuerySetup {
    private float agentRadius;
    private float maximumProjectionDistance;
    private long maximumVisitedVoxels;
    private long randomAttemptBudget;
    private long randomSeed;
    private RetainedMemoryBudget scratchBudget;

    SpatialQuerySetup() {
        var defaults = SpatialQueryConfig.defaults();
        agentRadius = defaults.agentRadius();
        maximumProjectionDistance = defaults.maximumProjectionDistance();
        maximumVisitedVoxels = defaults.maximumVisitedVoxels();
        randomAttemptBudget = defaults.randomAttemptBudget();
        randomSeed = defaults.randomSeed();
    }
    /** Sets clearance radius.
     * @param value radius
     * @return this setup */
    public SpatialQuerySetup agentRadius(float value) {
        agentRadius = value;
        return this;
    }
    /** Sets projection range.
     * @param value distance
     * @return this setup */
    public SpatialQuerySetup maximumProjectionDistance(float value) {
        maximumProjectionDistance = value;
        return this;
    }
    /** Sets projection work budget.
     * @param value voxel visits
     * @return this setup */
    public SpatialQuerySetup maximumVisitedVoxels(long value) {
        maximumVisitedVoxels = value;
        return this;
    }
    /** Sets sampling work budget.
     * @param value attempts
     * @return this setup */
    public SpatialQuerySetup randomAttemptBudget(long value) {
        randomAttemptBudget = value;
        return this;
    }
    /** Sets deterministic seed.
     * @param value raw bits
     * @return this setup */
    public SpatialQuerySetup randomSeed(long value) {
        randomSeed = value;
        return this;
    }
    /** Sets an optional projection scratch ledger, borrowed during each query.
     * @param value ledger, or null for default allocation
     * @return this setup */
    public SpatialQuerySetup scratchBudget(RetainedMemoryBudget value) {
        scratchBudget = value;
        return this;
    }

    SpatialQueryConfig settings() {
        return new SpatialQueryConfig(
                agentRadius,
                maximumProjectionDistance,
                maximumVisitedVoxels,
                randomAttemptBudget,
                randomSeed,
                scratchBudget);
    }
}
