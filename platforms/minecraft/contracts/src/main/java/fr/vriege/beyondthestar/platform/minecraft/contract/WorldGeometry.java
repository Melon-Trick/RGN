package fr.vriege.beyondthestar.platform.minecraft.contract;

import java.util.Objects;

public final class WorldGeometry {
    private final WorldVector minimum;
    private final WorldVector maximum;
    private final float[] triangles;

    public WorldGeometry(WorldVector minimum, WorldVector maximum, float[] triangles) {
        this.minimum = Objects.requireNonNull(minimum, "minimum");
        this.maximum = Objects.requireNonNull(maximum, "maximum");
        Objects.requireNonNull(triangles, "triangles");
        if (triangles.length == 0 || triangles.length % 9 != 0) {
            throw new IllegalArgumentException("geometry must contain complete triangles");
        }
        this.triangles = triangles.clone();
    }

    public WorldVector minimum() { return minimum; }
    public WorldVector maximum() { return maximum; }
    public int triangleCount() { return triangles.length / 9; }
    public float[] triangles() { return triangles.clone(); }
}
