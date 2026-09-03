package fr.vriege.beyondthestar.platform.minecraft.movement.control;

import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;

public final class WorldRelativeMovementController {
    private static final double SECTOR_WIDTH = Math.PI / 4.0;
    private static final double HALF_SECTOR_WIDTH = SECTOR_WIDTH / 2.0;

    private final double sectorHysteresisRadians;
    private int selectedSector = -1;

    public WorldRelativeMovementController() {
        this(MinecraftNavigationSettings.Following.defaults().keyboardSectorHysteresisDegrees());
    }

    public WorldRelativeMovementController(float sectorHysteresisDegrees) {
        sectorHysteresisRadians = Math.toRadians(sectorHysteresisDegrees);
    }

    public MovementActuation project(MovementIntent intent, PlayerFrame frame) {
        return projectKeyboardFirst(intent, frame).actuation();
    }

    /** Selects a digital ZQSD chord before deriving the camera orientation that supports it. */
    public KeyboardMovementProjection projectKeyboardFirst(MovementIntent intent, PlayerFrame frame) {
        if (!intent.active()) {
            selectedSector = -1;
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
        int sector = selectSector(localAngle);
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

    private int selectSector(double localAngle) {
        int nearestSector = Math.floorMod((int) Math.floor((localAngle + HALF_SECTOR_WIDTH) / SECTOR_WIDTH), 8);
        if (selectedSector >= 0) {
            double selectedCenter = selectedSector * SECTOR_WIDTH;
            double deviation =
                    Math.abs(Math.atan2(Math.sin(localAngle - selectedCenter), Math.cos(localAngle - selectedCenter)));
            if (deviation <= HALF_SECTOR_WIDTH + sectorHysteresisRadians) {
                return selectedSector;
            }
        }
        selectedSector = nearestSector;
        return selectedSector;
    }
}
