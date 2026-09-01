package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.EasingCurve;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;
import java.util.Objects;

/** Fixed-duration segment follower using one normalized easing curve. */
public final class TimedEasingRotationStrategy extends StatefulRotationStrategy {
    private static final double TARGET_EPSILON = 1.0E-6;

    private final EasingCurve curve;
    private final double durationSeconds;
    private boolean initialized;
    private double segmentStart;
    private double segmentTarget;
    private double elapsedSeconds;

    public TimedEasingRotationStrategy(EasingCurve curve, double durationSeconds) {
        this.curve = Objects.requireNonNull(curve, "curve");
        if (!Double.isFinite(durationSeconds) || !(durationSeconds > 0.0)) {
            throw new IllegalArgumentException("durationSeconds must be positive");
        }
        this.durationSeconds = durationSeconds;
    }

    @Override
    public RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints) {
        if (!initialized || Math.abs(targetAngleDegrees - segmentTarget) > TARGET_EPSILON) {
            initialized = true;
            segmentStart = currentAngleDegrees;
            segmentTarget = targetAngleDegrees;
            elapsedSeconds = 0.0;
        }
        elapsedSeconds = Math.min(durationSeconds, elapsedSeconds + deltaSeconds);
        double progress = elapsedSeconds / durationSeconds;
        double desired = segmentStart + (segmentTarget - segmentStart) * curve.apply(progress);
        if (elapsedSeconds >= durationSeconds) {
            return settled(segmentTarget);
        }
        return towardDesired(currentAngleDegrees, desired, deltaSeconds, constraints);
    }

    @Override
    public void reset() {
        super.reset();
        initialized = false;
        segmentStart = 0.0;
        segmentTarget = 0.0;
        elapsedSeconds = 0.0;
    }
}
