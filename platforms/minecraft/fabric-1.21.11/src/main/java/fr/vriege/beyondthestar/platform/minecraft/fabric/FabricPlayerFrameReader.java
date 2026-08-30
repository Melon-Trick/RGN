package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import net.minecraft.client.player.LocalPlayer;
import net.minecraft.world.phys.Vec3;

/** Captures one coherent player observation at the start of a client simulation tick. */
final class FabricPlayerFrameReader {
    private static final float TICK_SECONDS = 1.0F / 20.0F;

    PlayerFrame read(long tick, LocalPlayer player) {
        Vec3 velocity = player.getDeltaMovement();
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
