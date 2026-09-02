package fr.vriege.beyondthestar.platform.minecraft.fabric.actuation;

import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
import net.minecraft.client.player.LocalPlayer;

public final class FabricCameraActuator implements PlatformModule {
    private CameraActuation pending;
    private float appliedYaw;
    private float appliedPitch;
    private boolean hasAppliedRotation;

    @Override
    public void install(EventRouter router) {
        router.subscribe(CameraActuationEvent.class, 0, (event, publisher) -> accept(event.actuation()));
        ClientTickEvents.END_CLIENT_TICK.register(client -> applyPending(client.player));
    }

    private void accept(CameraActuation command) {
        if (!command.active()) {
            pending = null;
            hasAppliedRotation = false;
            return;
        }
        pending = command;
    }

    private void applyPending(LocalPlayer player) {
        CameraActuation command = pending;
        pending = null;
        if (player == null || command == null || !command.active()) {
            return;
        }
        float previousYaw = hasAppliedRotation ? appliedYaw : player.getYRot();
        float previousPitch = hasAppliedRotation ? appliedPitch : player.getXRot();
        player.yRotO = previousYaw;
        player.xRotO = previousPitch;
        appliedYaw = command.yawDegrees();
        appliedPitch = command.pitchDegrees();
        player.setYRot(appliedYaw);
        player.setXRot(appliedPitch);
        hasAppliedRotation = true;
    }
}
