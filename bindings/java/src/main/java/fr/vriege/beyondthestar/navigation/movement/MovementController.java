package fr.vriege.beyondthestar.navigation.movement;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;

/**
 * Stateful follower that converts navigation intent into host-engine kinematic commands.
 *
 * <p>The controller does not move an actor. On each simulation update the host supplies observed
 * position, velocity, acceleration and orientation; the native follower returns desired direction,
 * velocity, acceleration, jerk, orientation and a local target. This feedback design tolerates
 * collisions, external forces and imperfect actuators because the next command uses what actually
 * happened rather than integrating an assumed state internally.</p>
 *
 * <p>A controller is intended for one logical agent and should be updated serially. Assigning a new
 * path resets the active follower state. {@link #clear()} releases references to the active path and
 * volume but keeps the controller reusable.</p>
 */
@SuppressWarnings("exports")
public final class MovementController extends NativeResource {
    @SuppressWarnings("unused")
    private NavigationPath retainedPath;

    @SuppressWarnings("unused")
    private NavigationVolume retainedVolume;

    /**
     * Infrastructure constructor used by the SDK facade.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @hidden
     */
    public MovementController(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /**
     * Follows the discrete points and speed recommendations of a path.
     *
     * <p>Use this lower-cost mode when a host locomotion system performs its own interpolation. For
     * curvature-aware continuous following, use {@link #setTrajectory(NavigationPath,
     * NavigationVolume, TrajectoryConfig)}.</p>
     *
     * @param path open path created by the same SDK instance
     * @throws NullPointerException if {@code path} is null
     * @throws IllegalArgumentException if it belongs to another SDK instance
     * @throws IllegalStateException if this controller or the path is closed
     * @throws NativeException if the native follower rejects the path
     */
    public void setPath(NavigationPath path) {
        Objects.requireNonNull(path, "path");
        requireSameLibrary(path);
        nativeFunctions().movementSetPath(handle(), handleOf(path));
        retainedPath = path;
        retainedVolume = null;
    }

    /**
     * Fits, validates and follows a continuous trajectory for the supplied path.
     *
     * <p>The trajectory is owned internally by the native controller. Java retains the source path
     * and volume for the assignment lifetime. Assign another route or call {@link #clear()} before
     * closing those resources.</p>
     *
     * @param path open discrete path
     * @param volume volume used for curve clearance validation
     * @param config trajectory fitting and repair limits
     * @throws NullPointerException if an argument is null
     * @throws IllegalArgumentException if a resource belongs to another SDK instance
     * @throws IllegalStateException if any resource is closed
     * @throws NativeException if fitting or assignment fails
     */
    public void setTrajectory(NavigationPath path, NavigationVolume volume, TrajectoryConfig config) {
        Objects.requireNonNull(path, "path");
        Objects.requireNonNull(volume, "volume");
        Objects.requireNonNull(config, "config");
        requireSameLibrary(path);
        requireSameLibrary(volume);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeConfig = NativeMemory.structure(arena, NativeMemory.TRAJECTORY_CONFIG_SIZE);
            NativeMemory.writeTrajectoryConfig(nativeConfig, config);
            nativeFunctions().movementSetTrajectory(handle(), handleOf(path), handleOf(volume), nativeConfig);
            retainedPath = path;
            retainedVolume = volume;
        }
    }

    /**
     * Produces the next kinematic command from the host's observed state.
     *
     * <p>{@code deltaTime} is measured in seconds and should match the host physics/navigation tick,
     * not an arbitrary render interpolation interval. The host should ignore vector fields when
     * {@link MovementCommand#valid()} is false. A command whose
     * {@link MovementCommand#reachedPathEnd()} is true may still contain a final target useful for
     * braking or alignment.</p>
     *
     * @param state latest measured physical state of the controlled actor
     * @param deltaTime positive time since the previous controller update, in seconds
     * @return immutable desired command for this update
     * @throws NullPointerException if {@code state} is null
     * @throws IllegalArgumentException if {@code deltaTime} is zero, negative or NaN
     * @throws IllegalStateException if this controller is closed
     * @throws NativeException if no valid update can be produced
     */
    public MovementCommand update(MovementState state, float deltaTime) {
        Objects.requireNonNull(state, "state");
        if (!Float.isFinite(deltaTime) || !(deltaTime > 0.0F)) {
            throw new IllegalArgumentException("deltaTime must be positive");
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeState = NativeMemory.structure(arena, NativeMemory.MOVEMENT_STATE_SIZE);
            MemorySegment command = NativeMemory.structure(arena, NativeMemory.MOVEMENT_COMMAND_SIZE);
            NativeMemory.writeMovementState(nativeState, state);
            nativeFunctions().movementUpdate(handle(), nativeState, deltaTime, command);
            return new MovementCommand(
                    NativeMemory.readVec3(command, NativeAbi.MovementCommand.DESIRED_DIRECTION),
                    NativeMemory.readVec3(command, NativeAbi.MovementCommand.DESIRED_VELOCITY),
                    NativeMemory.readVec3(command, NativeAbi.MovementCommand.DESIRED_ACCELERATION),
                    NativeMemory.readVec3(command, NativeAbi.MovementCommand.DESIRED_JERK),
                    NativeMemory.readVec3(command, NativeAbi.MovementCommand.DESIRED_FORWARD),
                    NativeMemory.readVec3(command, NativeAbi.MovementCommand.DESIRED_UP),
                    NativeMemory.readVec3(command, NativeAbi.MovementCommand.TARGET),
                    command.get(JAVA_FLOAT, NativeAbi.MovementCommand.DESIRED_SPEED),
                    command.get(JAVA_FLOAT, NativeAbi.MovementCommand.REMAINING_DISTANCE),
                    command.get(JAVA_LONG, NativeAbi.MovementCommand.PATH_POINT_INDEX),
                    command.get(JAVA_INT, NativeAbi.MovementCommand.REACHED_PATH_END) != 0,
                    command.get(JAVA_INT, NativeAbi.MovementCommand.VALID) != 0);
        }
    }

    /**
     * Clears the active route while preserving this controller's agent configuration.
     *
     * <p>After this method succeeds, paths/volumes previously assigned to the controller may be
     * closed independently. A later call to {@link #setPath(NavigationPath)} or
     * {@link #setTrajectory(NavigationPath, NavigationVolume, TrajectoryConfig)} reuses the native
     * controller.</p>
     *
     * @throws IllegalStateException if this controller is closed
     */
    public void clear() {
        nativeFunctions().movementClear(handle());
        retainedPath = null;
        retainedVolume = null;
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().movementDestroy(current);
    }

    @Override
    protected void afterClose() {
        retainedPath = null;
        retainedVolume = null;
    }
}
