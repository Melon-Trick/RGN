package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.FailureDetails;
import java.util.Objects;

public record NavigationFailureEvent(long sequence, String operation, FailureDetails failure) implements PlatformEvent {
    public NavigationFailureEvent {
        Objects.requireNonNull(operation, "operation");
        Objects.requireNonNull(failure, "failure");
    }

    public NavigationFailureEvent(long sequence, String operation, String message) {
        this(sequence, operation, FailureDetails.message(message));
    }

    public static NavigationFailureEvent fromThrowable(long sequence, String operation, Throwable failure) {
        return new NavigationFailureEvent(sequence, operation, FailureDetails.from(failure));
    }

    public String message() {
        return failure.message();
    }
}
