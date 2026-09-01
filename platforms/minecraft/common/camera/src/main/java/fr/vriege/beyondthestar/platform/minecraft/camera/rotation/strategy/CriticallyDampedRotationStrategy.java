package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;

/** Stable second-order target follower with the fastest non-overshooting damping ratio. */
public final class CriticallyDampedRotationStrategy extends StatefulRotationStrategy {
    @Override
    public RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints) {
        double smoothTime = Math.max(1.0E-4, constraints.responseTimeSeconds());
        double omega = 2.0 / smoothTime;
        double scaledTime = omega * deltaSeconds;
        double decay = 1.0
                / (1.0 + scaledTime + 0.48 * scaledTime * scaledTime + 0.235 * scaledTime * scaledTime * scaledTime);
        double change = currentAngleDegrees - targetAngleDegrees;
        double maximumChange = constraints.maximumSpeedDegrees() * smoothTime;
        change = Math.clamp(change, -maximumChange, maximumChange);
        double adjustedTarget = currentAngleDegrees - change;
        double temporary = (velocity + omega * change) * deltaSeconds;
        double nextVelocity = (velocity - omega * temporary) * decay;
        double desired = adjustedTarget + (change + temporary) * decay;
        double previousVelocity = velocity;
        double maximumFrameChange = constraints.maximumSpeedDegrees() * deltaSeconds;
        double actualChange = Math.clamp(desired - currentAngleDegrees, -maximumFrameChange, maximumFrameChange);
        velocity = Math.clamp(nextVelocity, -constraints.maximumSpeedDegrees(), constraints.maximumSpeedDegrees());
        acceleration = (velocity - previousVelocity) / deltaSeconds;
        return new RotationStep(currentAngleDegrees + actualChange, velocity, acceleration);
    }
}
