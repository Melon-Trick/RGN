package fr.vriege.beyondthestar.platform.minecraft.camera;

import fr.vriege.beyondthestar.platform.minecraft.contract.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.event.CameraIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementCameraSupportEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import java.util.Objects;

final class MovementCameraPolicy {
    private final CameraFollowConfig config;

    MovementCameraPolicy(CameraFollowConfig config) {
        this.config = Objects.requireNonNull(config, "config");
    }

    void install(EventRouter router) {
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
