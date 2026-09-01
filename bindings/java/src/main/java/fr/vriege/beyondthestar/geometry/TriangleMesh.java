package fr.vriege.beyondthestar.geometry;

import java.util.Arrays;

/**
 * Immutable packed triangle geometry accepted by navigation-mesh builders.
 *
 * <p>Each triangle occupies nine consecutive floats in {@code ax, ay, az, bx, by, bz, cx, cy,
 * cz} order. Packed storage avoids millions of short-lived vertex and triangle objects when a
 * host streams collision geometry from a game engine. The constructor defensively copies the
 * supplied array, and {@link #coordinates()} returns another copy.</p>
 *
 * @param coordinates packed finite triangle coordinates
 */
public record TriangleMesh(float[] coordinates) {
    /** Validates and defensively copies packed triangle data. */
    public TriangleMesh {
        if (coordinates == null) {
            throw new NullPointerException("coordinates");
        }
        if (coordinates.length % 9 != 0) {
            throw new IllegalArgumentException("triangle coordinates must be a multiple of nine");
        }
        coordinates = coordinates.clone();
        for (float coordinate : coordinates) {
            if (!Float.isFinite(coordinate)) {
                throw new IllegalArgumentException("triangle coordinates must be finite");
            }
        }
    }

    /**
     * Returns a defensive copy of the packed coordinate array.
     *
     * @return packed triangle coordinates owned by the caller
     */
    @Override
    public float[] coordinates() {
        return coordinates.clone();
    }

    /**
     * Returns the number of complete triangles.
     *
     * @return {@code coordinates().length / 9}
     */
    public int triangleCount() {
        return coordinates.length / 9;
    }

    float[] trustedCoordinates() {
        return coordinates;
    }

    @Override
    public boolean equals(Object other) {
        return other instanceof TriangleMesh mesh && Arrays.equals(coordinates, mesh.coordinates);
    }

    @Override
    public int hashCode() {
        return Arrays.hashCode(coordinates);
    }
}
