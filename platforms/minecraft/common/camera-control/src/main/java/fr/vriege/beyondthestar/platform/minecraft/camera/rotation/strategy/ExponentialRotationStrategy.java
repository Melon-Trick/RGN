package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;

/** Frame-rate-independent ease-out follower for continuously moving targets. */
public final class ExponentialRotationStrategy extends StatefulRotationStrategy {
    @Override
    public RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints) {
        double alpha = 1.0 - Math.exp(-deltaSeconds / constraints.responseTimeSeconds());
        double desired = currentAngleDegrees + (targetAngleDegrees - currentAngleDegrees) * alpha;
        return towardDesired(currentAngleDegrees, desired, deltaSeconds, constraints);
    }
}
