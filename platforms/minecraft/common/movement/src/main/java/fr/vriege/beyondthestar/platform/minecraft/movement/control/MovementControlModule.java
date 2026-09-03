package fr.vriege.beyondthestar.platform.minecraft.movement.control;

import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.EventPublisher;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.MovementCameraSupportEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;

public final class MovementControlModule implements PlatformModule {
    private static final int FRAME_PRIORITY = 300;

    private final WorldRelativeMovementController controller;
    private PlayerFrame latestFrame;

    public MovementControlModule() {
        this(MinecraftNavigationSettings.Following.defaults());
    }

    public MovementControlModule(MinecraftNavigationSettings.Following settings) {
        controller = new WorldRelativeMovementController(settings.keyboardSectorHysteresisDegrees());
    }

    @Override
    public void install(EventRouter router) {
        router.subscribe(PlayerFrameEvent.class, FRAME_PRIORITY, (event, publisher) -> latestFrame = event.frame());
        router.subscribe(
                MovementIntentEvent.class,
                0,
                (event, publisher) -> emitIfReady(event.sequence(), event.intent(), publisher));
    }

    private void emitIfReady(long sequence, MovementIntent intent, EventPublisher publisher) {
        if (latestFrame == null) {
            return;
        }
        KeyboardMovementProjection projection = controller.projectKeyboardFirst(intent, latestFrame);
        publisher.publish(new MovementActuationEvent(sequence, projection.actuation()));
        publisher.publish(new MovementKeyChordEvent(sequence, projection.chord()));
        if (projection.cameraSupportDirection().equals(WorldVector.ZERO)) {
            publisher.publish(MovementCameraSupportEvent.idle(sequence));
        } else {
            publisher.publish(new MovementCameraSupportEvent(sequence, projection.cameraSupportDirection(), true));
        }
    }
}
