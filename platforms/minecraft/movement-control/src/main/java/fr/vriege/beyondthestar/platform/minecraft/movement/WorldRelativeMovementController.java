package fr.vriege.beyondthestar.platform.minecraft.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;

/** Converts a stable world direction into local forward/right axes for the observed player yaw. */
public final class WorldRelativeMovementController {
    public MovementActuation project(MovementIntent intent, PlayerFrame frame) {
        if (!intent.active()) {
            return MovementActuation.idle();
        }

        WorldVector direction = intent.worldDirection().normalizedHorizontal();
        if (direction.equals(WorldVector.ZERO)) {
            return new MovementActuation(
                0.0F, 0.0F, intent.jump(), intent.sprint(), intent.crouch(), true);
        }

        double yawRadians = Math.toRadians(frame.yawDegrees());
        WorldVector forwardBasis = new WorldVector(
            -Math.sin(yawRadians), 0.0, Math.cos(yawRadians));
        WorldVector rightBasis = new WorldVector(
            -Math.cos(yawRadians), 0.0, -Math.sin(yawRadians));
        float speed = intent.normalizedSpeed();
        float forward = (float) (direction.dot(forwardBasis) * speed);
        float strafe = (float) (direction.dot(rightBasis) * speed);
        return new MovementActuation(
            clampAxis(forward),
            clampAxis(strafe),
            intent.jump(),
            intent.sprint(),
            intent.crouch(),
            true);
    }

    private static float clampAxis(float axis) {
        return Math.max(-1.0F, Math.min(1.0F, axis));
    }
}
