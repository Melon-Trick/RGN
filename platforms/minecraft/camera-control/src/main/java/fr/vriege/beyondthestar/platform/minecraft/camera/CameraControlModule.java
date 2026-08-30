package fr.vriege.beyondthestar.platform.minecraft.camera;

import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.event.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.CameraIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;
import java.util.Objects;

/** Installs optional movement-follow policy and the bounded smooth camera actuator. */
public final class CameraControlModule implements PlatformModule {
    private final MovementCameraPolicy followPolicy;
    private final SmoothCameraController controller = new SmoothCameraController();
    private PlayerFrame latestFrame;

    public CameraControlModule(CameraFollowConfig config) {
        followPolicy = new MovementCameraPolicy(Objects.requireNonNull(config, "config"));
    }

    @Override
    public void install(EventRouter router) {
        followPolicy.install(router);
        router.subscribe(PlayerFrameEvent.class, 100,
            (event, publisher) -> latestFrame = event.frame());
        router.subscribe(CameraIntentEvent.class, 0, (event, publisher) -> {
            if (latestFrame == null) {
                return;
            }
            publisher.publish(new CameraActuationEvent(
                event.sequence(), controller.update(event.intent(), latestFrame)));
        });
    }
}
