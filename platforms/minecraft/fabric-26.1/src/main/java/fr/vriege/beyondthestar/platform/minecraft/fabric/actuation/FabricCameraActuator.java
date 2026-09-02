package fr.vriege.beyondthestar.platform.minecraft.fabric.actuation;

import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import net.fabricmc.fabric.api.client.rendering.v1.level.LevelRenderEvents;
import net.minecraft.client.Minecraft;
import net.minecraft.client.player.LocalPlayer;

public final class FabricCameraActuator implements PlatformModule {
    private CameraActuation target;
    private float startYaw;
    private float startPitch;

    @Override
    public void install(EventRouter router) {
        router.subscribe(CameraActuationEvent.class, 0, (event, publisher) -> accept(event.actuation()));
        LevelRenderEvents.END_EXTRACTION.register(context -> {
            LocalPlayer player = Minecraft.getInstance().player;
            if (player != null) {
                apply(player, context.deltaTracker().getGameTimeDeltaPartialTick(false));
            }
        });
    }

    private void accept(CameraActuation command) {
        if (!command.active()) {
            target = null;
            return;
        }
        LocalPlayer player = Minecraft.getInstance().player;
        startYaw = player == null ? command.yawDegrees() : player.getYRot();
        startPitch = player == null ? command.pitchDegrees() : player.getXRot();
        target = command;
    }

    private void apply(LocalPlayer player, float tickDelta) {
        CameraActuation command = target;
        if (command == null || !command.active()) {
            return;
        }
        // Render interpolation only: logical smoothing belongs exclusively to SmoothCameraController.
        float factor = Math.clamp(tickDelta, 0.0F, 1.0F);
        player.setYRot(lerpAngle(startYaw, command.yawDegrees(), factor));
        player.setXRot(startPitch + (command.pitchDegrees() - startPitch) * factor);
    }

    private static float lerpAngle(float start, float end, float factor) {
        float difference = (end - start) % 360.0F;
        if (difference >= 180.0F) {
            difference -= 360.0F;
        } else if (difference < -180.0F) {
            difference += 360.0F;
        }
        return start + difference * factor;
    }
}
