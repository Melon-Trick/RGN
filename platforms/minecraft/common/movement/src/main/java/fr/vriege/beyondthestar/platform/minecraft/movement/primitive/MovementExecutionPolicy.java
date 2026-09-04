package fr.vriege.beyondthestar.platform.minecraft.movement.primitive;

/** Tunable trajectory-following policy, independent from Minecraft's physical limits. */
public record MovementExecutionPolicy(
        double segmentAdvanceFraction,
        double projectionLookAheadDistance,
        double continuousLookAheadDistance,
        double corridorValidationSpacing,
        double corridorSafetyMargin) {
    public MovementExecutionPolicy {
        requireFraction(segmentAdvanceFraction, "segmentAdvanceFraction");
        requirePositive(projectionLookAheadDistance, "projectionLookAheadDistance");
        requirePositive(continuousLookAheadDistance, "continuousLookAheadDistance");
        requirePositive(corridorValidationSpacing, "corridorValidationSpacing");
        requireNonnegative(corridorSafetyMargin, "corridorSafetyMargin");
    }

    /** Balanced defaults for a vanilla player controlled at client-tick frequency. */
    public static MovementExecutionPolicy defaults() {
        return new MovementExecutionPolicy(0.8, 2.0, 1.25, 0.1, 0.1);
    }

    private static void requireFraction(double value, String name) {
        if (!Double.isFinite(value) || value <= 0.0 || value >= 1.0) {
            throw new IllegalArgumentException(name + " must be between zero and one");
        }
    }

    private static void requirePositive(double value, String name) {
        if (!Double.isFinite(value) || value <= 0.0) {
            throw new IllegalArgumentException(name + " must be finite and positive");
        }
    }

    private static void requireNonnegative(double value, String name) {
        if (!Double.isFinite(value) || value < 0.0) {
            throw new IllegalArgumentException(name + " must be finite and nonnegative");
        }
    }
}
