package fr.vriege.beyondthestar.navigation.world;
/** Callback-local regional admission policy. */
public final class ResolutionSetup {
    /** Creates native default settings. */
    public ResolutionSetup() {}

    private long maximumRegions = ResolutionConfig.defaults().maximumRegions();
    private float maximumConnectionGap = ResolutionConfig.defaults().maximumConnectionGap();
    private boolean rejectOverlaps = true;
    /** Sets the region budget.
     * @param value positive count
     * @return this setup */
    public ResolutionSetup maximumRegions(long value) {
        maximumRegions = value;
        return this;
    }
    /** Sets stitching distance.
     * @param value nonnegative distance
     * @return this setup */
    public ResolutionSetup maximumConnectionGap(float value) {
        maximumConnectionGap = value;
        return this;
    }
    /** Selects overlap admission.
     * @param value reject overlapping interiors
     * @return this setup */
    public ResolutionSetup rejectOverlaps(boolean value) {
        rejectOverlaps = value;
        return this;
    }
    /** Infrastructure snapshot.
     * @return immutable settings
     * @hidden */
    public ResolutionConfig config() {
        return new ResolutionConfig(maximumRegions, maximumConnectionGap, rejectOverlaps);
    }
}
