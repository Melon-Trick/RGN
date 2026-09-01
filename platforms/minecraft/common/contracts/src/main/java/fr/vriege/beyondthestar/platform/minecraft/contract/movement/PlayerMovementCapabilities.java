package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

/** Runtime movement attributes supplied by the host for path compilation and execution. */
public record PlayerMovementCapabilities(
        double stepHeight, double jumpVelocity, double gravity, double movementSpeed, double safeFallDistance) {
    public PlayerMovementCapabilities {
        requireNonnegative(stepHeight, "stepHeight");
        requireNonnegative(jumpVelocity, "jumpVelocity");
        requirePositive(gravity, "gravity");
        requireNonnegative(movementSpeed, "movementSpeed");
        requireNonnegative(safeFallDistance, "safeFallDistance");
    }

    public static PlayerMovementCapabilities vanilla() {
        return new PlayerMovementCapabilities(0.6, 0.42, 0.08, 0.1, 3.0);
    }

    private static void requireNonnegative(double value, String name) {
        if (!Double.isFinite(value) || value < 0.0) {
            throw new IllegalArgumentException(name + " must be finite and nonnegative");
        }
    }

    private static void requirePositive(double value, String name) {
        if (!Double.isFinite(value) || value <= 0.0) {
            throw new IllegalArgumentException(name + " must be finite and positive");
        }
    }
}
