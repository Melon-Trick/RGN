package fr.vriege.beyondthestar.platform.minecraft.failure;

import java.io.IOException;

/** Persistence boundary for one immutable navigation-failure report. */
@FunctionalInterface
public interface FailureReportSink {
    /** Persists the report and returns a user-facing destination. */
    String persist(NavigationFailureReport report) throws IOException;
}
