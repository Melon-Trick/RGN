package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationQueryDiagnostics;
import java.util.Objects;

/** Publishes bounded visual evidence for one completed native ground-navmesh query. */
public record NavigationQueryDiagnosticsEvent(long sequence, NavigationQueryDiagnostics diagnostics)
        implements PlatformEvent {
    public NavigationQueryDiagnosticsEvent {
        Objects.requireNonNull(diagnostics, "diagnostics");
    }
}
