package fr.vriege.beyondthestar.platform.minecraft.fabric;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformModule;

/** Stores the latest engine-neutral movement command for the Minecraft input adapter. */
final class FabricMovementActuator implements PlatformModule {
    private MovementActuation latest = MovementActuation.idle();

    @Override
    public void install(EventRouter router) {
        router.subscribe(MovementActuationEvent.class, 0,
            (event, publisher) -> latest = event.actuation());
    }

    MovementActuation latest() {
        return latest;
    }
}
