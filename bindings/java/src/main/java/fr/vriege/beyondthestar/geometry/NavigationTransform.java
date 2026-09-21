package fr.vriege.beyondthestar.geometry;

import java.util.Objects;

/** Rigid placement; the native consumer checks orthonormal axes, without scale or shear.
 * @param translation world origin
 * @param forward local forward in world coordinates
 * @param up local up in world coordinates */
public record NavigationTransform(Vec3 translation, Vec3 forward, Vec3 up) {
    /** Requires all three vectors. */
    public NavigationTransform {
        Objects.requireNonNull(translation);
        Objects.requireNonNull(forward);
        Objects.requireNonNull(up);
    }
    /** Creates axis-aligned placement.
     * @param translation origin
     * @return transform */
    public static NavigationTransform at(Vec3 translation) {
        return new NavigationTransform(translation, Vec3.FORWARD, Vec3.UP);
    }
    /** Replaces translation.
     * @param value origin
     * @return transform */
    public NavigationTransform translation(Vec3 value) {
        return new NavigationTransform(value, forward, up);
    }
    /** Replaces forward direction.
     * @param value axis
     * @return transform */
    public NavigationTransform forward(Vec3 value) {
        return new NavigationTransform(translation, value, up);
    }
    /** Replaces up direction.
     * @param value axis
     * @return transform */
    public NavigationTransform up(Vec3 value) {
        return new NavigationTransform(translation, forward, value);
    }
}
