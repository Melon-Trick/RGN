package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.geometry.Bounds3;
import java.util.Objects;

/** Semantic box. Zero identity is replaced when adding to a store.
 * @param id assigned identity
 * @param bounds provider-frame box
 * @param costMultiplier maximum-composed cost in [1,15]
 * @param usageFlags OR-composed application bits
 * @param enabled participates in queries */
public record ModifierVolume(long id, Bounds3 bounds, float costMultiplier, int usageFlags, boolean enabled) {
    /** Validates the native contract. */
    public ModifierVolume {
        Objects.requireNonNull(bounds, "bounds");
        if (!Float.isFinite(costMultiplier) || costMultiplier < 1 || costMultiplier > 15)
            throw new IllegalArgumentException("modifier cost must be in [1,15]");
    }
    /** Default enabled region.
     * @param bounds spatial bounds
     * @return region */
    public static ModifierVolume at(Bounds3 bounds) {
        return new ModifierVolume(0, bounds, 1, 0, true);
    }
    /** Assigns identity for an update.
     * @param value identity
     * @return region */
    public ModifierVolume id(long value) {
        return new ModifierVolume(value, bounds, costMultiplier, usageFlags, enabled);
    }
    /** Replaces the bounds.
     * @param value bounds
     * @return region */
    public ModifierVolume bounds(Bounds3 value) {
        return new ModifierVolume(id, value, costMultiplier, usageFlags, enabled);
    }
    /** Replaces traversal cost.
     * @param value multiplier
     * @return region */
    public ModifierVolume costMultiplier(float value) {
        return new ModifierVolume(id, bounds, value, usageFlags, enabled);
    }
    /** Replaces usage flags.
     * @param value bits
     * @return region */
    public ModifierVolume usageFlags(int value) {
        return new ModifierVolume(id, bounds, costMultiplier, value, enabled);
    }
    /** Enables or disables the region.
     * @param value enabled
     * @return region */
    public ModifierVolume enabled(boolean value) {
        return new ModifierVolume(id, bounds, costMultiplier, usageFlags, value);
    }
}
