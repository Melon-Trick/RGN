package fr.vriege.beyondthestar.navigation.world;
/** Fluent native LPA* limits. */
public final class IncrementalSetup {
    private long maximumNodes, maximumPortals, maximumExpansions;

    /** Starts with defaults from the shared configuration schema. */
    public IncrementalSetup() {
        var defaults = IncrementalConfig.defaults();
        maximumNodes = defaults.maximumNodes();
        maximumPortals = defaults.maximumPortals();
        maximumExpansions = defaults.maximumExpansions();
    }
    /**
     * Limits the captured node count.
     *
     * @param value node cap
     * @return this
     */
    public IncrementalSetup maximumNodes(long value) {
        maximumNodes = value;
        return this;
    }
    /**
     * Limits the captured portal count.
     *
     * @param value portal cap
     * @return this
     */
    public IncrementalSetup maximumPortals(long value) {
        maximumPortals = value;
        return this;
    }
    /**
     * Limits expansions in each repair call.
     *
     * @param value expansions per call
     * @return this
     */
    public IncrementalSetup maximumExpansions(long value) {
        maximumExpansions = value;
        return this;
    }
    /**
     * Returns validated immutable settings.
     *
     * @return validated settings
     */
    public IncrementalConfig settings() {
        return new IncrementalConfig(maximumNodes, maximumPortals, maximumExpansions);
    }
}
