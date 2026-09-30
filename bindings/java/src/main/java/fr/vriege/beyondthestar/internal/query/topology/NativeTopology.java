package fr.vriege.beyondthestar.internal.query.topology;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.navigation.world.CoarseRoute;
import fr.vriege.beyondthestar.navigation.world.TopologyNode;
import fr.vriege.beyondthestar.navigation.world.TopologyPortal;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.function.Function;

/** Shared native topology codecs. Portal prefixes also occur in complete Path data. */
public final class NativeTopology {
    private NativeTopology() {}

    public static MemorySegment point(Arena arena, Vec3 point) {
        var data = arena.allocate(NativeAbi.Size.VEC3, 4);
        NativeGeometry.writeVec3(data, 0, point);
        return data;
    }

    public static void portal(MemorySegment out, TopologyPortal portal) {
        out.set(JAVA_LONG, NativeAbi.TopologyPortal.FROM, portal.from());
        out.set(JAVA_LONG, NativeAbi.TopologyPortal.TO, portal.to());
        NativeGeometry.writeVec3(out, NativeAbi.TopologyPortal.EXIT, portal.exit());
        NativeGeometry.writeVec3(out, NativeAbi.TopologyPortal.ENTRY, portal.entry());
        out.set(JAVA_FLOAT, NativeAbi.TopologyPortal.TRAVERSAL_COST, portal.traversalCost());
        out.set(JAVA_LONG, NativeAbi.TopologyPortal.USER_DATA, portal.userData());
    }

    public static TopologyPortal portal(MemorySegment in) {
        return new TopologyPortal(
                in.get(JAVA_LONG, NativeAbi.TopologyPortal.FROM),
                in.get(JAVA_LONG, NativeAbi.TopologyPortal.TO),
                NativeGeometry.readVec3(in, NativeAbi.TopologyPortal.EXIT),
                NativeGeometry.readVec3(in, NativeAbi.TopologyPortal.ENTRY),
                in.get(JAVA_FLOAT, NativeAbi.TopologyPortal.TRAVERSAL_COST),
                in.get(JAVA_LONG, NativeAbi.TopologyPortal.USER_DATA));
    }

    public static MemorySegment nodes(Arena arena, List<TopologyNode> nodes) {
        var out = arena.allocate(Math.multiplyExact((long) nodes.size(), NativeAbi.TopologyNode.SIZE), 8);
        for (int i = 0; i < nodes.size(); i++) {
            var slot = out.asSlice((long) i * NativeAbi.TopologyNode.SIZE, NativeAbi.TopologyNode.SIZE);
            var node = nodes.get(i);
            slot.set(JAVA_LONG, NativeAbi.TopologyNode.ID, node.id());
            NativeGeometry.writeBounds(slot, NativeAbi.TopologyNode.BOUNDS, node.bounds());
        }
        return out;
    }

    public static MemorySegment portals(Arena arena, List<TopologyPortal> portals) {
        var out = arena.allocate(Math.multiplyExact((long) portals.size(), NativeAbi.TopologyPortal.SIZE), 8);
        for (int i = 0; i < portals.size(); i++)
            portal(
                    out.asSlice((long) i * NativeAbi.TopologyPortal.SIZE, NativeAbi.TopologyPortal.SIZE),
                    portals.get(i));
        return out;
    }

    public static List<TopologyPortal> portals(MemorySegment in, long count) {
        var result = new ArrayList<TopologyPortal>(Math.toIntExact(count));
        for (long i = 0; i < count; i++)
            result.add(portal(in.asSlice(i * NativeAbi.TopologyPortal.SIZE, NativeAbi.TopologyPortal.SIZE)));
        return List.copyOf(result);
    }

    public static CoarseRoute route(NativeFunctions runtime, Function<Arena, MemorySegment> create) {
        try (var arena = Arena.ofConfined()) {
            var handle = create.apply(arena);
            try {
                var info = NativeStructures.structure(arena, NativeAbi.CoarseRouteInfo.SIZE);
                runtime.topology().coarseRouteGetInfo(handle, info);
                long nodeCount = info.get(JAVA_LONG, NativeAbi.CoarseRouteInfo.NODE_COUNT),
                        portalCount = info.get(JAVA_LONG, NativeAbi.CoarseRouteInfo.PORTAL_COUNT);
                var nodes = arena.allocate(Math.multiplyExact(nodeCount, Long.BYTES), 8);
                var portals = arena.allocate(Math.multiplyExact(portalCount, NativeAbi.TopologyPortal.SIZE), 8);
                runtime.topology().coarseRouteCopyNodes(handle, 0, nodeCount, nodes);
                runtime.topology().coarseRouteCopyPortals(handle, 0, portalCount, portals);
                var ids = new ArrayList<Long>(Math.toIntExact(nodeCount));
                for (long i = 0; i < nodeCount; i++) ids.add(nodes.get(JAVA_LONG, i * Long.BYTES));
                return new CoarseRoute(
                        ids,
                        portals(portals, portalCount),
                        info.get(JAVA_FLOAT, NativeAbi.CoarseRouteInfo.ESTIMATED_COST),
                        info.get(JAVA_LONG, NativeAbi.CoarseRouteInfo.GENERATION));
            } finally {
                runtime.topology().coarseRouteDestroy(handle);
            }
        }
    }
}
