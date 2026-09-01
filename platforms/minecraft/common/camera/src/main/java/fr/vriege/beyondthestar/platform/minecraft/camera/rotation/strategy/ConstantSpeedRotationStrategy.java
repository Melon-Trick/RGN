package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;

/** Predictable rate-limited rotation without easing. */
public final class ConstantSpeedRotationStrategy extends StatefulRotationStrategy {
    @Override
    public RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints) {
        double difference = targetAngleDegrees - currentAngleDegrees;
        double maximumChange = constraints.maximumSpeedDegrees() * deltaSeconds;
        if (Math.abs(difference) <= maximumChange) {
            return settled(targetAngleDegrees);
        }
        return towardDesired(
                currentAngleDegrees,
                currentAngleDegrees + Math.copySign(maximumChange, difference),
                deltaSeconds,
                constraints);
    }
}
