package fr.vriege.beyondthestar.platform.minecraft.camera.config;

import fr.vriege.beyondthestar.platform.minecraft.camera.rotation.RotationSmoothingProfile;
import java.util.Objects;

public record CameraFollowConfig(
        float responseTimeSeconds,
        float maximumYawSpeedDegrees,
        float maximumPitchSpeedDegrees,
        float maximumYawAccelerationDegrees,
        float maximumPitchAccelerationDegrees,
        float maximumYawJerkDegrees,
        float maximumPitchJerkDegrees,
        RotationSmoothingProfile yawProfile,
        RotationSmoothingProfile pitchProfile) {
    public CameraFollowConfig {
        requirePositive(responseTimeSeconds, "responseTimeSeconds");
        requirePositive(maximumYawSpeedDegrees, "maximumYawSpeedDegrees");
        requirePositive(maximumPitchSpeedDegrees, "maximumPitchSpeedDegrees");
        requirePositive(maximumYawAccelerationDegrees, "maximumYawAccelerationDegrees");
        requirePositive(maximumPitchAccelerationDegrees, "maximumPitchAccelerationDegrees");
        requirePositive(maximumYawJerkDegrees, "maximumYawJerkDegrees");
        requirePositive(maximumPitchJerkDegrees, "maximumPitchJerkDegrees");
        Objects.requireNonNull(yawProfile, "yawProfile");
        Objects.requireNonNull(pitchProfile, "pitchProfile");
    }

    public CameraFollowConfig(float responseTimeSeconds, float maximumYawSpeedDegrees, float maximumPitchSpeedDegrees) {
        this(
                responseTimeSeconds,
                maximumYawSpeedDegrees,
                maximumPitchSpeedDegrees,
                720.0F,
                480.0F,
                6_000.0F,
                4_000.0F,
                RotationSmoothingProfile.jerkLimited(),
                RotationSmoothingProfile.criticallyDamped());
    }

    public static CameraFollowConfig defaults() {
        return new CameraFollowConfig(
                0.10F,
                540.0F,
                360.0F,
                3_000.0F,
                2_200.0F,
                30_000.0F,
                22_000.0F,
                RotationSmoothingProfile.criticallyDamped(),
                RotationSmoothingProfile.criticallyDamped());
    }

    public CameraFollowConfig withProfiles(
            RotationSmoothingProfile selectedYawProfile, RotationSmoothingProfile selectedPitchProfile) {
        return new CameraFollowConfig(
                responseTimeSeconds,
                maximumYawSpeedDegrees,
                maximumPitchSpeedDegrees,
                maximumYawAccelerationDegrees,
                maximumPitchAccelerationDegrees,
                maximumYawJerkDegrees,
                maximumPitchJerkDegrees,
                selectedYawProfile,
                selectedPitchProfile);
    }

    private static void requirePositive(float value, String name) {
        if (!Float.isFinite(value) || !(value > 0.0F)) {
            throw new IllegalArgumentException(name + " must be positive");
        }
    }
}
