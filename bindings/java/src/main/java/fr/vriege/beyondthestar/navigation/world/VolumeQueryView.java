package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;

/** Borrowed read-only voxel world. Every operation is scoped to its planner callback. */
public interface VolumeQueryView {
    /** Returns world bounds.
     * @return bounds */
    Bounds3 bounds();
    /** Returns voxel grid dimensions.
     * @return dimensions */
    VoxelCoordinate dimensions();
    /** Returns voxel edge length.
     * @return world units */
    float voxelSize();
    /** Returns the observed generation.
     * @return unsigned generation */
    long revision();
    /** Tests grid membership.
     * @param coordinate voxel
     * @return inside grid */
    boolean contains(VoxelCoordinate coordinate);
    /** Tests occupancy.
     * @param coordinate voxel
     * @return occupied */
    boolean occupied(VoxelCoordinate coordinate);
    /** Samples clearance.
     * @param coordinate voxel
     * @param maximumDistance search bound
     * @return world units */
    float clearance(VoxelCoordinate coordinate, float maximumDistance);
    /** Returns voxel center.
     * @param coordinate voxel
     * @return world position */
    Vec3 voxelCenter(VoxelCoordinate coordinate);
}
