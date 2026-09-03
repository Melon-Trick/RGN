package fr.vriege.beyondthestar.platform.minecraft.testkit;

import static org.junit.jupiter.api.Assertions.assertEquals;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.control.KeyboardMovementProjection;
import fr.vriege.beyondthestar.platform.minecraft.movement.control.WorldRelativeMovementController;
import java.util.HashSet;
import java.util.Set;
import org.junit.jupiter.api.Test;

final class WorldRelativeMovementControllerTest {
    private final WorldRelativeMovementController controller = new WorldRelativeMovementController();

    @Test
    void preservesWorldDirectionAcrossCameraYaw() {
        MovementIntent intent = new MovementIntent(new WorldVector(0.0, 0.0, 1.0), 1.0F, false, false, false, true);

        MovementActuation facingSouth = controller.project(intent, frame(0.0F));
        KeyboardMovementProjection facingWest = controller.projectKeyboardFirst(intent, frame(90.0F));

        assertEquals(1.0F, facingSouth.forward(), 1.0E-6F);
        assertEquals(0.0F, facingSouth.strafe(), 1.0E-6F);
        assertEquals(0.0F, facingWest.actuation().forward(), 1.0E-6F);
        assertEquals(-1.0F, facingWest.actuation().strafe(), 1.0E-6F);
        assertVectorEquals(intent.worldDirection(), facingWest.cameraSupportDirection(), 1.0E-9);
        assertVectorEquals(intent.worldDirection(), realizedWorldDirection(facingWest, 90.0), 1.0E-9);
    }

    @Test
    void usesEveryKeyboardChordWhileCameraFollowsTheRequestedDirection() {
        Set<String> chords = new HashSet<>();
        for (int sector = 0; sector < 8; ++sector) {
            double desiredYaw = sector * Math.PI / 4.0;
            WorldVector desired = new WorldVector(-Math.sin(desiredYaw), 0.0, Math.cos(desiredYaw));
            KeyboardMovementProjection projection = controller.projectKeyboardFirst(
                    new MovementIntent(desired, 1.0F, false, false, false, true), frame(0.0F));

            chords.add(projection.chord().forward() + ":" + projection.chord().strafe());
            assertVectorEquals(desired, realizedWorldDirection(projection, 0.0), 1.0E-7);
            assertVectorEquals(desired, projection.cameraSupportDirection(), 1.0E-7);
        }

        assertEquals(8, chords.size());
    }

    @Test
    void preservesTheExactWorldVectorWhileCameraSupportIsStillTurning() {
        float cameraYaw = 73.0F;
        for (int degrees = -175; degrees <= 175; degrees += 10) {
            double desiredYaw = Math.toRadians(degrees);
            WorldVector desired = new WorldVector(-Math.sin(desiredYaw), 0.0, Math.cos(desiredYaw));
            KeyboardMovementProjection projection = controller.projectKeyboardFirst(
                    new MovementIntent(desired, 1.0F, false, false, false, true), frame(cameraYaw));

            assertVectorEquals(desired, realizedWorldDirection(projection, cameraYaw), 1.0E-7);
            assertVectorEquals(desired, projection.cameraSupportDirection(), 1.0E-7);
        }
    }

    @Test
    void preservesVerticalCameraGuidanceWithoutChangingKeyboardMovement() {
        WorldVector travel = new WorldVector(0.0, 0.0, 1.0);
        WorldVector look = new WorldVector(0.0, 1.0, 1.0).normalized();
        MovementIntent intent = new MovementIntent(travel, look, 1.0F, true, false, false, true);

        KeyboardMovementProjection projection = controller.projectKeyboardFirst(intent, frame(90.0F));

        assertVectorEquals(travel, realizedWorldDirection(projection, 90.0), 1.0E-9);
        assertVectorEquals(look, projection.cameraSupportDirection(), 1.0E-9);
    }

    @Test
    void keepsTheSelectedChordStableAroundASectorBoundary() {
        WorldRelativeMovementController stableController = new WorldRelativeMovementController(6.0F);

        assertEquals("1:0", chordAt(stableController, 20.0));
        assertEquals("1:0", chordAt(stableController, 24.0));
        assertEquals("1:0", chordAt(stableController, 27.0));
        assertEquals("1:1", chordAt(stableController, 30.0));
    }

    private static PlayerFrame frame(float yaw) {
        return new PlayerFrame(0L, 0.05F, WorldVector.ZERO, WorldVector.ZERO, yaw, 0.0F, true, false, false);
    }

    private static String chordAt(WorldRelativeMovementController stableController, double degrees) {
        double angle = Math.toRadians(degrees);
        WorldVector direction = new WorldVector(-Math.sin(angle), 0.0, Math.cos(angle));
        KeyboardMovementProjection projection = stableController.projectKeyboardFirst(
                new MovementIntent(direction, 1.0F, false, false, false, true), frame(0.0F));
        return projection.chord().forward() + ":" + projection.chord().strafe();
    }

    private static WorldVector realizedWorldDirection(KeyboardMovementProjection projection, double yawDegrees) {
        double yaw = Math.toRadians(yawDegrees);
        WorldVector forward = new WorldVector(-Math.sin(yaw), 0.0, Math.cos(yaw));
        WorldVector right = new WorldVector(-forward.z(), 0.0, forward.x());
        return forward.multiply(projection.actuation().forward())
                .add(right.multiply(projection.actuation().strafe()))
                .normalizedHorizontal();
    }

    private static void assertVectorEquals(WorldVector expected, WorldVector actual, double tolerance) {
        assertEquals(expected.x(), actual.x(), tolerance);
        assertEquals(expected.y(), actual.y(), tolerance);
        assertEquals(expected.z(), actual.z(), tolerance);
    }
}
