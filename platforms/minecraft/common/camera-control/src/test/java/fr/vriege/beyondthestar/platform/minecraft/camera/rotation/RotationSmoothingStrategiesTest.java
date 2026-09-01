package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.Test;

final class RotationSmoothingStrategiesTest {
    private static final RotationConstraints GENEROUS_LIMITS =
            new RotationConstraints(0.28, 1_000.0, 10_000.0, 100_000.0);

    @Test
    void everyStrategyProducesFiniteProgressAndConverges() {
        for (RotationSmoothingMode mode : RotationSmoothingMode.values()) {
            RotationSmoothingStrategy strategy =
                    RotationSmoothingStrategies.create(RotationSmoothingProfile.forMode(mode));
            double angle = 0.0;
            boolean progressed = false;
            for (int tick = 0; tick < 600; tick++) {
                RotationStep step = strategy.update(angle, 90.0, 1.0 / 120.0, GENEROUS_LIMITS);
                progressed |= Math.abs(step.angleDegrees()) > 1.0E-6;
                angle = step.angleDegrees();
                assertTrue(Double.isFinite(angle), mode.name());
            }
            assertTrue(progressed, mode.name());
            double convergenceTolerance =
                    switch (mode) {
                        case DAMPED_SPRING -> 1.0E-3;
                        case EXPONENTIAL -> 2.0E-6;
                        case JERK_LIMITED -> 1.0E-4;
                        default -> 1.0E-6;
                    };
            assertEquals(90.0, angle, convergenceTolerance, mode.name());
        }
    }

    @Test
    void exponentialFollowerIsFrameRateIndependent() {
        double coarse = simulate(RotationSmoothingProfile.exponential(), 1.0 / 20.0, 20);
        double fine = simulate(RotationSmoothingProfile.exponential(), 1.0 / 120.0, 120);
        assertEquals(coarse, fine, 1.0E-9);
    }

    @Test
    void everyTimedEasingCurveCompletesItsSegmentExactly() {
        for (EasingCurve curve : EasingCurve.values()) {
            double angle = simulate(RotationSmoothingProfile.timed(curve, 0.4), 1.0 / 120.0, 48);
            assertEquals(90.0, angle, 1.0E-9, curve.name());
        }
    }

    @Test
    void statefulFollowersRemainFiniteWhileTheTargetMovesAndThenSettle() {
        RotationSmoothingMode[] modes = {
            RotationSmoothingMode.EXPONENTIAL,
            RotationSmoothingMode.CRITICALLY_DAMPED,
            RotationSmoothingMode.DAMPED_SPRING,
            RotationSmoothingMode.JERK_LIMITED
        };
        for (RotationSmoothingMode mode : modes) {
            RotationSmoothingStrategy strategy =
                    RotationSmoothingStrategies.create(RotationSmoothingProfile.forMode(mode));
            double angle = 0.0;
            for (int tick = 0; tick < 240; tick++) {
                double movingTarget = 70.0 * Math.sin(tick / 35.0);
                angle = strategy.update(angle, movingTarget, 1.0 / 120.0, GENEROUS_LIMITS)
                        .angleDegrees();
                assertTrue(Double.isFinite(angle), mode.name());
            }
            for (int tick = 0; tick < 1_200; tick++) {
                angle = strategy.update(angle, -35.0, 1.0 / 120.0, GENEROUS_LIMITS)
                        .angleDegrees();
            }
            assertEquals(-35.0, angle, 1.0E-3, mode.name());
        }
    }

    @Test
    void substeppedPhysicalFollowersAreStableAcrossFrameRates() {
        RotationSmoothingProfile[] profiles = {
            RotationSmoothingProfile.spring(4.0, 0.72), RotationSmoothingProfile.jerkLimited()
        };
        for (RotationSmoothingProfile profile : profiles) {
            double coarse = simulate(profile, 1.0 / 20.0, 20);
            double fine = simulate(profile, 1.0 / 120.0, 120);
            assertEquals(fine, coarse, 1.0E-9, profile.mode().name());
        }
    }

    @Test
    void jerkLimitedFollowerHonorsEveryKinematicBound() {
        RotationConstraints limits = new RotationConstraints(0.25, 120.0, 240.0, 720.0);
        RotationSmoothingStrategy strategy = RotationSmoothingStrategies.create(RotationSmoothingProfile.jerkLimited());
        double angle = 0.0;
        double previousVelocity = 0.0;
        double previousAcceleration = 0.0;
        double delta = 1.0 / 120.0;
        for (int tick = 0; tick < 1_200; tick++) {
            RotationStep step = strategy.update(angle, 170.0, delta, limits);
            assertTrue(Math.abs(step.velocityDegrees()) <= limits.maximumSpeedDegrees() + 1.0E-9);
            assertTrue(Math.abs(step.accelerationDegrees()) <= limits.maximumAccelerationDegrees() + 1.0E-9);
            assertEquals(
                    (step.velocityDegrees() - previousVelocity) / delta,
                    step.accelerationDegrees(),
                    1.0E-8,
                    "reported acceleration must match velocity");
            assertTrue(Math.abs(step.accelerationDegrees() - previousAcceleration)
                    <= limits.maximumJerkDegrees() * delta + 1.0E-9);
            angle = step.angleDegrees();
            previousVelocity = step.velocityDegrees();
            previousAcceleration = step.accelerationDegrees();
        }
        assertEquals(170.0, angle, 1.0E-6);
    }

    @Test
    void resetRemovesMomentumBeforeFollowingTheOppositeTarget() {
        RotationSmoothingStrategy strategy =
                RotationSmoothingStrategies.create(RotationSmoothingProfile.spring(3.0, 0.6));
        double angle = strategy.update(0.0, 90.0, 0.05, GENEROUS_LIMITS).angleDegrees();
        strategy.reset();
        RotationStep reversed = strategy.update(angle, -90.0, 0.05, GENEROUS_LIMITS);
        assertTrue(reversed.angleDegrees() < angle);
    }

    private static double simulate(RotationSmoothingProfile profile, double delta, int steps) {
        RotationSmoothingStrategy strategy = RotationSmoothingStrategies.create(profile);
        RotationConstraints limits = new RotationConstraints(0.28, 10_000.0, 100_000.0, 1_000_000.0);
        double angle = 0.0;
        for (int step = 0; step < steps; step++) {
            angle = strategy.update(angle, 90.0, delta, limits).angleDegrees();
        }
        return angle;
    }
}
