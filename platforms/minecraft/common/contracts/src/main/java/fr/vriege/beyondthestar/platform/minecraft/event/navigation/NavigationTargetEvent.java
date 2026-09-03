package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

public record NavigationTargetEvent(
        long sequence, WorldVector target, double arrivalTolerance, NavigationRequestMode mode)
        implements PlatformEvent {
    public NavigationTargetEvent(long sequence, WorldVector target, double arrivalTolerance) {
        this(sequence, target, arrivalTolerance, NavigationRequestMode.EXECUTE);
    }

    public NavigationTargetEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        Objects.requireNonNull(target, "target");
        Objects.requireNonNull(mode, "mode");
        if (!Double.isFinite(arrivalTolerance) || !(arrivalTolerance > 0.0)) {
            throw new IllegalArgumentException("arrivalTolerance must be positive");
        }
    }
}
