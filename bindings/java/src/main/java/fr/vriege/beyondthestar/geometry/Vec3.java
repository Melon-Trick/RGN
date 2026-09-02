package fr.vriege.beyondthestar.geometry;

/**
 * An immutable three-dimensional vector in navigation-world units.
 *
 * <p>The type intentionally does not assume which axis is vertical and does not normalize direction
 * vectors automatically. Hosts should preserve one coordinate convention across imported geometry,
 * queries and movement states.</p>
 *
 * @param x first-axis component
 * @param y second-axis component
 * @param z third-axis component
 */
public record Vec3(float x, float y, float z) {
    /**
     * Validates that every component is finite before it can cross the native boundary.
     *
     * @throws IllegalArgumentException if a component is NaN or infinite
     */
    public Vec3 {
        if (!Float.isFinite(x) || !Float.isFinite(y) || !Float.isFinite(z)) {
            throw new IllegalArgumentException("vector components must be finite");
        }
    }

    /** Zero position or vector. */
    public static final Vec3 ZERO = new Vec3(0.0F, 0.0F, 0.0F);
    /** Default positive first-axis direction used by query/controller defaults. */
    public static final Vec3 FORWARD = new Vec3(1.0F, 0.0F, 0.0F);
    /** Default positive third-axis up direction used by movement-state defaults. */
    public static final Vec3 UP = new Vec3(0.0F, 0.0F, 1.0F);

    /**
     * Computes the squared magnitude.
     *
     * @return squared magnitude without an avoidable square root
     */
    public float lengthSquared() {
        return x * x + y * y + z * z;
    }
}
