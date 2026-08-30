package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.WorldRelativeMovementController;
import org.junit.jupiter.api.Test;

final class WorldRelativeMovementControllerTest {
    private final WorldRelativeMovementController controller =
        new WorldRelativeMovementController();

    @Test
    void preservesWorldDirectionAcrossCameraYaw() {
        MovementIntent intent = new MovementIntent(
            new WorldVector(0.0, 0.0, 1.0), 1.0F, false, false, false, true);

        MovementActuation facingSouth = controller.project(intent, frame(0.0F));
        MovementActuation facingWest = controller.project(intent, frame(90.0F));

        assertEquals(1.0F, facingSouth.forward(), 1.0E-6F);
        assertEquals(0.0F, facingSouth.strafe(), 1.0E-6F);
        assertEquals(0.0F, facingWest.forward(), 1.0E-6F);
        assertEquals(-1.0F, facingWest.strafe(), 1.0E-6F);
    }

    private static PlayerFrame frame(float yaw) {
        return new PlayerFrame(
            0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, yaw, 0.0F,
            true, false, false);
    }
}
