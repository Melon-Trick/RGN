package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementEvaluation;

/** Converts semantic movement transitions into host input commands. */
final class MovementActuationPolicy {
    private MovementActuationPolicy() {}

    static boolean requestsJump(MovementEvaluation evaluation, boolean onGround, boolean horizontalCollision) {
        return evaluation.jump() || (evaluation.mode() == MovementMode.STEP_UP && onGround && horizontalCollision);
    }
}
