package fr.vriege.beyondthestar.platform.minecraft.contract.movement;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/** One host-space route sample with the native corridor and speed envelope preserved. */
public record MovementRoutePoint(WorldVector position, double availableRadius, double recommendedSpeed) {
    public MovementRoutePoint {
        Objects.requireNonNull(position, "position");
        if (!Double.isFinite(availableRadius) || availableRadius < 0.0) {
            throw new IllegalArgumentException("availableRadius must be finite and nonnegative");
        }
        if (!Double.isFinite(recommendedSpeed) || recommendedSpeed < 0.0) {
            throw new IllegalArgumentException("recommendedSpeed must be finite and nonnegative");
        }
    }
}
