package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Immutable, transport-safe diagnostic details captured from one failure. */
public record FailureDetails(String type, String message, List<String> stackTrace) {
    private static final int MAXIMUM_STACK_FRAMES = 96;

    public FailureDetails {
        type = Objects.requireNonNullElse(type, "");
        message = Objects.requireNonNullElse(message, "");
        stackTrace = List.copyOf(Objects.requireNonNull(stackTrace, "stackTrace"));
    }

    public static FailureDetails message(String message) {
        return new FailureDetails("", message, List.of());
    }

    public static FailureDetails from(Throwable failure) {
        Objects.requireNonNull(failure, "failure");
        List<String> frames = new ArrayList<>();
        Throwable cursor = failure;
        while (cursor != null && frames.size() < MAXIMUM_STACK_FRAMES) {
            if (!frames.isEmpty()) {
                frames.add("Caused by: " + cursor.getClass().getName() + ": " + safeMessage(cursor));
            }
            for (StackTraceElement frame : cursor.getStackTrace()) {
                if (frames.size() >= MAXIMUM_STACK_FRAMES) {
                    break;
                }
                frames.add(frame.toString());
            }
            cursor = cursor.getCause();
        }
        return new FailureDetails(failure.getClass().getName(), safeMessage(failure), frames);
    }

    public FailureDetails withMessage(String replacement) {
        return new FailureDetails(type, replacement, stackTrace);
    }

    private static String safeMessage(Throwable failure) {
        return failure.getMessage() == null ? failure.getClass().getSimpleName() : failure.getMessage();
    }
}
