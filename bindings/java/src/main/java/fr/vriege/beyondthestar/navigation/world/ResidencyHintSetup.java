package fr.vriege.beyondthestar.navigation.world;
/** Fluent shared residency configuration. */
public final class ResidencyHintSetup {
    private float rebuildCostMs;
    private boolean pinned;
    /** Creates default values. */
    public ResidencyHintSetup() {
        var defaults = ResidencyHint.defaults();
        rebuildCostMs = defaults.rebuildCostMs();
        pinned = defaults.pinned();
    }
    /** Sets rebuildCostMs.
     * @param value selected value
     * @return this setup */
    public ResidencyHintSetup rebuildCostMs(float value) {
        rebuildCostMs = value;
        return this;
    }
    /** Sets pinned.
     * @param value selected value
     * @return this setup */
    public ResidencyHintSetup pinned(boolean value) {
        pinned = value;
        return this;
    }
    /** Captures validated values.
     * @return configuration */
    public ResidencyHint settings() {
        return new ResidencyHint(rebuildCostMs, pinned);
    }
}
