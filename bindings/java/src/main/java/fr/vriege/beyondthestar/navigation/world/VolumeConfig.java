package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.navigation.engine.NavigationVolumeSetup;
import java.util.Objects;
import java.util.function.Consumer;

/**
 * Construction geometry and hard allocation limits for a navigation volume.
 *
 * <p>The two voxel limits protect a host from unbounded allocations caused by malformed assets or
 * extreme runtime rebuilds. The distance-field limit may be zero to disable eager propagation; other budgets use positive Java
 * {@code long} values. Choose limits from production telemetry rather than simply using
 * {@link Long#MAX_VALUE}.</p>
 *
 * @param bounds world-space extent represented by the volume
 * @param voxelSize edge length of one cubic cell in world units
 * @param maximumVoxels hard maximum number of allocated spatial voxels
 * @param maximumDistanceFieldVoxels hard maximum number of distance-field voxels
 * @param maximumPropagatedDistance distance-field propagation clamp in world units
 * @param obstaclePadding geometry dilation in world units
 */
public record VolumeConfig(
        Bounds3 bounds,
        float voxelSize,
        long maximumVoxels,
        long maximumDistanceFieldVoxels,
        float maximumPropagatedDistance,
        float obstaclePadding) {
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
        if (maximumVoxels <= 0 || maximumDistanceFieldVoxels < 0) {
            throw new IllegalArgumentException("voxel limit must be positive and distance-field limit nonnegative");
        }
        if (!Float.isFinite(maximumPropagatedDistance)
                || maximumPropagatedDistance < 0
                || (maximumDistanceFieldVoxels > 0 && maximumPropagatedDistance == 0)) {
            throw new IllegalArgumentException("maximumPropagatedDistance must be positive");
        }
        if (!Float.isFinite(obstaclePadding) || obstaclePadding < 0)
            throw new IllegalArgumentException("obstaclePadding must be nonnegative");
    }

    /** Legacy constructor with default geometry padding.
     * @param bounds extent
     * @param voxelSize cell size
     * @param maximumVoxels voxel budget
     * @param maximumDistanceFieldVoxels distance-field budget, zero disables propagation
     * @param maximumPropagatedDistance propagation clamp */
    public VolumeConfig(
            Bounds3 bounds,
            float voxelSize,
            long maximumVoxels,
            long maximumDistanceFieldVoxels,
            float maximumPropagatedDistance) {
        this(
                bounds,
                voxelSize,
                maximumVoxels,
                maximumDistanceFieldVoxels,
                maximumPropagatedDistance,
                NavigationDefaults.Volume.Build.OBSTACLE_PADDING);
    }
    /** Configures a volume without a terminal builder call.
     * @param bounds initial extent
     * @param configure synchronous configuration
     * @return complete policy */
    public static VolumeConfig configure(Bounds3 bounds, Consumer<NavigationVolumeSetup> configure) {
        var setup = new NavigationVolumeSetup(bounds);
        Objects.requireNonNull(configure).accept(setup);
        return setup.snapshot();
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
