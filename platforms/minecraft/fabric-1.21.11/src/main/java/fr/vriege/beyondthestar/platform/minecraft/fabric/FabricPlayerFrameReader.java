package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerCollisionEnvelope;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import net.minecraft.client.player.LocalPlayer;
import net.minecraft.world.entity.Pose;
import net.minecraft.world.entity.ai.attributes.Attributes;
import net.minecraft.world.phys.Vec3;

final class FabricPlayerFrameReader {
    private static final float TICK_SECONDS = 1.0F / 20.0F;
    private static final double TICKS_PER_SECOND = 20.0;

    PlayerFrame read(long tick, LocalPlayer player) {
        Vec3 velocity = player.getDeltaMovement().scale(TICKS_PER_SECOND);
        var dimensions = player.getDimensions(Pose.STANDING);
        return new PlayerFrame(
                tick,
                TICK_SECONDS,
                new WorldVector(player.getX(), player.getY(), player.getZ()),
                new WorldVector(velocity.x, velocity.y, velocity.z),
                player.getYRot(),
                player.getXRot(),
                player.onGround(),
                player.horizontalCollision,
                player.verticalCollision,
                new PlayerMovementCapabilities(
                        player.getAttributeValue(Attributes.STEP_HEIGHT),
                        player.getAttributeValue(Attributes.JUMP_STRENGTH),
                        player.getAttributeValue(Attributes.GRAVITY),
                        player.getAttributeValue(Attributes.MOVEMENT_SPEED),
                        player.getAttributeValue(Attributes.SAFE_FALL_DISTANCE)),
                new PlayerCollisionEnvelope(dimensions.width() * 0.5, dimensions.height()));
    }
}
