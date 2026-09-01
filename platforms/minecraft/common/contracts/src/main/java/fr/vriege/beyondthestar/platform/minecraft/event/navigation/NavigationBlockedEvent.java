package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.navigation.NavigationBlockageCause;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

/** Reports that an active route stopped making measurable progress. */
public record NavigationBlockedEvent(
        long sequence,
        long requestId,
        WorldVector position,
        float remainingDistance,
        long pathPointIndex,
        NavigationBlockageCause cause)
        implements PlatformEvent {
    public NavigationBlockedEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        if (requestId < 0L) {
            throw new IllegalArgumentException("requestId must not be negative");
        }
        Objects.requireNonNull(position, "position");
        Objects.requireNonNull(cause, "cause");
        if (!Float.isFinite(remainingDistance) || remainingDistance < 0.0F) {
            throw new IllegalArgumentException("remainingDistance must be finite and nonnegative");
        }
        if (pathPointIndex < 0L) {
            throw new IllegalArgumentException("pathPointIndex must not be negative");
        }
    }
}
