package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.Objects;

/** Announces whether a structured navigation-failure report was persisted successfully. */
public record NavigationFailureReportPublishedEvent(
        long sequence, String reportId, String destination, boolean persisted, String detail) implements PlatformEvent {
    public NavigationFailureReportPublishedEvent {
        if (sequence < 0L) {
            throw new IllegalArgumentException("sequence must not be negative");
        }
        reportId = Objects.requireNonNull(reportId, "reportId");
        destination = Objects.requireNonNullElse(destination, "");
        detail = Objects.requireNonNullElse(detail, "");
        if (reportId.isBlank()) {
            throw new IllegalArgumentException("reportId must not be blank");
        }
        if (persisted && destination.isBlank()) {
            throw new IllegalArgumentException("a persisted report requires a destination");
        }
    }
}
