package fr.vriege.beyondthestar.navigation.query;

import fr.vriege.beyondthestar.geometry.VoxelCoordinate;

/** Thread-safe observational callback. Never mutate or reenter the queried world. */
@FunctionalInterface
public interface QueryExpansionListener {
    /** Receives one native expansion, on the searching thread.
     * @param volume source identity
     * @param coordinate expanded voxel
     * @param cost accumulated search cost
     */
    void expanded(long volume, VoxelCoordinate coordinate, float cost);
}
