package fr.vriege.rgn.navigation.engine;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.movement.MovementCommand;
import fr.vriege.rgn.navigation.movement.MovementProgress;
import fr.vriege.rgn.runtime.NativeStatus;
import java.util.Objects;

/**
 * One host update emitted by a navigation engine agent.
 *
 * @param requestId active request identifier, or zero while idle
 * @param state high-level agent lifecycle state
 * @param pathStatus latest route or execution status, including native physical-action timeouts
 * @param movement motion intent to apply in the host
 * @param destination active destination
 * @param segmentIndex zero-based active route segment
 * @param segmentCount total route segments
 * @param traversingTransition whether a semantic traversal action is active
 * @param progress native route-progress classification for the engine-owned controller
 */
public record NavigationEngineFrame(
        long requestId,
        NavigationEngineAgentState state,
        NativeStatus pathStatus,
        MovementCommand movement,
        Vec3 destination,
        long segmentIndex,
        long segmentCount,
        boolean traversingTransition,
        MovementProgress progress) {
    /** Validates all required frame values. */
    public NavigationEngineFrame {
        Objects.requireNonNull(state, "state");
        Objects.requireNonNull(pathStatus, "pathStatus");
        Objects.requireNonNull(movement, "movement");
        Objects.requireNonNull(destination, "destination");
        Objects.requireNonNull(progress, "progress");
    }
}
