package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.Objects;

/** Callback-local configuration. The owning API validates and publishes after the callback returns. */
public final class NavigationVolumeSetup {
    private Bounds3 bounds;
    private float voxelSize;
    private long maximumVoxels;
    private long maximumDistanceFieldVoxels;
    private float maximumPropagatedDistance;
    private float obstaclePadding;

    /** Creates callback-local defaults.
     * @param bounds initial extent */
    public NavigationVolumeSetup(Bounds3 bounds) {
        settings(VolumeConfig.defaults(bounds, 1.0F));
    }

    /** Starts from a complete existing policy; subsequent setters override only selected fields.
     * @param value existing validated policy
     * @return this configuration
     */
    public NavigationVolumeSetup settings(VolumeConfig value) {
        Objects.requireNonNull(value, "value");
        bounds = value.bounds();
        voxelSize = value.voxelSize();
        maximumVoxels = value.maximumVoxels();
        maximumDistanceFieldVoxels = value.maximumDistanceFieldVoxels();
        maximumPropagatedDistance = value.maximumPropagatedDistance();
        obstaclePadding = value.obstaclePadding();
        return this;
    }

    /** Sets bounds; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationVolumeSetup bounds(Bounds3 value) {
        bounds = Objects.requireNonNull(value, "value");
        return this;
    }

    /** Sets voxelSize; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationVolumeSetup voxelSize(float value) {
        voxelSize = value;
        return this;
    }

    /** Sets maximumVoxels; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationVolumeSetup maximumVoxels(long value) {
        maximumVoxels = value;
        return this;
    }

    /** Sets maximumDistanceFieldVoxels; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationVolumeSetup maximumDistanceFieldVoxels(long value) {
        maximumDistanceFieldVoxels = value;
        return this;
    }

    /** Sets maximumPropagatedDistance; validation occurs when the owning call completes.
     * @param value selected value
     * @return this configuration
     */
    public NavigationVolumeSetup maximumPropagatedDistance(float value) {
        maximumPropagatedDistance = value;
        return this;
    }

    /** Sets the outward geometry dilation.
     * @param value nonnegative distance
     * @return this configuration */
    public NavigationVolumeSetup obstaclePadding(float value) {
        obstaclePadding = value;
        return this;
    }
    /** Infrastructure value snapshot.
     * @return validated policy
     * @hidden */
    public VolumeConfig snapshot() {
        return new VolumeConfig(
                bounds,
                voxelSize,
                maximumVoxels,
                maximumDistanceFieldVoxels,
                maximumPropagatedDistance,
                obstaclePadding);
    }
}
