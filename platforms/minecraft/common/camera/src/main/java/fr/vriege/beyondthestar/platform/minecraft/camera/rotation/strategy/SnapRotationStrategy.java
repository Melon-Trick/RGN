package fr.vriege.beyondthestar.platform.minecraft.camera.rotation.strategy;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationConstraints;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingStrategy;
import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationStep;

/** Immediate rotation used for explicit snaps and deterministic debugging. */
public final class SnapRotationStrategy implements RotationSmoothingStrategy {
    @Override
    public RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints) {
        return new RotationStep(targetAngleDegrees, 0.0, 0.0);
    }

    @Override
    public void reset() {}
}
