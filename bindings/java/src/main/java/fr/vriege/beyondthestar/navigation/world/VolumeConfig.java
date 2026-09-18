package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.internal.NavigationDefaults;
import java.util.Objects;

/**
 * Construction geometry and hard allocation limits for a navigation volume.
 *
 * <p>The two voxel limits protect a host from unbounded allocations caused by malformed assets or
 * extreme runtime rebuilds. They are native unsigned fields and therefore must be positive Java
 * {@code long} values. Choose limits from production telemetry rather than simply using
 * {@link Long#MAX_VALUE}.</p>
 *
 * @param bounds world-space extent represented by the volume
 * @param voxelSize edge length of one cubic cell in world units
 * @param maximumVoxels hard maximum number of allocated spatial voxels
 * @param maximumDistanceFieldVoxels hard maximum number of distance-field voxels
 * @param maximumPropagatedDistance distance-field propagation clamp in world units
 */
public record VolumeConfig(
        Bounds3 bounds,
        float voxelSize,
        long maximumVoxels,
        long maximumDistanceFieldVoxels,
        float maximumPropagatedDistance) {
    /**
     * Validates positive resolution, budgets and distance propagation.
     *
     * @throws NullPointerException if {@code bounds} is null
     * @throws IllegalArgumentException if a numeric limit is nonpositive
     */
    public VolumeConfig {
        Objects.requireNonNull(bounds, "bounds");
        if (bounds.min().x() >= bounds.max().x()
                || bounds.min().y() >= bounds.max().y()
                || bounds.min().z() >= bounds.max().z()) {
            throw new IllegalArgumentException("volume bounds must have positive extent on every axis");
        }
        if (!Float.isFinite(voxelSize) || !(voxelSize > 0.0F)) {
            throw new IllegalArgumentException("voxelSize must be positive");
        }
        if (maximumVoxels <= 0 || maximumDistanceFieldVoxels <= 0) {
            throw new IllegalArgumentException("voxel limits must be positive");
        }
        if (!Float.isFinite(maximumPropagatedDistance) || !(maximumPropagatedDistance > 0.0F)) {
            throw new IllegalArgumentException("maximumPropagatedDistance must be positive");
        }
    }

    /**
     * Creates the standard production-oriented limits for an extent and resolution.
     *
     * @param bounds world-space extent
     * @param voxelSize positive cell edge length
     * @return configuration using the canonical cross-language volume budgets
     */
    public static VolumeConfig defaults(Bounds3 bounds, float voxelSize) {
        return new VolumeConfig(
                bounds,
                voxelSize,
                NavigationDefaults.Volume.Build.MAXIMUM_VOXEL_COUNT,
                NavigationDefaults.Volume.Build.MAXIMUM_DISTANCE_FIELD_VOXEL_COUNT,
                NavigationDefaults.Volume.Build.MAXIMUM_PROPAGATED_DISTANCE);
    }
}
