package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.movement.MovementControlModule;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import org.junit.jupiter.api.Test;

final class PlatformRuntimeTest {
    @Test
    void routesIntentThroughMovementModuleWithoutGameTypes() {
        EventRecorder<MovementActuationEvent> output = new EventRecorder<>();
        PlatformRuntime runtime = PlatformRuntime.builder()
            .install(new MovementControlModule())
            .observe(MovementActuationEvent.class, 0, output)
            .build();
        runtime.tick(new PlayerFrame(
            0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 0.0F, 0.0F,
            true, false, false));

        runtime.submitMovement(new MovementIntent(
            new WorldVector(0.0, 0.0, 1.0), 0.75F, false, false, false, true));

        assertEquals(0.75F, output.last().actuation().forward(), 1.0E-6F);
        assertEquals(0.0F, output.last().actuation().strafe(), 1.0E-6F);
    }
}
