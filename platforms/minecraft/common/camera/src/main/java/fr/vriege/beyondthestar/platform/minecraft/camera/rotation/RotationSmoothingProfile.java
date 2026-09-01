package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

import java.util.Objects;

/** Immutable algorithm selection and parameters independent from physical angular limits. */
public record RotationSmoothingProfile(
        RotationSmoothingMode mode,
        EasingCurve easingCurve,
        double durationSeconds,
        double naturalFrequencyHertz,
        double dampingRatio) {
    public RotationSmoothingProfile {
        Objects.requireNonNull(mode, "mode");
        Objects.requireNonNull(easingCurve, "easingCurve");
        requirePositive(durationSeconds, "durationSeconds");
        requirePositive(naturalFrequencyHertz, "naturalFrequencyHertz");
        requireNonNegative(dampingRatio, "dampingRatio");
    }

    public static RotationSmoothingProfile forMode(RotationSmoothingMode mode) {
        Objects.requireNonNull(mode, "mode");
        return switch (mode) {
            case SNAP -> snap();
            case CONSTANT_SPEED -> constantSpeed();
            case EXPONENTIAL -> exponential();
            case TIMED_EASING -> timed(EasingCurve.SINE_IN_OUT, 0.35);
            case CRITICALLY_DAMPED -> criticallyDamped();
            case DAMPED_SPRING -> spring(4.0, 0.72);
            case JERK_LIMITED -> jerkLimited();
        };
    }

    public static RotationSmoothingProfile snap() {
        return standard(RotationSmoothingMode.SNAP);
    }

    public static RotationSmoothingProfile constantSpeed() {
        return standard(RotationSmoothingMode.CONSTANT_SPEED);
    }

    public static RotationSmoothingProfile exponential() {
        return standard(RotationSmoothingMode.EXPONENTIAL);
    }

    public static RotationSmoothingProfile criticallyDamped() {
        return standard(RotationSmoothingMode.CRITICALLY_DAMPED);
    }

    public static RotationSmoothingProfile jerkLimited() {
        return standard(RotationSmoothingMode.JERK_LIMITED);
    }

    public static RotationSmoothingProfile timed(EasingCurve curve, double durationSeconds) {
        return new RotationSmoothingProfile(RotationSmoothingMode.TIMED_EASING, curve, durationSeconds, 4.0, 1.0);
    }

    public static RotationSmoothingProfile spring(double naturalFrequencyHertz, double dampingRatio) {
        return new RotationSmoothingProfile(
                RotationSmoothingMode.DAMPED_SPRING,
                EasingCurve.SINE_IN_OUT,
                0.35,
                naturalFrequencyHertz,
                dampingRatio);
    }

    private static RotationSmoothingProfile standard(RotationSmoothingMode mode) {
        return new RotationSmoothingProfile(mode, EasingCurve.SINE_IN_OUT, 0.35, 4.0, 1.0);
    }

    private static void requirePositive(double value, String name) {
        if (!Double.isFinite(value) || !(value > 0.0)) {
            throw new IllegalArgumentException(name + " must be positive");
        }
    }

    private static void requireNonNegative(double value, String name) {
        if (!Double.isFinite(value) || value < 0.0) {
            throw new IllegalArgumentException(name + " must be non-negative");
        }
    }
}
