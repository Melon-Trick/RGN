package fr.vriege.beyondthestar.platform.minecraft.diagnostics.model;

import fr.vriege.beyondthestar.platform.minecraft.contract.capture.WorldGeometry;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** Immutable input needed to reproduce one Minecraft ground-navigation attempt offline. */
public record NavigationReplayCase(
        int schemaVersion,
        String sourceReportId,
        String profile,
        String observedOperation,
        String observedFailureType,
        WorldGeometry geometry,
        PlayerFrame playerFrame,
        WorldVector requestedTarget,
        double arrivalTolerance,
        MinecraftNavigationSettings settings) {
    public static final int MINIMUM_SCHEMA_VERSION = 1;
    public static final int CURRENT_SCHEMA_VERSION = 3;
    public static final String MINECRAFT_GROUND_PROFILE = "minecraft-ground-v1";

    public NavigationReplayCase {
        if (schemaVersion < MINIMUM_SCHEMA_VERSION || schemaVersion > CURRENT_SCHEMA_VERSION) {
            throw new IllegalArgumentException("unsupported replay-case schema version: " + schemaVersion);
        }
        sourceReportId = requireText(sourceReportId, "sourceReportId");
        profile = requireText(profile, "profile");
        observedOperation = requireText(observedOperation, "observedOperation");
        observedFailureType = requireText(observedFailureType, "observedFailureType");
        geometry = Objects.requireNonNull(geometry, "geometry");
        playerFrame = Objects.requireNonNull(playerFrame, "playerFrame");
        requestedTarget = Objects.requireNonNull(requestedTarget, "requestedTarget");
        settings = Objects.requireNonNull(settings, "settings");
        if (!Double.isFinite(arrivalTolerance) || arrivalTolerance < 0.0) {
            throw new IllegalArgumentException("arrivalTolerance must be finite and nonnegative");
        }
    }

    private static String requireText(String value, String name) {
        Objects.requireNonNull(value, name);
        if (value.isBlank()) {
            throw new IllegalArgumentException(name + " must not be blank");
        }
        return value;
    }
}
