package fr.vriege.beyondthestar.platform.minecraft.camera.rotation;

/** One strategy output with observable angular kinematics. */
public record RotationStep(double angleDegrees, double velocityDegrees, double accelerationDegrees) {
    public RotationStep {
        if (!Double.isFinite(angleDegrees)
                || !Double.isFinite(velocityDegrees)
                || !Double.isFinite(accelerationDegrees)) {
            throw new IllegalArgumentException("rotation step values must be finite");
        }
    }
}
