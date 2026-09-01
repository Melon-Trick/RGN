package fr.vriege.beyondthestar.platform.minecraft.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementCameraSupportEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;

public final class MovementControlModule implements PlatformModule {
    private final WorldRelativeMovementController controller = new WorldRelativeMovementController();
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

    private void emitIfReady(long sequence, EventPublisher publisher) {
        if (latestFrame == null || pendingIntent == null) {
            return;
        }
        KeyboardMovementProjection projection = controller.projectKeyboardFirst(pendingIntent, latestFrame);
        publisher.publish(new MovementActuationEvent(sequence, projection.actuation()));
        publisher.publish(new MovementKeyChordEvent(sequence, projection.chord()));
        if (projection.cameraSupportDirection().equals(WorldVector.ZERO)) {
            publisher.publish(MovementCameraSupportEvent.idle(sequence));
        } else {
            publisher.publish(new MovementCameraSupportEvent(sequence, projection.cameraSupportDirection(), true));
        }
    }
}
