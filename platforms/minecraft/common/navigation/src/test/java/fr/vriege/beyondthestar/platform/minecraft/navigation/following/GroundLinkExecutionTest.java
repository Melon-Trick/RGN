package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationActions;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanAction;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanProviderLink;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementPhysics;
import java.util.Optional;
import org.junit.jupiter.api.Test;

final class GroundLinkExecutionTest {
    @Test
    void aLevelExplicitLinkRequiresAJumpNotOrdinaryWalking() {
        GroundLinkExecution execution = execution(2, 0);
        var observed = execution.observe(frame(0, 0, true));
        assertEquals(MovementMode.JUMP, observed.mode());
        assertTrue(observed.jump());
        assertFalse(observed.landed());
    }

    @Test
    void requiresObservedTakeoffAndGroundContactAtTheCorrectFloor() {
        GroundLinkExecution execution = execution(2, 1);
        assertFalse(execution.observe(frame(2, 1, true)).landed());
        assertFalse(execution.observe(frame(1, 1, false)).jump());
        assertFalse(execution.observe(frame(2, 1, false)).landed());
        assertFalse(execution.observe(frame(2, 0, true)).landed());
        assertFalse(execution.observe(frame(0, 1, true)).landed());
        assertTrue(execution.observe(frame(2, 1, true)).landed());
    }

    @Test
    void dropsDoNotPressJumpAndNeedActualDeparture() {
        GroundLinkExecution execution = execution(1, -2);
        var first = execution.observe(frame(0, 0, true));
        assertEquals(MovementMode.FALL, first.mode());
        assertFalse(first.jump());
        assertFalse(first.landed());
        execution.observe(frame(0.5, -1, false));
        assertTrue(execution.observe(frame(1, -2, true)).landed());
    }

    @Test
    void rejectsTheLongBridgeFromTheFailureReportAndUnsafeFalls() {
        assertThrows(IllegalArgumentException.class, () -> execution(15, 1));
        assertThrows(IllegalArgumentException.class, () -> execution(1, 3));
        assertThrows(IllegalArgumentException.class, () -> execution(1, -10));
    }

    @Test
    void accountsForRasterHeightWithoutAcceptingTheWrongFloor() {
        GroundLinkExecution execution = execution(2, 1.1F);
        execution.observe(frame(1, 1.4, false));
        assertFalse(execution.observe(frame(2, 0, true)).landed());
        assertTrue(execution.observe(frame(2, 1, true)).landed());
    }

    @Test
    void landingStateDoesNotLeakToTheNextSelectedAction() {
        GroundLinkExecution first = execution(2, 0);
        first.observe(frame(1, 1, false));
        assertTrue(first.observe(frame(2, 0, true)).landed());
        assertFalse(execution(2, 0).observe(frame(2, 0, true)).landed());
    }

    private static GroundLinkExecution execution(float x, float height) {
        return new GroundLinkExecution(action(x, height), MovementPhysics.vanillaPlayer(), 0.35, 0.1);
    }

    static MotionPlanAction action(float x, float height) {
        return new MotionPlanAction(
                0,
                1,
                1,
                NavigationActions.GROUND_LINK,
                0,
                1,
                0,
                Vec3.ZERO,
                new Vec3(x, 0, height),
                NavigationLinkConstraint.unconstrained(),
                Optional.of(new MotionPlanProviderLink(NavigationDomains.GROUND, 17, 2)));
    }

    static PlayerFrame frame(double x, double y, boolean onGround) {
        return new PlayerFrame(1, 0.05F, new WorldVector(x, y, 0), WorldVector.ZERO, 0, 0, onGround, false, onGround);
    }
}
