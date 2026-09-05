package fr.vriege.beyondthestar.platform.minecraft.event.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationCorridorMesh;
import fr.vriege.beyondthestar.platform.minecraft.event.PlatformEvent;
import java.util.List;

/** Publishes query-owned topology independently of optional last-query debug snapshots. */
public record NavigationCorridorEvent(long sequence, long requestId, List<NavigationCorridorMesh> corridors)
        implements PlatformEvent {
    public NavigationCorridorEvent {
        corridors = List.copyOf(corridors);
    }
}
