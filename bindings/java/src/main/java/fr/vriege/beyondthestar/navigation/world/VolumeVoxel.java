package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.VoxelCoordinate;

/** Cell qualified by its native Volume identity.
 * @param volume native identity
 * @param voxel local cell index */
public record VolumeVoxel(long volume, VoxelCoordinate voxel) {}
