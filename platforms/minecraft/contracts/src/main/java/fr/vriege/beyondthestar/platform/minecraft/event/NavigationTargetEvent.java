package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.WorldVector;
import java.util.Objects;

/** Requests navigation to a world-space target without exposing Minecraft classes. */
public record NavigationTargetEvent(
    long sequence,
    WorldVector target,
    double arrivalTolerance
) implements PlatformEvent {
    public NavigationTargetEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(target, "target");
        if (!Double.isFinite(arrivalTolerance) || !(arrivalTolerance > 0.0)) {
            throw new IllegalArgumentException("arrivalTolerance must be positive");
        }
    }
}
