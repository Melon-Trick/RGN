package fr.vriege.beyondthestar.platform.minecraft.world;

/** Vector in BeyondTheStars coordinates where the third axis is vertical. */
public record NavigationVector(double x, double y, double z) {
    public NavigationVector {
        if (!Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z)) {
            throw new IllegalArgumentException("vector components must be finite");
        }
    }
}
