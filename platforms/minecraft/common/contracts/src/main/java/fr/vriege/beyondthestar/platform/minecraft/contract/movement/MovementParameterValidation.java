package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

/** Shared numeric contracts for movement capabilities and physics. */
public final class MovementParameterValidation {
    private MovementParameterValidation() {}

    public static void requireNonnegative(double value, String name) {
        if (!Double.isFinite(value) || value < 0.0) {
            throw new IllegalArgumentException(name + " must be finite and nonnegative");
        }
    }

    public static void requirePositive(double value, String name) {
        if (!Double.isFinite(value) || value <= 0.0) {
            throw new IllegalArgumentException(name + " must be finite and positive");
        }
    }
}
