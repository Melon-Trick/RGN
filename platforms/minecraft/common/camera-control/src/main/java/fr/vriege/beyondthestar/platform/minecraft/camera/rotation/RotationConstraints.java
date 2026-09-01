package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

/**
 * Angular tuning shared by strategies. Speed applies to every bounded follower; acceleration and jerk are strict
 * limits for the jerk-limited follower and response parameters for the physical followers. Snap intentionally ignores
 * all limits.
 */
public record RotationConstraints(
        double responseTimeSeconds,
        double maximumSpeedDegrees,
        double maximumAccelerationDegrees,
        double maximumJerkDegrees) {
    public RotationConstraints {
        requirePositive(responseTimeSeconds, "responseTimeSeconds");
        requirePositive(maximumSpeedDegrees, "maximumSpeedDegrees");
        requirePositive(maximumAccelerationDegrees, "maximumAccelerationDegrees");
        requirePositive(maximumJerkDegrees, "maximumJerkDegrees");
    }

    private static void requirePositive(double value, String name) {
        if (!Double.isFinite(value) || !(value > 0.0)) {
            throw new IllegalArgumentException(name + " must be positive");
        }
    }
}
