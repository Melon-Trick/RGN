package fr.vriege.beyondthestar.platform.minecraft.camera.config;

import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.MovementCameraSupportEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import java.util.Objects;

public final class MovementCameraPolicy {
    private final CameraFollowConfig config;

    public MovementCameraPolicy(CameraFollowConfig config) {
        this.config = Objects.requireNonNull(config, "config");
    }

    public void install(EventRouter router) {
        router.subscribe(MovementCameraSupportEvent.class, -10, (event, publisher) -> {
            if (!event.active()) {
                publisher.publish(new CameraIntentEvent(event.sequence(), CameraIntent.idle()));
                return;
            }
            publisher.publish(new CameraIntentEvent(
                    event.sequence(),
                    new CameraIntent(
                            event.lookDirection(),
                            config.responseTimeSeconds(),
                            config.maximumYawSpeedDegrees(),
                            config.maximumPitchSpeedDegrees(),
                            true)));
        });
    }
}
