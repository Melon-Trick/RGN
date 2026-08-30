package fr.vriege.beyondthestar.platform.minecraft.event;

import java.util.Objects;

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
