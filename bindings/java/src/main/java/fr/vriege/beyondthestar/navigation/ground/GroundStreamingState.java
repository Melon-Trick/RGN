package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.runtime.NativeStatus;

/**
 * Current native publication and background refinement, not historical synchronization telemetry.
 * A refinement failure does not discard usable coarse data. Reading this snapshot does not wait
 * for the job, capture geometry or rebuild navigation.
 *
 * @param revision published stream revision
 * @param activeTileCount currently navigable tiles
 * @param coarseTileCount published tiles still using the coarse resolution
 * @param pendingRefinementCount inputs in an unfinished refinement batch
 * @param refinementStatus native refinement outcome; provisional while a batch is pending
 */
public record GroundStreamingState(
        long revision,
        long activeTileCount,
        long coarseTileCount,
        long pendingRefinementCount,
        NativeStatus refinementStatus) {}
