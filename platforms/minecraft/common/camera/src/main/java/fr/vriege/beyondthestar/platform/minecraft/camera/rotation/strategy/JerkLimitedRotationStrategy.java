package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;

/** Human-like target follower with explicit speed, acceleration and jerk bounds. */
public final class JerkLimitedRotationStrategy extends StatefulRotationStrategy {
    private static final double MAXIMUM_SUBSTEP_SECONDS = 1.0 / 120.0;

    @Override
    public RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints) {
        if (canSettle(currentAngleDegrees, targetAngleDegrees)) {
            return settled(targetAngleDegrees);
        }
        int subdivisions = Math.max(1, (int) Math.ceil(deltaSeconds / MAXIMUM_SUBSTEP_SECONDS));
        double stepSeconds = deltaSeconds / subdivisions;
        double angle = currentAngleDegrees;
        double omega = 1.0 / constraints.responseTimeSeconds();
        for (int step = 0; step < subdivisions; step++) {
            double error = targetAngleDegrees - angle;
            double requestedJerk =
                    omega * omega * omega * error - 3.0 * omega * omega * velocity - 3.0 * omega * acceleration;
            double maximumJerk = constraints.maximumJerkDegrees();
            double outwardVelocity = Math.copySign(velocity, acceleration);
            double accelerationStoppingSpeed = acceleration * acceleration / (2.0 * maximumJerk);
            double integrationGuardSpeed = constraints.maximumAccelerationDegrees() * stepSeconds;
            if (acceleration != 0.0
                    && outwardVelocity + accelerationStoppingSpeed
                            >= constraints.maximumSpeedDegrees() - integrationGuardSpeed) {
                requestedJerk = -Math.copySign(maximumJerk, acceleration);
            }
            double jerk = Math.clamp(requestedJerk, -maximumJerk, maximumJerk);
            acceleration = Math.clamp(
                    acceleration + jerk * stepSeconds,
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

    private boolean canSettle(double currentAngleDegrees, double targetAngleDegrees) {
        return Math.abs(targetAngleDegrees - currentAngleDegrees) <= 1.0E-4
                && Math.abs(velocity) <= 1.0E-12
                && Math.abs(acceleration) <= 1.0E-12;
    }
}
