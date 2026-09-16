package fr.vriege.beyondthestar.runtime;

import java.util.Set;

/**
 * Product, ABI and capability information captured from the loaded library.
 *
 * @param abiMajor compatibility-breaking native ABI generation
 * @param abiMinor additive ABI feature level
 * @param abiPatch native ABI correction level
 * @param productMajor BeyondTheStars product major version
 * @param productMinor BeyondTheStars product minor version
 * @param productPatch BeyondTheStars product patch version
 * @param capabilities immutable set of supported optional subsystems
 */
public record NativeVersion(
        int abiMajor,
        int abiMinor,
        int abiPatch,
        int productMajor,
        int productMinor,
        int productPatch,
        Set<Capability> capabilities) {
    /**
     * Defensively copies the capability set.
     *
     * @throws NullPointerException if {@code capabilities} is null
     */
    public NativeVersion {
        capabilities = Set.copyOf(capabilities);
    }

    /** Optional native subsystems advertised through the ABI 1.x capability bitset. */
    public enum Capability {
        /** Direct volume queries and path extraction. */
        VOLUME_QUERY,
        /** Distance-field clearance metadata and objectives. */
        CLEARANCE,
        /** Heading/pitch/turn constrained search. */
        KINEMATIC_QUERY,
        /** Immutable world snapshots. */
        SNAPSHOTS,
        /** Bounded asynchronous scheduling and cancellation. */
        ASYNC_QUERIES,
        /** Continuous curve fitting and sampling. */
        TRAJECTORIES,
        /** Stateful movement-command generation. */
        MOVEMENT,
        /** Extended native diagnostics and error retrieval. */
        DIAGNOSTICS,
        /** Version-negotiated native function dispatch. */
        VERSIONED_DISPATCH,
        /** Recast-backed walkable ground navigation meshes. */
        GROUND_NAVIGATION,
        /** Immutable ground-mesh and last-query rendering snapshots. */
        GROUND_DEBUG,
        /** High-level provider, agent, routing and update facade. */
        ENGINE,
        /** Persistent tiled Ground worlds with dirty-region synchronization. */
        GROUND_STREAMING,
        /** ORCA and ContextSteering native solvers. */
        AVOIDANCE
    }
}
