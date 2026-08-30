package fr.vriege.beyondthestar.platform.minecraft.contract;

import java.util.Objects;

/** Optional view request kept separate from locomotion and expressed as a world-space direction. */
public record CameraIntent(
    WorldVector lookDirection,
    float responseTimeSeconds,
    float maximumYawSpeedDegrees,
    float maximumPitchSpeedDegrees,
    boolean active
) {
    public CameraIntent {
        Objects.requireNonNull(lookDirection, "lookDirection");
        requirePositive(responseTimeSeconds, "responseTimeSeconds");
        requirePositive(maximumYawSpeedDegrees, "maximumYawSpeedDegrees");
        requirePositive(maximumPitchSpeedDegrees, "maximumPitchSpeedDegrees");
    }

    private static void requirePositive(float value, String name) {
        if (!Float.isFinite(value) || !(value > 0.0F)) {
            throw new IllegalArgumentException(name + " must be positive");
        }
    }
}
