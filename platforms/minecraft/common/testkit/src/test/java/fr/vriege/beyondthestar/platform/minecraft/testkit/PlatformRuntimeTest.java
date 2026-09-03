package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationRequestMode;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationTargetEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.movement.control.MovementControlModule;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Test;

final class PlatformRuntimeTest {
    @Test
    void marksPreviewRequestsAsVisualOnly() {
        EventRecorder<NavigationTargetEvent> output = new EventRecorder<>();
        PlatformRuntime runtime = PlatformRuntime.builder()
                .observe(NavigationTargetEvent.class, 0, output)
                .build();
        WorldVector target = new WorldVector(12.0, 72.0, -4.0);

        long request = runtime.previewTo(target, 0.35);

        assertEquals(request, output.last().sequence());
        assertEquals(target, output.last().target());
        assertEquals(NavigationRequestMode.PREVIEW, output.last().mode());
    }

    @Test
    void routesIntentThroughMovementModuleWithoutGameTypes() {
        EventRecorder<MovementActuationEvent> output = new EventRecorder<>();
        PlatformRuntime runtime = PlatformRuntime.builder()
                .install(new MovementControlModule())
                .observe(MovementActuationEvent.class, 0, output)
                .build();
        runtime.tick(new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 0.0F, 0.0F, true, false, false));

        runtime.submitMovement(new MovementIntent(new WorldVector(0.0, 0.0, 1.0), 0.75F, false, false, false, true));

        assertEquals(0.75F, output.last().actuation().forward(), 1.0E-6F);
        assertEquals(0.0F, output.last().actuation().strafe(), 1.0E-6F);
    }

    @Test
    void projectsOneMovementCommandPerPlayerFrame() {
        List<MovementActuationEvent> output = new ArrayList<>();
        MovementIntent intent = new MovementIntent(new WorldVector(0.0, 0.0, 1.0), 1.0F, false, false, false, true);
        PlatformRuntime runtime = PlatformRuntime.builder()
                .install(new MovementControlModule())
                .observe(
                        PlayerFrameEvent.class,
                        200,
                        (event, publisher) -> publisher.publish(new MovementIntentEvent(event.sequence(), intent)))
                .observe(MovementActuationEvent.class, 0, (event, publisher) -> output.add(event))
                .build();

        runtime.tick(new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 35.0F, 0.0F, true, false, false));

        assertEquals(1, output.size());
    }
}
