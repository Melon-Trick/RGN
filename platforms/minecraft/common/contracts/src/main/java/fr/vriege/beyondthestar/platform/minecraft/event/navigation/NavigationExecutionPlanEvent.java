package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementPlanSegment;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.List;
import java.util.Objects;

/** Publishes display samples of native spans; truncation never changes the executable plan. */
public record NavigationExecutionPlanEvent(
        long sequence, long requestId, List<MovementPlanSegment> segments, boolean truncated) implements PlatformEvent {
    public NavigationExecutionPlanEvent {
        if (sequence < 0L || requestId < 0L) {
            throw new IllegalArgumentException("event identifiers must not be negative");
        }
        segments = List.copyOf(Objects.requireNonNull(segments, "segments"));
    }

    public NavigationExecutionPlanEvent(long sequence, long requestId, List<MovementPlanSegment> segments) {
        this(sequence, requestId, segments, false);
    }
}
