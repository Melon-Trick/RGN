package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.internal.NativeTopology;
import fr.vriege.beyondthestar.navigation.coordination.MapfConfig;
import fr.vriege.beyondthestar.navigation.coordination.MapfJob;
import fr.vriege.beyondthestar.navigation.coordination.MapfSetup;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/** Native coarse graph with geometric or explicit directed portals. Serialize compound inspection
 * with rebuild/clear; each operation sees a native generation, but separate calls can see different
 * generations. Captured routes are independent values and survive replacement or closure. */
@SuppressWarnings("exports")
public final class NavigationConnectivity extends NativeResource {
    /** Infrastructure constructor.
     * @param runtime native runtime
     * @param handle owned graph
     * @hidden */
    public NavigationConnectivity(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /**
     * Creates an owned incremental service retaining this graph.
     *
     * @param configure fluent native limits
     * @return retained LPA* service */
    public IncrementalRoutes incremental(Consumer<IncrementalSetup> configure) {
        return incremental(IncrementalConfig.configure(configure));
    }
    /**
     * Creates an owned incremental service retaining this graph.
     *
     * @param config native limits
     * @return retained LPA* service */
    public IncrementalRoutes incremental(IncrementalConfig config) {
        try (var arena = Arena.ofConfined()) {
            var settings = NativeMemory.structure(arena, NativeAbi.IncrementalSettings.SIZE);
            settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_NODES, config.maximumNodes());
            settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_PORTALS, config.maximumPortals());
            settings.set(JAVA_LONG, NativeAbi.IncrementalSettings.MAXIMUM_EXPANSIONS, config.maximumExpansions());
            settings.set(
                    JAVA_INT,
                    NativeAbi.IncrementalSettings.ALGORITHM,
                    config.algorithm().ordinal());
            var out = arena.allocate(ADDRESS);
            nativeFunctions().incrementalCreate(handle(), settings, out);
            return new IncrementalRoutes(nativeFunctions(), out.get(ADDRESS, 0));
        }
    }

    /**
     * Creates a one-shot multi-agent CBS query retaining this graph.
     *
     * @param configure fluent CBS limits
     * @return native one-shot job */
    public MapfJob mapf(Consumer<MapfSetup> configure) {
        return mapf(MapfConfig.configure(configure));
    }
    /**
     * Creates a one-shot multi-agent CBS query retaining this graph.
     *
     * @param config CBS limits
     * @return native one-shot job */
    public MapfJob mapf(MapfConfig config) {
        return MapfJob.create(nativeFunctions(), this, config);
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().connectivityDestroy(current);
    }
    /** Rebuilds geometric adjacency from bounds, without loading chunk payloads.
     * @param nodes regions
     * @param maximumConnectionGap allowed gap */
    public void rebuild(List<TopologyNode> nodes, float maximumConnectionGap) {
        rebuild(nodes, List.of(), maximumConnectionGap, 0);
    }
    /** Rebuilds explicit directed topology; endpoints must belong to their nodes.
     * @param nodes regions
     * @param portals directed connections */
    public void rebuild(List<TopologyNode> nodes, List<TopologyPortal> portals) {
        rebuild(nodes, portals, 0, 1);
    }

    /** Publishes portals with an explicit objective interpretation.
     * @param nodes regions
     * @param portals directed connections with world-space endpoints
     * @param costs whether traversalCost supplements geometry or is already the complete cost
     */
    public void rebuild(List<TopologyNode> nodes, List<TopologyPortal> portals, ConnectivityCostMode costs) {
        rebuild(nodes, portals, 0, Objects.requireNonNull(costs) == ConnectivityCostMode.EXPLICIT ? 2 : 1);
    }

    private void rebuild(List<TopologyNode> input, List<TopologyPortal> connections, float gap, int mode) {
        var nodes = List.copyOf(input);
        var portals = List.copyOf(connections);
        try (var arena = Arena.ofConfined()) {
            var data = NativeMemory.structure(arena, NativeAbi.ConnectivityInput.SIZE);
            data.set(JAVA_FLOAT, NativeAbi.ConnectivityInput.MAXIMUM_CONNECTION_GAP, gap);
            data.set(JAVA_INT, NativeAbi.ConnectivityInput.MODE, mode);
            data.set(JAVA_LONG, NativeAbi.ConnectivityInput.NODE_COUNT, nodes.size());
            data.set(ADDRESS, NativeAbi.ConnectivityInput.NODES, NativeTopology.nodes(arena, nodes));
            if (mode != 0) {
                data.set(JAVA_LONG, NativeAbi.ConnectivityInput.PORTAL_COUNT, portals.size());
                data.set(ADDRESS, NativeAbi.ConnectivityInput.PORTALS, NativeTopology.portals(arena, portals));
            }
            nativeFunctions().connectivityRebuild(handle(), data);
        }
    }
    /** Clears native topology and advances its generation. */
    public void clear() {
        nativeFunctions().connectivityClear(handle());
    }
    /** Reads counters without copying geometry.
     * @return one generation's metadata */
    public TopologyInfo info() {
        try (var arena = Arena.ofConfined()) {
            var data = NativeMemory.structure(arena, NativeAbi.TopologyInfo.SIZE);
            nativeFunctions().connectivityGetInfo(handle(), data);
            return new TopologyInfo(
                    data.get(JAVA_LONG, NativeAbi.TopologyInfo.NODE_COUNT),
                    data.get(JAVA_LONG, NativeAbi.TopologyInfo.PORTAL_COUNT),
                    data.get(JAVA_LONG, NativeAbi.TopologyInfo.GENERATION));
        }
    }
    /** Copies registered nodes.
     * @return independent values */
    public List<TopologyNode> nodes() {
        long count = info().nodeCount();
        try (var arena = Arena.ofConfined()) {
            var data = arena.allocate(Math.multiplyExact(count, NativeAbi.TopologyNode.SIZE), 8);
            nativeFunctions().connectivityCopyNodes(handle(), 0, count, data);
            var result = new ArrayList<TopologyNode>(Math.toIntExact(count));
            for (long i = 0; i < count; i++) {
                long offset = i * NativeAbi.TopologyNode.SIZE;
                result.add(new TopologyNode(
                        data.get(JAVA_LONG, offset + NativeAbi.TopologyNode.ID),
                        NativeMemory.readBounds(data, offset + NativeAbi.TopologyNode.BOUNDS)));
            }
            return List.copyOf(result);
        }
    }
    /** Copies directed native portals.
     * @return independent values */
    public List<TopologyPortal> portals() {
        long count = info().portalCount();
        try (var arena = Arena.ofConfined()) {
            var data = arena.allocate(Math.multiplyExact(count, NativeAbi.TopologyPortal.SIZE), 8);
            nativeFunctions().connectivityCopyPortals(handle(), 0, count, data);
            return NativeTopology.portals(data, count);
        }
    }
    /** Routes between native node identities.
     * @param start source ID
     * @param goal target ID
     * @return independent coarse route */
    public CoarseRoute route(long start, long goal) {
        return NativeTopology.route(
                nativeFunctions(), arena -> nativeFunctions().connectivityRouteNodes(handle(), start, goal, arena));
    }
    /** Routes between positions using the native containing-region selection.
     * @param start source point
     * @param goal target point
     * @return independent coarse route */
    public CoarseRoute route(Vec3 start, Vec3 goal) {
        return NativeTopology.route(
                nativeFunctions(),
                arena -> nativeFunctions()
                        .connectivityRoutePoints(
                                handle(),
                                NativeTopology.point(arena, start),
                                NativeTopology.point(arena, goal),
                                arena));
    }
}
