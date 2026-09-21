package fr.vriege.beyondthestar.navigation.tactical;
/** Callback-local fluent tactical configuration. */
public final class TacticalSetup {
    private long maximumEnumeratedVoxels;
    private long maximumRegions;
    private long maximumVisibilityPairs;
    private boolean buildVisibility;
    /** Initializes native defaults. */
    public TacticalSetup() {
        var defaults = TacticalConfig.defaults();
        maximumEnumeratedVoxels = defaults.maximumEnumeratedVoxels();
        maximumRegions = defaults.maximumRegions();
        maximumVisibilityPairs = defaults.maximumVisibilityPairs();
        buildVisibility = defaults.buildVisibility();
    }
    /** Sets maximumEnumeratedVoxels.
     * @param value native parameter
     * @return this setup */
    public TacticalSetup maximumEnumeratedVoxels(long value) {
        maximumEnumeratedVoxels = value;
        return this;
    }
    /** Sets maximumRegions.
     * @param value native parameter
     * @return this setup */
    public TacticalSetup maximumRegions(long value) {
        maximumRegions = value;
        return this;
    }
    /** Sets maximumVisibilityPairs.
     * @param value native parameter
     * @return this setup */
    public TacticalSetup maximumVisibilityPairs(long value) {
        maximumVisibilityPairs = value;
        return this;
    }
    /** Sets buildVisibility.
     * @param value native parameter
     * @return this setup */
    public TacticalSetup buildVisibility(boolean value) {
        buildVisibility = value;
        return this;
    }
    /** Captures the settings.
     * @return immutable settings */
    public TacticalConfig settings() {
        return new TacticalConfig(maximumEnumeratedVoxels, maximumRegions, maximumVisibilityPairs, buildVisibility);
    }
}
