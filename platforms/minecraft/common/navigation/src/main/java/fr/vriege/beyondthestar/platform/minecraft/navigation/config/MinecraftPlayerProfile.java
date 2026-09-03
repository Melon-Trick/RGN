package fr.vriege.beyondthestar.platform.minecraft.navigation.config;

import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import java.util.List;

/** Physical profile calibrated for a standing, sprint-capable vanilla Minecraft player. */
public final class MinecraftPlayerProfile {
    private static final float PLAYER_RADIUS_BLOCKS = 0.3F;
    private static final float PLAYER_HEIGHT_BLOCKS = 1.8F;
    private static final float SPRINT_SPEED_BLOCKS_PER_SECOND = 5.612F;

    private MinecraftPlayerProfile() {}

    /** Returns limits used for native guidance while Minecraft remains the physics authority. */
    public static AgentProfile standard() {
        return new AgentProfile(
                List.of(),
                List.of(),
                PLAYER_RADIUS_BLOCKS,
                PLAYER_HEIGHT_BLOCKS,
                SPRINT_SPEED_BLOCKS_PER_SECOND,
                30.0F,
                40.0F,
                320.0F,
                (float) (Math.PI * 2.0),
                false);
    }

    /** Returns follower tolerances suited to discrete block-height transitions. */
    public static MovementControllerConfig controller(MinecraftNavigationSettings.Following settings) {
        return new MovementControllerConfig(
                settings.waypointTolerance(), settings.lookAheadDistance(), settings.slowdownDistance());
    }
}
