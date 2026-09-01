package fr.vriege.beyondthestar.geometry;

import java.util.Objects;

/**
 * An immutable axis-aligned three-dimensional bounding box.
 *
 * @param min inclusive lower world-space corner
 * @param max upper world-space corner; every component must be greater than {@code min}
 */
public record Bounds3(Vec3 min, Vec3 max) {
    /**
     * Validates non-null corners and strictly positive extent on every axis.
     *
     * @throws NullPointerException if a corner is null
     * @throws IllegalArgumentException if any extent is zero or negative
     */
    public Bounds3 {
        Objects.requireNonNull(min, "min");
        Objects.requireNonNull(max, "max");
        if (min.x() >= max.x() || min.y() >= max.y() || min.z() >= max.z()) {
            throw new IllegalArgumentException("bounds must have a positive extent on every axis");
        }
    }
}
