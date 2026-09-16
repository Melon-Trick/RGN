package fr.vriege.beyondthestar.geometry;

import java.util.Objects;

/** Native convex geometry for avoidance participants, in world units.
 * @param type active primitive
 * @param radius sphere or capsule radius
 * @param halfHeight capsule cylindrical half-height, excluding its hemispheres
 * @param halfExtents box half-dimensions along forward, right and up
 * @param forward box forward axis
 * @param up box or capsule up axis
 */
public record NavigationShape(Type type, float radius, float halfHeight, Vec3 halfExtents, Vec3 forward, Vec3 up) {
    /** Checks required geometry components; the native solver validates the active primitive. */
    public NavigationShape {
        Objects.requireNonNull(type);
        Objects.requireNonNull(halfExtents);
        Objects.requireNonNull(forward);
        Objects.requireNonNull(up);
    }
    /** Native collision primitive identifiers. */
    public enum Type {
        /** Isotropic sphere. */
        SPHERE(0),
        /** Capsule around an axis. */
        CAPSULE(1),
        /** Oriented rectangular box. */
        ORIENTED_BOX(2);
        private final int nativeValue;

        Type(int nativeValue) {
            this.nativeValue = nativeValue;
        }
        /** Returns the stable ABI identifier.
         * @return stable C ABI identifier */
        public int nativeValue() {
            return nativeValue;
        }
    }
    /** Creates sphere geometry.
     * @param radius sphere radius
     * @return spherical geometry
     */
    public static NavigationShape sphere(float radius) {
        return new NavigationShape(Type.SPHERE, radius, 0, Vec3.ZERO, Vec3.FORWARD, Vec3.UP);
    }
    /** Creates capsule geometry.
     * @param radius capsule radius
     * @param halfHeight cylindrical half-height, excluding hemispheres
     * @param axis capsule axis
     * @return capsule geometry
     */
    public static NavigationShape capsule(float radius, float halfHeight, Vec3 axis) {
        return new NavigationShape(Type.CAPSULE, radius, halfHeight, Vec3.ZERO, Vec3.FORWARD, axis);
    }
    /** Creates oriented box geometry.
     * @param halfExtents half-dimensions
     * @param forward forward axis
     * @param up up axis
     * @return oriented box geometry
     */
    public static NavigationShape orientedBox(Vec3 halfExtents, Vec3 forward, Vec3 up) {
        return new NavigationShape(Type.ORIENTED_BOX, 0, 0, halfExtents, forward, up);
    }
}
