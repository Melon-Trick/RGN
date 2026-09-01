package fr.vriege.beyondthestar.platform.minecraft.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementActuation;
import fr.vriege.beyondthestar.platform.minecraft.contract.MovementKeyChord;
import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import java.util.Objects;

/** Digital keyboard chord plus the minimal camera direction that realizes its requested world vector. */
public record KeyboardMovementProjection(
        MovementActuation actuation, MovementKeyChord chord, WorldVector cameraSupportDirection) {
    public KeyboardMovementProjection {
        Objects.requireNonNull(actuation, "actuation");
        Objects.requireNonNull(chord, "chord");
        Objects.requireNonNull(cameraSupportDirection, "cameraSupportDirection");
    }
}
