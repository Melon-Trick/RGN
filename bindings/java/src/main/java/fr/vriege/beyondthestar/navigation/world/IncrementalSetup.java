package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;

/** Fluent native incremental search settings. */
public final class IncrementalSetup {
    private long maximumNodes, maximumPortals, maximumExpansions;
    private IncrementalAlgorithm algorithm;
    private ComputeBackend computeBackend;

    /** Selects native execution; unsupported combinations fail at creation.
     * @param value CPU or hardware Vulkan
     * @return this */
    public IncrementalSetup computeBackend(ComputeBackend value) {
        computeBackend = value;
        return this;
    }

    private boolean fineGraph;
    private RetainedMemoryBudget memoryBudget;

    /** Charges retained graph and mutable search buffers to a shared native ledger.
     * Native services retain it after its Java handle closes. A distinct Engine/query
     * ledger is rejected; use the same budget for both.
     * @param value shared budget, null to use the query budget or unbounded default
     * @return this */
    public IncrementalSetup memoryBudget(RetainedMemoryBudget value) {
        memoryBudget = value;
        return this;
    }

    /** Starts with defaults from the shared configuration schema. */
    public IncrementalSetup() {
        var defaults = IncrementalConfig.defaults();
        maximumNodes = defaults.maximumNodes();
        maximumPortals = defaults.maximumPortals();
        maximumExpansions = defaults.maximumExpansions();
        algorithm = defaults.algorithm();
        computeBackend = defaults.computeBackend();
        fineGraph = defaults.fineGraph();
    }
    /** Requires internal terrain graph repair when attached to Engine.
     * @param value require fine graphs rather than ordinary segment searches
     * @return this */
    public IncrementalSetup fineGraph(boolean value) {
        fineGraph = value;
        return this;
    }
    /** Selects the native strategy.
     * @param value incremental algorithm
     * @return this */
    public IncrementalSetup algorithm(IncrementalAlgorithm value) {
        algorithm = value;
        return this;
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
        return new IncrementalConfig(
                maximumNodes, maximumPortals, maximumExpansions, algorithm, fineGraph, memoryBudget, computeBackend);
    }
}
