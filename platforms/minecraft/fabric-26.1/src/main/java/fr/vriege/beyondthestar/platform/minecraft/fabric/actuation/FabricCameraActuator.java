package fr.vriege.beyondthestar.platform.minecraft.fabric.actuation;

import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
import net.minecraft.client.player.LocalPlayer;

public final class FabricCameraActuator implements PlatformModule {
    private CameraActuation pending;

    @Override
    public void install(EventRouter router) {
        router.subscribe(CameraActuationEvent.class, 0, (event, publisher) -> accept(event.actuation()));
        ClientTickEvents.END_CLIENT_TICK.register(client -> applyPending(client.player));
    }

    private void accept(CameraActuation command) {
        if (!command.active()) {
            pending = null;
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
        player.yRotO = player.getYRot();
        player.xRotO = player.getXRot();
        player.setYRot(command.yawDegrees());
        player.setXRot(command.pitchDegrees());
    }
}
