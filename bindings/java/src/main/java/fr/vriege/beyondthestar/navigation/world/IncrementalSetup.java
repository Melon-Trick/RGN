package fr.vriege.beyondthestar.navigation.world;
/** Fluent native LPA* limits. */
public final class IncrementalSetup {
    private long maximumNodes, maximumPortals, maximumExpansions;

    public IncrementalSetup() {
        var defaults = IncrementalConfig.defaults();
        maximumNodes = defaults.maximumNodes();
        maximumPortals = defaults.maximumPortals();
        maximumExpansions = defaults.maximumExpansions();
    }
    /** @param value node cap @return this */
    public IncrementalSetup maximumNodes(long value) {
        maximumNodes = value;
        return this;
    }
    /** @param value portal cap @return this */
    public IncrementalSetup maximumPortals(long value) {
        maximumPortals = value;
        return this;
    }
    /** @param value expansions per call @return this */
    public IncrementalSetup maximumExpansions(long value) {
        maximumExpansions = value;
        return this;
    }
    /** @return validated settings */
    public IncrementalConfig settings() {
        return new IncrementalConfig(maximumNodes, maximumPortals, maximumExpansions);
    }
}
