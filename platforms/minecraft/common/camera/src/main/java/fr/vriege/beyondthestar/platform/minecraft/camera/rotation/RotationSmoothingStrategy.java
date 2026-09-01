package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

/** Stateful scalar angle follower. Instances are owned per rotational axis. */
public interface RotationSmoothingStrategy {
    RotationStep update(
            double currentAngleDegrees,
            double targetAngleDegrees,
            double deltaSeconds,
            RotationConstraints constraints);

    /** Clears velocity, acceleration and any in-progress timed segment. */
    void reset();
}
