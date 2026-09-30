package fr.vriege.beyondthestar.navigation.world;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.planning.navigator.NativeNavigator;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.navigator.NavigationNavigator;
import fr.vriege.beyondthestar.navigation.scheduler.NavigationScheduler;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ConcurrentMap;

/**
 * Mutable assembly of active navigation volumes.
 *
 * <p>A world is a publication boundary rather than a query result. Streaming systems add completed
 * volumes, remove retired volumes, then capture immutable snapshots for AI work. The Java wrapper
 * retains every added volume so a native world never points at an object made unreachable by the
 * garbage collector. Removing a volume releases that Java retention after the native operation
 * succeeds.</p>
 *
 * <p>Coordinate world mutation and snapshot capture on the host side. Snapshots already captured
 * remain independent of later world membership changes.</p>
 */
@SuppressWarnings("exports")
public final class NavigationWorld extends NativeResource {
    /** Creates autonomous Volume navigation using the shared scheduler and optional modifiers.
     * Services are retained natively and may be closed before the navigator.
     * @param scheduler worker service
     * @param agent body and motion limits
     * @param controller follower configuration
     * @param modifiers optional live modifiers, null disables them
     * @return owned native navigator */
    public NavigationNavigator navigator(
            NavigationScheduler scheduler,
            AgentProfile agent,
            MovementControllerConfig controller,
            NavigationModifiers modifiers) {
        Objects.requireNonNull(scheduler);
        Objects.requireNonNull(agent);
        Objects.requireNonNull(controller);
        return withBorrowedHandle(world -> scheduler.borrow(
                nativeFunctions(),
                workers -> modifiers == null
                        ? NativeNavigator.create(
                                nativeFunctions(), world, workers, MemorySegment.NULL, agent, controller)
                        : modifiers.borrow(
                                nativeFunctions(),
                                changes -> NativeNavigator.create(
                                        nativeFunctions(), world, workers, changes, agent, controller))));
    }
    /** Creates autonomous navigation with native agent/controller defaults.
     * @param scheduler worker service
     * @return owned navigator */
    public NavigationNavigator navigator(NavigationScheduler scheduler) {
        return navigator(scheduler, AgentProfile.defaults(), MovementControllerConfig.defaults(), null);
    }

    private final ConcurrentMap<Long, NavigationVolume> volumes = new ConcurrentHashMap<>();

    /**
     * Infrastructure constructor used by the SDK facade.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @hidden
     */
    public NavigationWorld(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /**
     * Publishes a volume into this world.
     *
     * <p>Adding the same native identifier again follows native replacement/idempotency semantics;
     * Java retention is updated to the supplied object only after native success.</p>
     *
     * @param volume open volume created by the same SDK instance
     * @throws NullPointerException if {@code volume} is null
     * @throws IllegalArgumentException if it belongs to another SDK instance
     * @throws IllegalStateException if either resource is closed
     * @throws NativeException if native publication fails
     */
    public void addVolume(NavigationVolume volume) {
        Objects.requireNonNull(volume, "volume");
        long id = volume.id();
        nativeFunctions().world().worldAddVolume(handle(), handleOf(volume));
        volumes.put(id, volume);
    }

    /**
     * Removes the volume with the given process-local identifier.
     *
     * @param volumeId identifier returned by {@link NavigationVolume#id()}
     * @throws IllegalStateException if this world is closed
     * @throws NativeException if the identifier is unknown or removal fails
     */
    public void removeVolume(long volumeId) {
        nativeFunctions().world().worldRemoveVolume(handle(), volumeId);
        volumes.remove(volumeId);
    }

    /**
     * Captures a coherent immutable view of current world membership and volume state.
     *
     * <p>The snapshot receives strong Java references to currently published volumes. Close the
     * snapshot before closing those volumes, even after removing them from this mutable world.</p>
     *
     * @return an owned snapshot suitable for concurrent reads and scheduling
     * @throws IllegalStateException if this world is closed
     * @throws NativeException if capture cannot allocate or copy the required state
     */
    public NavigationSnapshot captureSnapshot() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment snapshot = nativeFunctions().world().worldCaptureSnapshot(handle(), arena);
            return new NavigationSnapshot(nativeFunctions(), snapshot, List.copyOf(volumes.values()));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().world().worldDestroy(current);
    }

    @Override
    protected void afterClose() {
        volumes.clear();
    }
}
