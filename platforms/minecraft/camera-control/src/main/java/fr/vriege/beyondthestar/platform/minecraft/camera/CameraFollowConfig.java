package fr.vriege.beyondthestar.platform.minecraft.camera;

/** Tuning for the optional camera policy that follows active movement. */
public record CameraFollowConfig(
    float responseTimeSeconds,
    float maximumYawSpeedDegrees,
    float maximumPitchSpeedDegrees
) {
    public CameraFollowConfig {
        requirePositive(responseTimeSeconds, "responseTimeSeconds");
        requirePositive(maximumYawSpeedDegrees, "maximumYawSpeedDegrees");
        requirePositive(maximumPitchSpeedDegrees, "maximumPitchSpeedDegrees");
    }

    public static CameraFollowConfig defaults() {
        return new CameraFollowConfig(0.28F, 240.0F, 160.0F);
    }

    private static void requirePositive(float value, String name) {
        if (!Float.isFinite(value) || !(value > 0.0F)) {
            throw new IllegalArgumentException(name + " must be positive");
        }
    }
}
