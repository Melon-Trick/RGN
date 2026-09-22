package fr.vriege.beyondthestar.navigation.world;
/** Fluent shared residency configuration. */
public final class ResidencySetup {
    private float predictionSeconds;
    private float retentionDistance;
    private float rebuildCostWeight;
    private boolean evictUnderPressure;
    /** Creates default values. */
    public ResidencySetup() {
        var defaults = ResidencyConfig.defaults();
        predictionSeconds = defaults.predictionSeconds();
        retentionDistance = defaults.retentionDistance();
        rebuildCostWeight = defaults.rebuildCostWeight();
        evictUnderPressure = defaults.evictUnderPressure();
    }
    /** Sets predictionSeconds.
     * @param value selected value
     * @return this setup */
    public ResidencySetup predictionSeconds(float value) {
        predictionSeconds = value;
        return this;
    }
    /** Sets retentionDistance.
     * @param value selected value
     * @return this setup */
    public ResidencySetup retentionDistance(float value) {
        retentionDistance = value;
        return this;
    }
    /** Sets rebuildCostWeight.
     * @param value selected value
     * @return this setup */
    public ResidencySetup rebuildCostWeight(float value) {
        rebuildCostWeight = value;
        return this;
    }
    /** Sets evictUnderPressure.
     * @param value selected value
     * @return this setup */
    public ResidencySetup evictUnderPressure(boolean value) {
        evictUnderPressure = value;
        return this;
    }
    /** Captures validated values.
     * @return configuration */
    public ResidencyConfig settings() {
        return new ResidencyConfig(predictionSeconds, retentionDistance, rebuildCostWeight, evictUnderPressure);
    }
}
