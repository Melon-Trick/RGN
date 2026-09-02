package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementEvaluation;
import org.junit.jupiter.api.Test;

final class MovementActuationPolicyTest {
    @Test
    void escalatesABlockedGroundedStepToAJump() {
        MovementEvaluation step = new MovementEvaluation(MovementMode.STEP_UP, false, false, 1.0F);

        assertTrue(MovementActuationPolicy.requestsJump(step, true, true));
        assertFalse(MovementActuationPolicy.requestsJump(step, true, false));
        assertFalse(MovementActuationPolicy.requestsJump(step, false, true));
    }

    @Test
    void preservesAnExplicitJumpTransition() {
        MovementEvaluation jump = new MovementEvaluation(MovementMode.JUMP, true, false, 1.0F);

        assertTrue(MovementActuationPolicy.requestsJump(jump, true, false));
    }

    @Test
    void preservesNativeCornerBrakingBeforeApplyingPrimitiveLimits() {
        assertEquals(0.1F, MovementActuationPolicy.normalizedSpeed(0.8F, 4.0F, 0.5F), 1.0E-6F);
        assertEquals(1.0F, MovementActuationPolicy.normalizedSpeed(8.0F, 4.0F, 1.0F), 1.0E-6F);
        assertEquals(0.0F, MovementActuationPolicy.normalizedSpeed(1.0F, 0.0F, 1.0F), 1.0E-6F);
    }
}
