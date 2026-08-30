package fr.vriege.beyondthestar.platform.minecraft.contract;

/** Smoothed absolute Minecraft view angles ready to apply after the movement tick. */
public record CameraActuation(float yawDegrees, float pitchDegrees, boolean active) {
    public CameraActuation {
        if (!Float.isFinite(yawDegrees) || !Float.isFinite(pitchDegrees)) {
            throw new IllegalArgumentException("camera angles must be finite");
        }
        if (pitchDegrees < -90.0F || pitchDegrees > 90.0F) {
            throw new IllegalArgumentException("pitch must be between -90 and 90 degrees");
        }
    }
}
