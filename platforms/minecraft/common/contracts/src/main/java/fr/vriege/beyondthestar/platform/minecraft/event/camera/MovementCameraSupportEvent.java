package fr.vriege.beyondthestar.platform.minecraft.event.camera;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

/** Requests the minimal camera orientation supporting an already selected keyboard chord. */
public record MovementCameraSupportEvent(long sequence, WorldVector lookDirection, boolean active)
        implements PlatformEvent {
    public MovementCameraSupportEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(lookDirection, "lookDirection");
        if (active && lookDirection.horizontalLengthSquared() <= 1.0E-9) {
            throw new IllegalArgumentException("active camera support requires a horizontal direction");
        }
    }

    public static MovementCameraSupportEvent idle(long sequence) {
        return new MovementCameraSupportEvent(sequence, WorldVector.ZERO, false);
    }
}
