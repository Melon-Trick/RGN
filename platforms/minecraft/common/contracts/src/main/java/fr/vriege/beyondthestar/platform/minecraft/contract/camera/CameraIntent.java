package fr.vriege.beyondthestar.platform.minecraft.contract.camera;

import static fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraParameterValidation.requirePositive;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

public record CameraIntent(
        WorldVector lookDirection,
        float responseTimeSeconds,
        float maximumYawSpeedDegrees,
        float maximumPitchSpeedDegrees,
        boolean active) {
    public CameraIntent {
        Objects.requireNonNull(lookDirection, "lookDirection");
        requirePositive(responseTimeSeconds, "responseTimeSeconds");
        requirePositive(maximumYawSpeedDegrees, "maximumYawSpeedDegrees");
        requirePositive(maximumPitchSpeedDegrees, "maximumPitchSpeedDegrees");
    }

    /** Returns an inactive intent that immediately releases host camera ownership. */
    public static CameraIntent idle() {
        return new CameraIntent(WorldVector.ZERO, 1.0F, 1.0F, 1.0F, false);
    }
}
