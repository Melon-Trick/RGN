package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;

/** Configurable physical spring follower with stable bounded integration. */
public final class DampedSpringRotationStrategy extends StatefulRotationStrategy {
    private static final double MAXIMUM_SUBSTEP_SECONDS = 1.0 / 120.0;

    private final double naturalFrequencyHertz;
    private final double dampingRatio;

    public DampedSpringRotationStrategy(double naturalFrequencyHertz, double dampingRatio) {
        if (!Double.isFinite(naturalFrequencyHertz) || !(naturalFrequencyHertz > 0.0)) {
            throw new IllegalArgumentException("naturalFrequencyHertz must be positive");
        }
        if (!Double.isFinite(dampingRatio) || dampingRatio < 0.0) {
            throw new IllegalArgumentException("dampingRatio must be non-negative");
        }
        this.naturalFrequencyHertz = naturalFrequencyHertz;
        this.dampingRatio = dampingRatio;
    }

    @Override
    public RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints) {
        int subdivisions = Math.max(1, (int) Math.ceil(deltaSeconds / MAXIMUM_SUBSTEP_SECONDS));
        double stepSeconds = deltaSeconds / subdivisions;
        double angle = currentAngleDegrees;
        double omega = 2.0 * Math.PI * naturalFrequencyHertz;
        for (int step = 0; step < subdivisions; step++) {
            double requestedAcceleration =
                    omega * omega * (targetAngleDegrees - angle) - 2.0 * dampingRatio * omega * velocity;
            acceleration = Math.clamp(
                    requestedAcceleration,
                    -constraints.maximumAccelerationDegrees(),
                    constraints.maximumAccelerationDegrees());
            velocity = Math.clamp(
                    velocity + acceleration * stepSeconds,
                    -constraints.maximumSpeedDegrees(),
                    constraints.maximumSpeedDegrees());
            angle += velocity * stepSeconds;
        }
        return fromKinematics(angle, velocity, acceleration);
    }
}
