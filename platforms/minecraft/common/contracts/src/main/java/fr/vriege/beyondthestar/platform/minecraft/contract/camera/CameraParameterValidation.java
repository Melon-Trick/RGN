package fr.vriege.beyondthestar.platform.minecraft.contract.camera;

/** Shared domain checks for camera tuning parameters. */
public final class CameraParameterValidation {
    private CameraParameterValidation() {}

    /** Requires a finite, strictly positive value; float parameters widen exactly to double. */
    public static void requirePositive(double value, String name) {
        if (!Double.isFinite(value) || !(value > 0.0)) {
            throw new IllegalArgumentException(name + " must be positive");
        }
    }
}
