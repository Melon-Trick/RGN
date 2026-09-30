package fr.vriege.beyondthestar.navigation.navigator;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.planning.navigator.NativeNavigator;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.function.BiConsumer;
import java.util.function.Consumer;

/** Native asynchronous Volume navigation with retained world/scheduler/modifier services.
 * One gameplay owner calls update using observed state. Closing service handles does not stop this owner.
 * Search callbacks may run on native workers; their failures are reported through lifecycle events.
 */
@SuppressWarnings("exports")
public final class NavigationNavigator extends NativeResource {
    /** Infrastructure constructor.
     * @param functions runtime
     * @param handle owned navigator
     * @hidden */
    public NavigationNavigator(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Submits one destination.
     * @param position observed start
     * @param destination goal
     * @param config request policy
     * @return request identity */
    public long moveTo(Vec3 position, Vec3 destination, NavigationMoveConfig config) {
        return request(0, position, List.of(destination), config);
    }
    /** Submits one destination with native defaults.
     * @param position observed start
     * @param destination goal
     * @return request identity */
    public long moveTo(Vec3 position, Vec3 destination) {
        return moveTo(position, destination, NavigationMoveConfig.defaults());
    }
    /** Configures one destination.
     * @param position observed start
     * @param destination goal
     * @param configure request builder
     * @return request identity */
    public long moveTo(Vec3 position, Vec3 destination, Consumer<NavigationMoveSetup> configure) {
        return moveTo(position, destination, NavigationMoveConfig.configure(configure));
    }
    /** Submits an ordered itinerary.
     * @param position observed start
     * @param destinations ordered goals
     * @param config request policy
     * @return request identity */
    public long moveThrough(Vec3 position, List<Vec3> destinations, NavigationMoveConfig config) {
        return request(1, position, List.copyOf(destinations), config);
    }
    /** Configures an ordered itinerary.
     * @param position observed start
     * @param destinations ordered goals
     * @param configure request builder
     * @return request identity */
    public long moveThrough(Vec3 position, List<Vec3> destinations, Consumer<NavigationMoveSetup> configure) {
        return moveThrough(position, destinations, NavigationMoveConfig.configure(configure));
    }
    /** Tracks a target, holding when reached until it moves.
     * @param position observed start
     * @param target initial goal
     * @param config request policy
     * @return request identity */
    public long track(Vec3 position, Vec3 target, NavigationMoveConfig config) {
        return request(2, position, List.of(target), config);
    }
    /** Configures target tracking.
     * @param position observed start
     * @param target initial goal
     * @param configure request builder
     * @return request identity */
    public long track(Vec3 position, Vec3 target, Consumer<NavigationMoveSetup> configure) {
        return track(position, target, NavigationMoveConfig.configure(configure));
    }

    private long request(int kind, Vec3 position, List<Vec3> destinations, NavigationMoveConfig config) {
        return withBorrowedHandle(owner -> NativeQueries.submit(nativeFunctions(), config.query(), (query, arena) -> {
            var output = arena.allocate(JAVA_LONG);
            nativeFunctions()
                    .navigator()
                    .navigatorRequest(
                            owner,
                            kind,
                            NativeGeometry.writeVec3List(arena, List.of(position)),
                            NativeGeometry.writeVec3List(arena, destinations),
                            destinations.size(),
                            NativeNavigator.settings(arena, config, query),
                            output);
            return output.get(JAVA_LONG, 0);
        }));
    }
    /** Updates a tracked target.
     * @param target desired goal
     * @return native acceptance */
    public boolean updateTrackedTarget(Vec3 target) {
        return point(Objects.requireNonNull(target), nativeFunctions().navigator()::navigatorUpdateTarget);
    }
    /** Appends to an active itinerary.
     * @param destination next goal
     * @return native acceptance */
    public boolean appendDestination(Vec3 destination) {
        return point(Objects.requireNonNull(destination), nativeFunctions().navigator()::navigatorAppendDestination);
    }
    /** Sets or clears independent look steering.
     * @param target look position, null clears it
     * @return native acceptance */
    public boolean setLookTarget(Vec3 target) {
        return point(target, nativeFunctions().navigator()::navigatorLookTarget);
    }

    @FunctionalInterface
    private interface PointOperation {
        void apply(MemorySegment owner, MemorySegment point, MemorySegment accepted);
    }

    private boolean point(Vec3 point, PointOperation operation) {
        try (var arena = Arena.ofConfined()) {
            var vector = point == null ? MemorySegment.NULL : NativeGeometry.writeVec3List(arena, List.of(point));
            return decision((owner, accepted) -> operation.apply(owner, vector, accepted));
        }
    }

    private boolean decision(BiConsumer<MemorySegment, MemorySegment> operation) {
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var accepted = arena.allocate(JAVA_INT);
                operation.accept(owner, accepted);
                return accepted.get(JAVA_INT, 0) != 0;
            }
        });
    }
    /** Stops movement as completed.
     * @return native acceptance */
    public boolean stop() {
        return decision(nativeFunctions().navigator()::navigatorStop);
    }
    /** Cancels active movement.
     * @return whether cancellation was accepted */
    public boolean cancel() {
        return decision(nativeFunctions().navigator()::navigatorCancel);
    }
    /** Returns to idle and clears queued events/destinations. */
    public void reset() {
        nativeFunctions().navigator().navigatorReset(handle());
    }
    /** Advances orchestration with observed host motion; does not integrate a body.
     * @param state observed state
     * @param deltaTime positive elapsed simulation seconds
     * @return desired motion and lifecycle */
    public NavigatorOutput update(MovementState state, float deltaTime) {
        return withBorrowedHandle(owner -> NativeNavigator.update(nativeFunctions(), owner, state, deltaTime));
    }
    /** Reads lifecycle without advancing simulation.
     * @return native state and request */
    public NavigatorInfo info() {
        try (var arena = Arena.ofConfined()) {
            var output = NativeStructures.structure(arena, NativeAbi.NavigatorInfo.SIZE);
            nativeFunctions().navigator().navigatorInfo(handle(), output);
            return new NavigatorInfo(
                    NavigationMoveState.values()[output.get(JAVA_INT, NativeAbi.NavigatorInfo.STATE)],
                    output.get(JAVA_LONG, NativeAbi.NavigatorInfo.REQUEST));
        }
    }
    /** Drains ordered lifecycle notifications into independent immutable values.
     * @return all events since the preceding drain/reset/request */
    public List<NavigationMoveEvent> drainEvents() {
        return NativeNavigator.drain(nativeFunctions(), handle());
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().navigator().navigatorDestroy(current);
    }
}
