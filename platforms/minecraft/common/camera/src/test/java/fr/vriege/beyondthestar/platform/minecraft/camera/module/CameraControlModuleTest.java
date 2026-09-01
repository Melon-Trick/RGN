package fr.vriege.beyondthestar.platform.minecraft.camera.module;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.camera.config.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.contract.camera.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.camera.MovementCameraSupportEvent;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Test;

final class CameraControlModuleTest {
    @Test
    void releasesCameraWhenMovementBecomesInactive() {
        List<CameraActuation> commands = new ArrayList<>();
        PlatformRuntime runtime = PlatformRuntime.builder()
                .install(new CameraControlModule(CameraFollowConfig.defaults()))
                .observe(CameraActuationEvent.class, -1_000, (event, publisher) -> commands.add(event.actuation()))
                .build();
        runtime.tick(new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 0.0F, 0.0F, true, false, false));

        runtime.publish(new MovementCameraSupportEvent(1L, new WorldVector(1.0, 0.0, 0.0), true));
        assertTrue(commands.getLast().active());

        runtime.publish(MovementCameraSupportEvent.idle(2L));
        assertFalse(commands.getLast().active());
    }
}
