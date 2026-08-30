package fr.vriege.beyondthestar.platform.minecraft.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;

/** Event module responsible only for world-to-local input projection. */
public final class MovementControlModule implements PlatformModule {
    private final WorldRelativeMovementController controller =
        new WorldRelativeMovementController();
    private PlayerFrame latestFrame;
    private MovementIntent pendingIntent;

    @Override
    public void install(EventRouter router) {
        router.subscribe(PlayerFrameEvent.class, 100, (event, publisher) -> {
            latestFrame = event.frame();
            emitIfReady(event.sequence(), publisher);
        });
        router.subscribe(MovementIntentEvent.class, 0, (event, publisher) -> {
            pendingIntent = event.intent();
            emitIfReady(event.sequence(), publisher);
        });
    }

    private void emitIfReady(
        long sequence,
        fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher publisher
    ) {
        if (latestFrame == null || pendingIntent == null) {
            return;
        }
        publisher.publish(new MovementActuationEvent(
            sequence, controller.project(pendingIntent, latestFrame)));
    }
}
