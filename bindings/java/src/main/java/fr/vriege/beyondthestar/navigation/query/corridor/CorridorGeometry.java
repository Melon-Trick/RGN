package fr.vriege.beyondthestar.navigation.query.corridor;

/** Geometry semantics shared by all corridor providers. */
public enum CorridorGeometry {
    /** Triangles supporting motion on a surface. */
    SURFACE,
    /** Closed cells bounding navigable space; faces are not walkable surfaces. */
    VOLUME;

    /**
     * Decodes the stable native geometry discriminator.
     * @param value native value
     * @return geometry semantics
     */
    public static CorridorGeometry fromNative(int value) {
        return switch (value) {
            case 0 -> SURFACE;
            case 1 -> VOLUME;
            default -> throw new IllegalArgumentException("unknown corridor geometry: " + value);
        };
    }
}
