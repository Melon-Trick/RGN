package fr.vriege.beyondthestar.platform.minecraft.fabric.actuation;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;

public final class FabricMovementActuator implements PlatformModule {
    private MovementActuation latest = MovementActuation.idle();
    private MovementKeyChord latestChord = MovementKeyChord.idle();

    @Override
    public void install(EventRouter router) {
        router.subscribe(MovementActuationEvent.class, 0, (event, publisher) -> latest = event.actuation());
        router.subscribe(MovementKeyChordEvent.class, 0, (event, publisher) -> latestChord = event.chord());
    }

    public MovementActuation latest() {
        return latest;
    }

    public MovementKeyChord latestChord() {
        return latestChord;
    }
}
