package fr.vriege.beyondthestar.platform.minecraft.navigation.config;

import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import java.util.List;

/** Maps the live Minecraft player envelope and physics onto native navigation profiles. */
public final class MinecraftNavigationProfile {
    private static final float COLLISION_SKIN = 0.1F;

    private MinecraftNavigationProfile() {}

    public static GroundNavigationConfig ground(PlayerFrame frame) {
        MovementPhysics physics = MovementPhysics.from(frame.movementCapabilities());
        float agentRadius = (float) frame.collisionEnvelope().radius() + COLLISION_SKIN;
        return new GroundNavigationConfig(
                0.25F,
                0.1F,
                50.0F,
                (float) frame.collisionEnvelope().height(),
                agentRadius,
                (float) physics.maximumStepHeight(),
                (float) physics.maximumJumpRise(),
                (float) physics.maximumJumpDistance(),
                (float) physics.maximumFallDistance(),
                12.0F,
                1.3F,
                4,
                12,
                6,
                6.0F,
                1.0F,
                1,
                4_000_000L,
                12_000_000L,
                8_192L,
                2_048L,
                8_192L);
    }

    public static AgentProfile agent(GroundNavigationConfig config) {
        return new AgentProfile(
                List.of(NavigationDomains.GROUND),
                List.of(),
                config.agentRadius(),
                config.agentHeight(),
                4.0F,
                12.0F,
                16.0F,
                96.0F,
                (float) (Math.PI * 2.0),
                false);
    }
}
