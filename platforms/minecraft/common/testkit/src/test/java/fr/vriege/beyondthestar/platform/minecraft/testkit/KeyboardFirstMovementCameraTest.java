package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.camera.CameraControlModule;
import fr.vriege.beyondthestar.platform.minecraft.camera.CameraFollowConfig;
import fr.vriege.beyondthestar.platform.minecraft.contract.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.CameraActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementActuationEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.MovementKeyChordEvent;
import fr.vriege.beyondthestar.platform.minecraft.movement.MovementControlModule;
import fr.vriege.beyondthestar.platform.minecraft.runtime.PlatformRuntime;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Test;

final class KeyboardFirstMovementCameraTest {
    @Test
    void usesALateralChordImmediatelyWhileCameraCatchesUpToTheRoute() {
        List<MovementActuation> movement = new ArrayList<>();
        List<MovementKeyChord> chords = new ArrayList<>();
        List<CameraActuation> camera = new ArrayList<>();
        PlatformRuntime runtime = PlatformRuntime.builder()
                .install(new MovementControlModule())
                .install(new CameraControlModule(CameraFollowConfig.defaults()))
                .observe(MovementActuationEvent.class, -1_000, (event, publisher) -> movement.add(event.actuation()))
                .observe(MovementKeyChordEvent.class, -1_000, (event, publisher) -> chords.add(event.chord()))
                .observe(CameraActuationEvent.class, -1_000, (event, publisher) -> camera.add(event.actuation()))
                .build();
        runtime.tick(new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 90.0F, 0.0F, true, false, false));

        runtime.submitMovement(new MovementIntent(new WorldVector(0.0, 0.0, 1.0), 1.0F, false, false, false, true));

        MovementActuation keys = movement.getLast();
        assertEquals(0.0F, keys.forward(), 1.0E-6F);
        assertEquals(-1.0F, keys.strafe(), 1.0E-6F);
        assertEquals(new MovementKeyChord(0, -1), chords.getLast());
        assertTrue(camera.getLast().active());
        assertTrue(camera.getLast().yawDegrees() < 90.0F);
        assertTrue(camera.getLast().yawDegrees() > 0.0F);
    }
}
