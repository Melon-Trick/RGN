package fr.vriege.beyondthestar.navigation.ground;

import java.io.Serializable;

/**
 * Immutable telemetry for one authoritative Ground geometry synchronization.
 *
 * @param revision monotonically increasing native stream revision
 * @param inputTriangleCount triangles in the submitted snapshot
 * @param activeTileCount tiles published after synchronization
 * @param unchangedTileCount tiles reused without rebuilding
 * @param rebuiltTileCount tiles rebuilt by this synchronization
 * @param removedTileCount obsolete tiles removed by this synchronization
 * @param pendingRefinementCount coarse tiles awaiting detailed replacement
 * @param partitionNanoseconds time spent partitioning and fingerprinting geometry
 * @param coarseBuildNanoseconds time spent building immediately published tiles
 * @param publicationNanoseconds time spent updating providers and portal topology
 * @param totalNanoseconds complete synchronous latency
 */
public record GroundStreamingUpdate(
        long revision,
        long inputTriangleCount,
        long activeTileCount,
        long unchangedTileCount,
        long rebuiltTileCount,
        long removedTileCount,
        long pendingRefinementCount,
        long partitionNanoseconds,
        long coarseBuildNanoseconds,
        long publicationNanoseconds,
        long totalNanoseconds)
        implements Serializable {}
