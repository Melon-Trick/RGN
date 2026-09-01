package fr.vriege.beyondthestar.platform.minecraft.contract.navigation;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

public record NavigationStatus(long requestId, NavigationPhase phase, WorldVector target, String detail) {
    public NavigationStatus {
        Objects.requireNonNull(phase, "phase");
        detail = Objects.requireNonNullElse(detail, "");
    }

    public static NavigationStatus idle() {
        return new NavigationStatus(0L, NavigationPhase.IDLE, null, "");
    }
}
