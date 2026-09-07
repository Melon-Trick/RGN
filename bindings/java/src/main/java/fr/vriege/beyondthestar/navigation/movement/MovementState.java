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
 * @param support fresh physical contact observation from the simulation
 */
public record MovementState(
        Vec3 position, Vec3 velocity, Vec3 acceleration, Vec3 forward, Vec3 up, MovementSupport support) {
    /** Creates a state without a physical support observation.
     * @param position observed position
     * @param velocity observed velocity
     * @param acceleration observed acceleration
     * @param forward observed facing direction
     * @param up observed local up direction
     */
    public MovementState(Vec3 position, Vec3 velocity, Vec3 acceleration, Vec3 forward, Vec3 up) {
        this(position, velocity, acceleration, forward, up, MovementSupport.UNKNOWN);
    }
    /**
     * Validates that all vectors and the support observation are present.
     *
     * @throws NullPointerException if a vector or support is null
     */
    public MovementState {
        Objects.requireNonNull(position, "position");
        Objects.requireNonNull(velocity, "velocity");
        Objects.requireNonNull(acceleration, "acceleration");
        Objects.requireNonNull(forward, "forward");
        Objects.requireNonNull(up, "up");
        Objects.requireNonNull(support, "support");
    }

    /**
     * Creates a zero-velocity/acceleration state with default forward and up axes and unknown support.
     *
     * @param position world-space spawn/current position
     * @return stationary state facing {@link Vec3#FORWARD} with {@link Vec3#UP}
     */
    public static MovementState stationaryAt(Vec3 position) {
        return new MovementState(position, Vec3.ZERO, Vec3.ZERO, Vec3.FORWARD, Vec3.UP);
    }
}
