package fr.vriege.beyondthestar.navigation.coordination;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_DOUBLE;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.execution.SerializedNativeJob;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.motion.schedule.NativeTimedPoints;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.NavigationConnectivity;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.Objects;

/** One-shot native CBS job. Holds the native graph after its Java owner closes.
 * Add agents, execute, copy the result. Cancel may run from another thread; other operations
 * are serialized. Fine terrain/body execution still needs a domain adapter. */
@SuppressWarnings("exports")
public final class MapfJob extends SerializedNativeJob {

    private MapfJob(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /**
     * Infrastructure factory.
     * @param functions runtime
     * @param graph graph
     * @param config limits
     * @return job
     * @hidden
     */
    public static MapfJob create(NativeFunctions functions, NavigationConnectivity graph, MapfConfig config) {
        Objects.requireNonNull(config);
        return graph.borrow(
                functions,
                source -> NativeHandles.create(
                        arena -> {
                            var settings = NativeStructures.structure(arena, NativeAbi.MapfSettings.SIZE);
                            settings.set(JAVA_LONG, NativeAbi.MapfSettings.MAXIMUM_AGENTS, config.maximumAgents());
                            settings.set(JAVA_LONG, NativeAbi.MapfSettings.MAXIMUM_NODES, config.maximumNodes());
                            settings.set(JAVA_LONG, NativeAbi.MapfSettings.MAXIMUM_PORTALS, config.maximumPortals());
                            settings.set(
                                    JAVA_LONG, NativeAbi.MapfSettings.MAXIMUM_TIME_STEPS, config.maximumTimeSteps());
                            settings.set(
                                    JAVA_LONG,
                                    NativeAbi.MapfSettings.MAXIMUM_HIGH_LEVEL_NODES,
                                    config.maximumHighLevelNodes());
                            settings.set(
                                    JAVA_LONG,
                                    NativeAbi.MapfSettings.MAXIMUM_LOW_LEVEL_STATES,
                                    config.maximumLowLevelStates());
                            settings.set(
                                    JAVA_LONG, NativeAbi.MapfSettings.MAXIMUM_EXPANSIONS, config.maximumExpansions());
                            settings.set(
                                    JAVA_LONG,
                                    NativeAbi.MapfSettings.MAXIMUM_RETAINED_STEPS,
                                    config.maximumRetainedSteps());
                            settings.set(
                                    JAVA_DOUBLE, NativeAbi.MapfSettings.TIME_STEP_SECONDS, config.timeStepSeconds());
                            var output = arena.allocate(ADDRESS);
                            functions.mapf().mapfCreate(source, settings, output);
                            return output.get(ADDRESS, 0);
                        },
                        value -> new MapfJob(functions, value),
                        functions.mapf()::mapfDestroy));
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().mapf().mapfDestroy(value);
    }

    /**
     * Adds a uniquely identified agent before execution.
     *
     * @param agent unique owner and body
     * @return this job
     */
    public MapfJob add(MapfAgent agent) {
        Objects.requireNonNull(agent);
        return exclusive(value -> {
            try (var arena = Arena.ofConfined()) {
                var input = arena.allocate(NativeAbi.MapfAgent.SIZE, 8);
                input.set(JAVA_LONG, NativeAbi.MapfAgent.ID, agent.id());
                input.set(JAVA_LONG, NativeAbi.MapfAgent.START, agent.start());
                input.set(JAVA_LONG, NativeAbi.MapfAgent.GOAL, agent.goal());
                input.set(JAVA_FLOAT, NativeAbi.MapfAgent.RADIUS, agent.radius());
                input.set(JAVA_FLOAT, NativeAbi.MapfAgent.MAXIMUM_SPEED, agent.maximumSpeed());
                nativeFunctions().mapf().mapfAdd(value, input);
                return this;
            }
        });
    }
    /** Synchronous native execution. Zero disables the deadline, work quotas remain.
     *
     * @param timeoutSeconds duration cap
     * @return diagnostics */
    public MapfInfo execute(double timeoutSeconds) {
        if (!Double.isFinite(timeoutSeconds) || timeoutSeconds < 0)
            throw new IllegalArgumentException("invalid timeout");
        return exclusive(value -> {
            nativeFunctions().mapf().mapfExecute(value, timeoutSeconds);
            return readInfo(value);
        });
    }
    /** Cooperatively interrupts native search; safe while execute is running. */
    public void cancel() {
        withBorrowedHandle(value -> {
            nativeFunctions().mapf().mapfCancel(value);
            return null;
        });
    }
    /**
     * Returns diagnostics after the native query completes.
     *
     * @return completed native diagnostics
     */
    public MapfInfo info() {
        return exclusive(this::readInfo);
    }

    private MapfInfo readInfo(MemorySegment value) {
        try (var arena = Arena.ofConfined()) {
            var data = NativeStructures.structure(arena, NativeAbi.MapfInfo.SIZE);
            nativeFunctions().mapf().mapfInfo(value, data);
            return new MapfInfo(
                    PathResultStatus.values()[data.get(JAVA_INT, NativeAbi.MapfInfo.STATUS)],
                    data.get(JAVA_LONG, NativeAbi.MapfInfo.GENERATION),
                    data.get(JAVA_LONG, NativeAbi.MapfInfo.HIGH_LEVEL_NODES),
                    data.get(JAVA_LONG, NativeAbi.MapfInfo.EXPANDED_STATES),
                    data.get(JAVA_LONG, NativeAbi.MapfInfo.CONFLICTS),
                    data.get(JAVA_LONG, NativeAbi.MapfInfo.ROUTE_COUNT),
                    data.get(JAVA_DOUBLE, NativeAbi.MapfInfo.SUM_ARRIVAL_SECONDS));
        }
    }
    /** Copies the immutable result. Compare its generation with the live graph before execution.
     * @return independent routes, including waiting and goal dwell */
    public MapfResult result() {
        return exclusive(value -> {
            var info = readInfo(value);
            var routes = new ArrayList<MapfRoute>(Math.toIntExact(info.routeCount()));
            try (var arena = Arena.ofConfined()) {
                for (long i = 0; i < info.routeCount(); ++i) {
                    var data = NativeStructures.structure(arena, NativeAbi.MapfRouteInfo.SIZE);
                    nativeFunctions().mapf().mapfRouteInfo(value, i, data);
                    long count = data.get(JAVA_LONG, NativeAbi.MapfRouteInfo.POINT_COUNT);
                    var points = arena.allocate(Math.multiplyExact(count, NativeAbi.TimedPoint.SIZE), 8);
                    nativeFunctions().mapf().mapfCopyPoints(value, i, 0, count, points);
                    var copy = NativeTimedPoints.read(points, count);
                    long stepCount = data.get(JAVA_LONG, NativeAbi.MapfRouteInfo.STEP_COUNT);
                    var steps = arena.allocate(Math.multiplyExact(stepCount, NativeAbi.MapfStep.SIZE), 8);
                    nativeFunctions().mapf().mapfCopySteps(value, i, 0, stepCount, steps);
                    var schedule = new ArrayList<MapfStep>(Math.toIntExact(stepCount));
                    for (long j = 0; j < stepCount; ++j) {
                        var step = steps.asSlice(j * NativeAbi.MapfStep.SIZE, NativeAbi.MapfStep.SIZE);
                        schedule.add(new MapfStep(
                                step.get(JAVA_LONG, NativeAbi.MapfStep.FROM),
                                step.get(JAVA_LONG, NativeAbi.MapfStep.TO),
                                step.get(JAVA_LONG, NativeAbi.MapfStep.PORTAL_INDEX),
                                step.get(JAVA_DOUBLE, NativeAbi.MapfStep.BEGIN_SECONDS),
                                step.get(JAVA_DOUBLE, NativeAbi.MapfStep.END_SECONDS)));
                    }
                    routes.add(new MapfRoute(
                            data.get(JAVA_LONG, NativeAbi.MapfRouteInfo.AGENT),
                            data.get(JAVA_DOUBLE, NativeAbi.MapfRouteInfo.ARRIVAL_SECONDS),
                            copy,
                            schedule));
                }
            }
            return new MapfResult(info, routes);
        });
    }
}
