package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.movement.primitive.MovementEvaluation;

/** Converts semantic movement transitions into host input commands. */
final class MovementActuationPolicy {
    private MovementActuationPolicy() {}

    static boolean requestsJump(MovementEvaluation evaluation, boolean onGround, boolean horizontalCollision) {
        return evaluation.jump() || (evaluation.mode() == MovementMode.STEP_UP && onGround && horizontalCollision);
    }

    /** Preserves native curvature braking and then applies the host primitive's physical limit. */
    static float normalizedSpeed(float desiredSpeed, float maximumSpeed, float primitiveMultiplier) {
        if (!(maximumSpeed > 0.0F)) {
            return 0.0F;
        }
        return Math.clamp(desiredSpeed / maximumSpeed, 0.0F, 1.0F) * Math.clamp(primitiveMultiplier, 0.0F, 1.0F);
    }
}
