package fr.vriege.beyondthestar.navigation.world;

import java.util.List;

/** One native boundary voxel and its resolved adjacency.
 * @param spatialCode Morton code
 * @param volumeIndex local volume index
 * @param layer native hierarchy layer (0..255)
 * @param faces BoundaryFace bit mask
 * @param navigable whether traversable
 * @param adjacent resolved neighbours */
public record ChunkBoundary(
        long spatialCode, long volumeIndex, int layer, int faces, boolean navigable, List<Adjacent> adjacent) {
    /** Validates fields and retains immutable input values. */
    public ChunkBoundary {
        adjacent = List.copyOf(adjacent);
        if (volumeIndex < 0 || layer < 0 || layer > 255 || faces < 0 || faces > 63)
            throw new IllegalArgumentException("invalid boundary");
    }
    /** Resolved neighbour cell.
     * @param volume target volume ID
     * @param spatialCode target Morton code */
    public record Adjacent(long volume, long spatialCode) {}
}
