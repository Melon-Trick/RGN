package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.world.TopologyNode;
import fr.vriege.beyondthestar.navigation.world.TopologyPortal;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;

final class JavaConnectivityTest {
    private JavaConnectivityTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var nodes = List.of(
                new TopologyNode(1, new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4))),
                new TopologyNode(2, new Bounds3(new Vec3(4, 0, 0), new Vec3(8, 4, 4))),
                new TopologyNode(3, new Bounds3(new Vec3(8, 0, 0), new Vec3(12, 4, 4))));
        var start = new Vec3(1, 1, 1);
        var goal = new Vec3(11, 1, 1);
        try (var graph = sdk.connectivity()) {
            graph.rebuild(nodes, 0);
            var initial = graph.info();
            check(initial.nodeCount() == 3 && initial.portalCount() == 4, "native graph metadata");
            check(graph.nodes().equals(nodes), "node copies");
            check(graph.portals().size() == 4, "portal copies");
            check(graph.route(1, 3).nodes().equals(List.of(1L, 2L, 3L)), "forward");
            check(graph.route(3, 1).nodes().equals(List.of(3L, 2L, 1L)), "reverse");
            var retained = graph.route(start, goal);
            check(retained.equals(graph.route(1, 3)), "position and ID parity");
            try {
                graph.rebuild(List.of(nodes.getFirst(), nodes.getFirst()), 0);
                throw new AssertionError("duplicate accepted");
            } catch (NativeException expected) {
            }
            check(graph.info().equals(initial), "failure preserves generation");
            var portal = new TopologyPortal(1, 3, new Vec3(3, 2, 2), new Vec3(9, 2, 2), 2, -1L);
            check(new PathData.Portal(portal, 1).topology().equals(portal), "shared path portal abstraction");
            graph.rebuild(nodes, List.of(portal));
            check(graph.route(1, 3).portals().equals(List.of(portal)), "explicit portal payload");
            noPath(() -> graph.route(3, 1));
            graph.clear();
            noPath(() -> graph.route(1, 3));
            check(
                    retained.nodes().equals(List.of(1L, 2L, 3L)) && retained.generation() == initial.generation(),
                    "retained route");
        }
        try (var streaming = sdk.streaming(s -> s.memoryBudgetBytes(100000))) {
            for (var node : nodes)
                streaming.register(node.id(), node.bounds(), 1024, request -> {
                    throw new AssertionError("coarse route must not load");
                });
            var route = streaming.route(start, goal);
            check(route.nodes().equals(List.of(1L, 2L, 3L)), "unloaded chunk route");
            check(streaming.route(goal, start).nodes().equals(List.of(3L, 2L, 1L)), "unloaded reverse route");
            check(streaming.stats().loadCount() == 0 && streaming.stats().failedLoadCount() == 0, "no loaders invoked");
            streaming.unregister(2);
            noPath(() -> streaming.route(start, goal));
            check(route.nodes().size() == 3, "route before mutation stays intact");
        }
        System.out.println("Java connectivity contracts passed");
    }

    private static void noPath(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("unexpected path");
        } catch (NativeException expected) {
            check(expected.status() == NativeStatus.NO_PATH, "explicit no path");
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
