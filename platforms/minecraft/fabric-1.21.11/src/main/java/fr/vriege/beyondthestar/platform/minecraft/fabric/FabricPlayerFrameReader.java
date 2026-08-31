package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import net.minecraft.client.player.LocalPlayer;
import net.minecraft.world.phys.Vec3;

final class FabricPlayerFrameReader {
    private static final float TICK_SECONDS = 1.0F / 20.0F;
    private static final double TICKS_PER_SECOND = 20.0;

    PlayerFrame read(long tick, LocalPlayer player) {
        Vec3 velocity = player.getDeltaMovement().scale(TICKS_PER_SECOND);
        return new PlayerFrame(
                tick,
                TICK_SECONDS,
                new WorldVector(player.getX(), player.getY(), player.getZ()),
                new WorldVector(velocity.x, velocity.y, velocity.z),
                player.getYRot(),
                player.getXRot(),
                player.onGround(),
                player.horizontalCollision,
                player.verticalCollision);
    }
}
