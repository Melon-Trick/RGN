package fr.vriege.beyondthestar.internal.planning.navigator;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeCallbackOwner;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.motion.control.NativeControllerCodec;
import fr.vriege.beyondthestar.internal.motion.profile.NativeAgentProfileCodec;
import fr.vriege.beyondthestar.internal.motion.trajectory.NativeSmoothingStrategy;
import fr.vriege.beyondthestar.internal.planning.modifiers.NativeModifiers;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveConfig;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveEvent;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveEventType;
import fr.vriege.beyondthestar.navigation.navigator.NavigationMoveState;
import fr.vriege.beyondthestar.navigation.navigator.NavigationNavigator;
import fr.vriege.beyondthestar.navigation.navigator.NavigatorOutput;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;

/** Shared transport; autonomous orchestration stays native. */
public final class NativeNavigator {
    private NativeNavigator() {}

    public static NavigationNavigator create(
            NativeFunctions functions,
            MemorySegment world,
            MemorySegment scheduler,
            MemorySegment modifiers,
            AgentProfile agent,
            MovementControllerConfig controller) {
        try (var strategy =
                new NativeSmoothingStrategy(functions, controller.motionPlan().smoothing())) {
            return NativeHandles.create(
                    arena -> {
                        var profile = NativeStructures.structure(arena, NativeAbi.Size.AGENT_PROFILE);
                        var config = NativeStructures.structure(arena, NativeAbi.Size.CONTROLLER_CONFIG);
                        NativeAgentProfileCodec.writeAgentProfile(arena, profile, agent);
                        NativeControllerCodec.writeControllerConfig(config, controller);
                        strategy.attachController(config);
                        return functions
                                .navigator()
                                .navigatorCreate(world, scheduler, modifiers, profile, config, arena);
                    },
                    handle -> new NavigationNavigator(functions, handle),
                    functions.navigator()::navigatorDestroy);
        }
    }

    public static MemorySegment settings(Arena arena, NavigationMoveConfig config, MemorySegment query) {
        var out = NativeStructures.structure(arena, NativeAbi.NavigationMoveSettings.SIZE);
        out.set(ADDRESS, NativeAbi.NavigationMoveSettings.QUERY, query);
        out.set(ADDRESS, NativeAbi.NavigationMoveSettings.USAGE, NativeModifiers.usage(arena, config.usage()));
        out.set(JAVA_FLOAT, NativeAbi.NavigationMoveSettings.MAXIMUM_INTER_VOLUME_GAP, config.maximumInterVolumeGap());
        out.set(JAVA_FLOAT, NativeAbi.NavigationMoveSettings.ARRIVAL_DISTANCE, config.arrivalDistance());
        out.set(
                JAVA_FLOAT,
                NativeAbi.NavigationMoveSettings.TRACKED_TARGET_REPATH_DISTANCE,
                config.trackedTargetRepathDistance());
        out.set(JAVA_FLOAT, NativeAbi.NavigationMoveSettings.REPLAN_CHECK_INTERVAL, config.replanCheckInterval());
        out.set(JAVA_INT, NativeAbi.NavigationMoveSettings.QUERY_PRIORITY, config.queryPriority());
        out.set(JAVA_LONG, NativeAbi.NavigationMoveSettings.MAXIMUM_REPLANS, config.maximumReplans());
        out.set(JAVA_LONG, NativeAbi.NavigationMoveSettings.MAXIMUM_QUERY_RUNTIME_MS, config.maximumQueryRuntimeMs());
        return out;
    }

    public static NavigatorOutput update(
            NativeFunctions functions, MemorySegment owner, MovementState state, float deltaTime) {
        return NativeCallbackOwner.invokeChecked(() -> {
            try (var arena = Arena.ofConfined()) {
                var observation = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                NativeControllerCodec.writeMovementState(observation, state);
                var output = NativeStructures.structure(arena, NativeAbi.NavigatorOutput.SIZE);
                functions.navigator().navigatorUpdate(owner, observation, deltaTime, output);
                return new NavigatorOutput(
                        NavigationMoveState.values()[output.get(JAVA_INT, NativeAbi.NavigatorOutput.STATE)],
                        output.get(JAVA_LONG, NativeAbi.NavigatorOutput.REQUEST),
                        NativeControllerCodec.readMovementCommand(output, NativeAbi.NavigatorOutput.MOVEMENT),
                        NativeGeometry.readVec3(output, NativeAbi.NavigatorOutput.DESTINATION),
                        output.get(JAVA_LONG, NativeAbi.NavigatorOutput.DESTINATIONS_REMAINING),
                        output.get(JAVA_LONG, NativeAbi.NavigatorOutput.REPLAN_COUNT));
            }
        });
    }

    public static List<NavigationMoveEvent> drain(NativeFunctions functions, MemorySegment owner) {
        try (var arena = Arena.ofConfined()) {
            var events = functions.navigator().navigatorDrainEvents(owner, arena);
            try {
                var count = arena.allocate(JAVA_LONG);
                functions.navigator().navigatorEventsCount(events, count);
                int size = Math.toIntExact(count.get(JAVA_LONG, 0));
                var list = new ArrayList<NavigationMoveEvent>(size);
                var event = arena.allocate(NativeAbi.NavigationMoveEvent.SIZE, JAVA_LONG.byteAlignment());
                for (int i = 0; i < size; ++i) {
                    functions.navigator().navigatorEvent(events, i, event);
                    final int index = i;
                    String message = NativeHandles.name(
                            events,
                            (h, out, capacity, n) ->
                                    functions.navigator().navigatorEventMessage(h, index, out, capacity, n));
                    list.add(new NavigationMoveEvent(
                            NavigationMoveEventType.values()[event.get(JAVA_INT, NativeAbi.NavigationMoveEvent.TYPE)],
                            event.get(JAVA_LONG, NativeAbi.NavigationMoveEvent.REQUEST),
                            PathResultStatus.values()[event.get(JAVA_INT, NativeAbi.NavigationMoveEvent.PATH_STATUS)],
                            NativeGeometry.readVec3(event, NativeAbi.NavigationMoveEvent.DESTINATION),
                            message));
                }
                return List.copyOf(list);
            } finally {
                functions.navigator().navigatorEventsDestroy(events);
            }
        }
    }
}
