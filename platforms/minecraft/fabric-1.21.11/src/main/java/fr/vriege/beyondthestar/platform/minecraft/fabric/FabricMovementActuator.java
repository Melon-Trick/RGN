package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;

final class FabricMovementActuator implements PlatformModule {
    private MovementActuation latest = MovementActuation.idle();
    private MovementKeyChord latestChord = MovementKeyChord.idle();

    @Override
    public void install(EventRouter router) {
        router.subscribe(MovementActuationEvent.class, 0, (event, publisher) -> latest = event.actuation());
        router.subscribe(MovementKeyChordEvent.class, 0, (event, publisher) -> latestChord = event.chord());
    }

    MovementActuation latest() {
        return latest;
    }

    MovementKeyChord latestChord() {
        return latestChord;
    }
}
