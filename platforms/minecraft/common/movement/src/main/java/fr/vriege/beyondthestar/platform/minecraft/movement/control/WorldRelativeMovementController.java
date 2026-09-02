package fr.vriege.beyondthestar.platform.minecraft.movement.control;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;

public final class WorldRelativeMovementController {
    public MovementActuation project(MovementIntent intent, PlayerFrame frame) {
        return projectKeyboardFirst(intent, frame).actuation();
    }

    /** Selects a digital ZQSD chord before deriving the camera orientation that supports it. */
    public KeyboardMovementProjection projectKeyboardFirst(MovementIntent intent, PlayerFrame frame) {
        if (!intent.active()) {
            return new KeyboardMovementProjection(MovementActuation.idle(), MovementKeyChord.idle(), WorldVector.ZERO);
        }

        WorldVector direction = intent.worldDirection().normalizedHorizontal();
        WorldVector cameraDirection = intent.cameraSupportDirection().normalized();
        if (cameraDirection.equals(WorldVector.ZERO)) {
            cameraDirection = direction;
        }
        if (direction.equals(WorldVector.ZERO)) {
            return new KeyboardMovementProjection(
                    new MovementActuation(0.0F, 0.0F, intent.jump(), intent.sprint(), intent.crouch(), true),
                    MovementKeyChord.idle(),
                    cameraDirection);
        }

        double yawRadians = Math.toRadians(frame.yawDegrees());
        WorldVector forwardBasis = new WorldVector(-Math.sin(yawRadians), 0.0, Math.cos(yawRadians));
        WorldVector rightBasis = new WorldVector(-Math.cos(yawRadians), 0.0, -Math.sin(yawRadians));
        double forwardComponent = direction.dot(forwardBasis);
        double strafeComponent = direction.dot(rightBasis);
        double localAngle = Math.atan2(strafeComponent, forwardComponent);
        int sector = Math.floorMod((int) Math.floor((localAngle + Math.PI / 8.0) / (Math.PI / 4.0)), 8);
        int forwardKey =
                switch (sector) {
                    case 0, 1, 7 -> 1;
                    case 3, 4, 5 -> -1;
                    default -> 0;
                };
        int strafeKey =
                switch (sector) {
                    case 1, 2, 3 -> 1;
                    case 5, 6, 7 -> -1;
                    default -> 0;
                };
        float speed = intent.normalizedSpeed();
        MovementActuation actuation = new MovementActuation(
                (float) (forwardComponent * speed),
                (float) (strafeComponent * speed),
                intent.jump(),
                intent.sprint(),
                intent.crouch(),
                true);
        return new KeyboardMovementProjection(actuation, new MovementKeyChord(forwardKey, strafeKey), cameraDirection);
    }
}
