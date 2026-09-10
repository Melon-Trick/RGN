package fr.vriege.beyondthestar.platform.minecraft.contract.world;

/** Component validity shared by vector types, independent of their coordinate system. */
public final class VectorComponentValidation {
    private VectorComponentValidation() {}

    /** Accepts finite components, including signed zero, without changing their values. */
    public static void requireFinite(double x, double y, double z) {
        if (!Double.isFinite(x) || !Double.isFinite(y) || !Double.isFinite(z)) {
            throw new IllegalArgumentException("vector components must be finite");
        }
    }
}
