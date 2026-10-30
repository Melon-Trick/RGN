package fr.vriege.rgn.navigation.world;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.geometry.VoxelCoordinate;

/** Native closest navigable point.
 * @param position projected position in volume coordinates
 * @param voxel source cell index
 * @param distance distance from the requested position */
public record SpatialProjection(Vec3 position, VoxelCoordinate voxel, float distance) {}
