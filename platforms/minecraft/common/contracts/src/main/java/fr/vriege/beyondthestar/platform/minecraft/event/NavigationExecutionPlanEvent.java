package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.MovementPlanSegment;
import java.util.List;
import java.util.Objects;

/** Publishes the immutable host-executable segment plan compiled from a native route. */
public record NavigationExecutionPlanEvent(long sequence, long requestId, List<MovementPlanSegment> segments)
        implements PlatformEvent {
    public NavigationExecutionPlanEvent {
        if (sequence < 0L || requestId < 0L) {
            throw new IllegalArgumentException("event identifiers must not be negative");
        }
        segments = List.copyOf(Objects.requireNonNull(segments, "segments"));
    }
}
