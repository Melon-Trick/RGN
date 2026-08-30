package fr.vriege.beyondthestar.platform.minecraft.event;

import java.util.Objects;

/** Reports a recoverable platform navigation failure without throwing through the game tick. */
public record NavigationFailureEvent(
    long sequence,
    String operation,
    String message
) implements PlatformEvent {
    public NavigationFailureEvent {
        Objects.requireNonNull(operation, "operation");
        Objects.requireNonNull(message, "message");
    }
}
