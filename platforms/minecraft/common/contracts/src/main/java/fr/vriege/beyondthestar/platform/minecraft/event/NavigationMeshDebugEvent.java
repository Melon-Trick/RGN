package fr.vriege.beyondthestar.platform.minecraft.event;

import fr.vriege.beyondthestar.platform.minecraft.contract.NavigationMeshDebugSnapshot;
import java.util.Objects;

/** Publishes a native navmesh rendering snapshot for one navigation request. */
public record NavigationMeshDebugEvent(long sequence, long requestId, NavigationMeshDebugSnapshot snapshot)
        implements PlatformEvent {
    public NavigationMeshDebugEvent {
        Objects.requireNonNull(snapshot, "snapshot");
    }
}
