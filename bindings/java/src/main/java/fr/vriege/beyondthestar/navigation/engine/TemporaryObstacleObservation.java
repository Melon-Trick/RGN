package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Bounds3;
import java.util.Objects;

/**
 * Host observation consumed by native stationary-obstacle promotion.
 *
 * @param id stable nonzero host identity
 * @param bounds current world-space bounds
 * @param speed observed world-space speed per second
 * @param deltaSeconds non-negative observation interval
 * @param enabled whether the obstacle still exists
 */
public record TemporaryObstacleObservation(long id, Bounds3 bounds, float speed, float deltaSeconds, boolean enabled) {
    /** Validates identity, bounds, speed and observation time. */
    public TemporaryObstacleObservation {
        Objects.requireNonNull(bounds, "bounds");
        if (id == 0L) {
            throw new IllegalArgumentException("id must be non-zero");
        }
        if (!Float.isFinite(speed) || speed < 0.0F) {
            throw new IllegalArgumentException("speed must be finite and non-negative");
        }
        if (!Float.isFinite(deltaSeconds) || deltaSeconds < 0.0F) {
            throw new IllegalArgumentException("deltaSeconds must be finite and non-negative");
        }
    }
}
