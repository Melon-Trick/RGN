package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.event.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import net.minecraft.client.player.LocalPlayer;

final class FabricCameraActuator implements PlatformModule {
    private CameraActuation latest;

    @Override
    public void install(EventRouter router) {
        router.subscribe(CameraActuationEvent.class, 0,
            (event, publisher) -> latest = event.actuation());
    }

    void apply(LocalPlayer player) {
        CameraActuation command = latest;
        if (command == null || !command.active()) {
            return;
        }
        player.setYRot(command.yawDegrees());
        player.setXRot(command.pitchDegrees());
    }
}
