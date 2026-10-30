package fr.vriege.rgn.geometry;

import fr.vriege.rgn.navigation.world.NavigationVolume;

/**
 * Integer coordinate of one voxel local to a {@link NavigationVolume}.
 *
 * @param x local voxel coordinate along the first volume axis
 * @param y local voxel coordinate along the second volume axis
 * @param z local voxel coordinate along the third volume axis
 */
public record VoxelCoordinate(int x, int y, int z) {}
