package fr.vriege.beyondthestar.navigation.movement;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.Objects;

/**
 * Current physical state observed by the host simulation.
 *
 * <p>Velocity is world units per second, acceleration is world units per second squared, and
 * orientation vectors should be finite and normalized. The SDK preserves the host coordinate
 * convention and does not assume that {@link Vec3#UP} matches the current world's gravity.</p>
 *
 * @param position observed world-space position
 * @param velocity observed world-space linear velocity
 * @param acceleration observed world-space linear acceleration
 * @param forward observed normalized facing direction
 * @param up observed normalized local up direction
 */
public record MovementState(Vec3 position, Vec3 velocity, Vec3 acceleration, Vec3 forward, Vec3 up) {
    /**
     * Validates that every vector reference is present.
     *
     * @throws NullPointerException if any vector is null
     */
    public MovementState {
        Objects.requireNonNull(position, "position");
        Objects.requireNonNull(velocity, "velocity");
        Objects.requireNonNull(acceleration, "acceleration");
        Objects.requireNonNull(forward, "forward");
        Objects.requireNonNull(up, "up");
    }

    /**
     * Creates a zero-velocity/acceleration state with default forward and up axes.
     *
     * @param position world-space spawn/current position
     * @return stationary state facing {@link Vec3#FORWARD} with {@link Vec3#UP}
     */
    public static MovementState stationaryAt(Vec3 position) {
        return new MovementState(position, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP);
    }
}
