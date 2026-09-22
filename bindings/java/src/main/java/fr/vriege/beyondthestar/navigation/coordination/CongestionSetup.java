package fr.vriege.beyondthestar.navigation.coordination;
/** Fluent native congestion settings. */
public final class CongestionSetup {
    private long maximumObservations;
    private double halfLifeSeconds;
    private double expirySeconds;
    private float blendFactor;
    private float deadband;
    private float maximumPenalty;
    private CongestionScope scope;

    /** Starts with defaults from the shared configuration schema. */
    public CongestionSetup() {
        var defaults = CongestionConfig.defaults();
        maximumObservations = defaults.maximumObservations();
        halfLifeSeconds = defaults.halfLifeSeconds();
        expirySeconds = defaults.expirySeconds();
        blendFactor = defaults.blendFactor();
        deadband = defaults.deadband();
        maximumPenalty = defaults.maximumPenalty();
        scope = defaults.scope();
    }
    /**
     * Sets maximumObservations.
     * @param value value
     * @return this
     */
    public CongestionSetup maximumObservations(long value) {
        maximumObservations = value;
        return this;
    }
    /**
     * Sets halfLifeSeconds.
     * @param value value
     * @return this
     */
    public CongestionSetup halfLifeSeconds(double value) {
        halfLifeSeconds = value;
        return this;
    }
    /**
     * Sets expirySeconds.
     * @param value value
     * @return this
     */
    public CongestionSetup expirySeconds(double value) {
        expirySeconds = value;
        return this;
    }
    /**
     * Sets blendFactor.
     * @param value value
     * @return this
     */
    public CongestionSetup blendFactor(float value) {
        blendFactor = value;
        return this;
    }
    /**
     * Sets deadband.
     * @param value value
     * @return this
     */
    public CongestionSetup deadband(float value) {
        deadband = value;
        return this;
    }
    /**
     * Sets maximumPenalty.
     * @param value value
     * @return this
     */
    public CongestionSetup maximumPenalty(float value) {
        maximumPenalty = value;
        return this;
    }
    /**
     * Selects the domains to which observations apply.
     * @param value affected domain scope
     * @return this setup
     */
    public CongestionSetup scope(CongestionScope value) {
        scope = value;
        return this;
    }

    /** Returns validated immutable settings.
     * @return configuration snapshot
     */
    public CongestionConfig settings() {
        return new CongestionConfig(
                maximumObservations, halfLifeSeconds, expirySeconds, blendFactor, deadband, maximumPenalty, scope);
    }
}
