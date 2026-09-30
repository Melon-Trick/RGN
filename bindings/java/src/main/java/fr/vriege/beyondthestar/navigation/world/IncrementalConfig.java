package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;
import java.util.Objects;
import java.util.function.Consumer;

/** Bounded native incremental search settings.
 * @param maximumNodes snapshot node cap
 * @param maximumPortals snapshot directed portal cap
 * @param maximumExpansions expansions per repair call
 * @param algorithm native search strategy
 * @param fineGraph require fine terrain graph repair in Engine domain routes
 * @param memoryBudget optional shared ledger, null for the query or unbounded default
 * @param computeBackend native execution backend; unsupported pairs are refused */
public record IncrementalConfig(
        long maximumNodes,
        long maximumPortals,
        long maximumExpansions,
        IncrementalAlgorithm algorithm,
        boolean fineGraph,
        RetainedMemoryBudget memoryBudget,
        ComputeBackend computeBackend) {
    /** Validates and retains the supplied record components. */
    public IncrementalConfig {
        Objects.requireNonNull(algorithm);
        Objects.requireNonNull(computeBackend);
        if (maximumNodes <= 0 || maximumPortals <= 0 || maximumExpansions <= 0)
            throw new IllegalArgumentException("positive incremental limits required");
    }
    /** Preserves the shared-ledger constructor with CPU execution.
     * @param maximumNodes node cap
     * @param maximumPortals portal cap
     * @param maximumExpansions expansion cap
     * @param algorithm native strategy
     * @param fineGraph require fine graphs
     * @param memoryBudget shared ledger */
    public IncrementalConfig(
            long maximumNodes,
            long maximumPortals,
            long maximumExpansions,
            IncrementalAlgorithm algorithm,
            boolean fineGraph,
            RetainedMemoryBudget memoryBudget) {
        this(maximumNodes, maximumPortals, maximumExpansions, algorithm, fineGraph, memoryBudget, ComputeBackend.CPU);
    }
    /** Preserves the fine-graph configuration constructor.
     * @param maximumNodes node cap
     * @param maximumPortals portal cap
     * @param maximumExpansions expansion cap
     * @param algorithm native strategy
     * @param fineGraph require internal terrain graphs */
    public IncrementalConfig(
            long maximumNodes,
            long maximumPortals,
            long maximumExpansions,
            IncrementalAlgorithm algorithm,
            boolean fineGraph) {
        this(maximumNodes, maximumPortals, maximumExpansions, algorithm, fineGraph, null);
    }
    /** Preserves the original strategy constructor.
     * @param maximumNodes node cap
     * @param maximumPortals portal cap
     * @param maximumExpansions expansion cap
     * @param algorithm native strategy */
    public IncrementalConfig(
            long maximumNodes, long maximumPortals, long maximumExpansions, IncrementalAlgorithm algorithm) {
        this(maximumNodes, maximumPortals, maximumExpansions, algorithm, false);
    }
    /** Preserves the original reverse LPA* configuration constructor.
     * @param maximumNodes node cap
     * @param maximumPortals portal cap
     * @param maximumExpansions expansion cap */
    public IncrementalConfig(long maximumNodes, long maximumPortals, long maximumExpansions) {
        this(maximumNodes, maximumPortals, maximumExpansions, IncrementalAlgorithm.REVERSE_LPA);
    }
    /**
     * Returns the defaults generated from the shared native configuration schema.
     *
     * @return shared defaults
     */
    public static IncrementalConfig defaults() {
        return new IncrementalConfig(
                NavigationDefaults.Pathfinding.Incremental.MAXIMUM_NODES,
                NavigationDefaults.Pathfinding.Incremental.MAXIMUM_PORTALS,
                NavigationDefaults.Pathfinding.Incremental.MAXIMUM_EXPANSIONS,
                IncrementalAlgorithm.values()[NavigationDefaults.Pathfinding.Incremental.ALGORITHM],
                NavigationDefaults.Pathfinding.Incremental.FINE_GRAPH,
                null,
                ComputeBackend.values()[NavigationDefaults.Pathfinding.Incremental.COMPUTE_BACKEND]);
    }
    /**
     * Creates an immutable configuration through fluent input.
     *
     * @param configure fluent settings
     * @return immutable settings
     */
    public static IncrementalConfig configure(Consumer<IncrementalSetup> configure) {
        var setup = new IncrementalSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
