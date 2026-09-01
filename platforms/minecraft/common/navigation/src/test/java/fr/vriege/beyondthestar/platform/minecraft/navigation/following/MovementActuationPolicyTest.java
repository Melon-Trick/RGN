package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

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
}
