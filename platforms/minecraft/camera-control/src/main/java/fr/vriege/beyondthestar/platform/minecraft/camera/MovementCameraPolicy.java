package fr.vriege.beyondthestar.platform.minecraft.camera;

import fr.vriege.beyondthestar.platform.minecraft.contract.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.event.CameraIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import java.util.Objects;

/** Converts current movement into a view preference without feeding camera state back into motion. */
final class MovementCameraPolicy {
    private final CameraFollowConfig config;

    MovementCameraPolicy(CameraFollowConfig config) {
        this.config = Objects.requireNonNull(config, "config");
    }

    void install(EventRouter router) {
        router.subscribe(MovementIntentEvent.class, -10, (event, publisher) -> {
            var movement = event.intent();
            if (!movement.active()
                || movement.worldDirection().horizontalLengthSquared() <= 1.0E-9) {
                return;
            }
            publisher.publish(new CameraIntentEvent(event.sequence(), new CameraIntent(
                movement.worldDirection(),
                config.responseTimeSeconds(),
                config.maximumYawSpeedDegrees(),
                config.maximumPitchSpeedDegrees(),
                true)));
        });
    }
}
