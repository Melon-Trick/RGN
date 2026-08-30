package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.camera.SmoothCameraController;
import fr.vriege.beyondthestar.platform.minecraft.contract.CameraActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.CameraIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import org.junit.jupiter.api.Test;

final class SmoothCameraControllerTest {
    @Test
    void approachesTargetWithoutSnappingPastRateLimit() {
        SmoothCameraController controller = new SmoothCameraController();
        PlayerFrame frame = new PlayerFrame(
            0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, 0.0F, 0.0F,
            true, false, false);
        CameraIntent intent = new CameraIntent(
            new WorldVector(-1.0, 0.0, 0.0), 0.28F, 120.0F, 90.0F, true);

        CameraActuation output = controller.update(intent, frame);

        assertTrue(output.active());
        assertTrue(output.yawDegrees() > 0.0F);
        assertTrue(output.yawDegrees() <= 6.0F);
    }
}
