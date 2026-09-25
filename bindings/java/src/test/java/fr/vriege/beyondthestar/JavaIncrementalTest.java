package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.ConnectivityCostMode;
import fr.vriege.beyondthestar.navigation.world.IncrementalAlgorithm;
import fr.vriege.beyondthestar.navigation.world.TopologyNode;
import fr.vriege.beyondthestar.navigation.world.TopologyPortal;
import java.util.List;

final class JavaIncrementalTest {
    private JavaIncrementalTest() {}

    static void run() {
        for (var algorithm : IncrementalAlgorithm.values()) run(algorithm);
    }

    private static void run(IncrementalAlgorithm algorithm) {
        var sdk = BeyondTheStars.loadDefault();
        var nodes = List.of(
                new TopologyNode(1, new Bounds3(Vec3.ZERO, new Vec3(1, 1, 1))),
                new TopologyNode(2, new Bounds3(new Vec3(1, 0, 0), new Vec3(2, 1, 1))),
                new TopologyNode(3, new Bounds3(new Vec3(2, 0, 0), new Vec3(3, 1, 1))));
        var graph = sdk.connectivity();
        try {
            graph.rebuild(nodes, 0);
            try (var planner = graph.incremental(s ->
                    s.algorithm(algorithm).maximumNodes(3).maximumPortals(4).maximumExpansions(1))) {
                check(planner.refresh(3).status() == PathResultStatus.SUCCESS, "admitted graph");
                var pending = planner.find(1);
                check(
                        pending.info().status() == PathResultStatus.BUDGET_EXCEEDED
                                && pending.route().isEmpty(),
                        "no partial route");
                var field = planner.flowField();
                for (int i = 0; i < 4 && field.info().status() == PathResultStatus.BUDGET_EXCEEDED; i++)
                    field = planner.flowField();
                check(
                        field.info().status() == PathResultStatus.SUCCESS
                                && field.entries().size() == 3,
                        "complete field");
                check(
                        field.entries().getFirst().next() == 2
                                && field.entries().getFirst().cost() == 2,
                        "flow values");
                check(field.entries().getFirst().direction().x() > 0, "flow direction");
                check(planner.find(1).route().orElseThrow().equals(graph.route(1, 3)), "native coarse parity");
                check(planner.info().expandedNodes() == 0, "cached source");
                graph.rebuild(nodes, List.of());
                check(planner.find(1).info().status() == PathResultStatus.STALE_VOLUME, "stale result");
                check(planner.flowField().entries().isEmpty(), "stale field withheld");
                check(field.entries().size() == 3, "independent old field");
                check(planner.refresh(3).status() == PathResultStatus.SUCCESS, "edited snapshot");
                var result = planner.find(1);
                for (int i = 0; i < 8 && result.info().status() == PathResultStatus.BUDGET_EXCEEDED; i++)
                    result = planner.find(1);
                check(
                        result.info().status() == PathResultStatus.NO_PATH
                                && result.route().isEmpty(),
                        "disconnect repair");
                graph.close();
                check(planner.find(3).route().orElseThrow().nodes().equals(List.of(3L)), "retained graph ownership");
            }
        } finally {
            graph.close();
        }
        try (var limitedGraph = sdk.connectivity()) {
            limitedGraph.rebuild(nodes, 0);
            try (var limited = limitedGraph.incremental(s -> s.maximumNodes(2))) {
                check(limited.refresh(3).status() == PathResultStatus.BUDGET_EXCEEDED, "snapshot quota");
            }
        }
        try (var weighted = sdk.connectivity()) {
            var a = Vec3.ZERO;
            var b = new Vec3(100, 0, 0);
            var c = new Vec3(1, 0, 0);
            var points = List.of(
                    new TopologyNode(1, new Bounds3(a, a)),
                    new TopologyNode(2, new Bounds3(b, b)),
                    new TopologyNode(3, new Bounds3(c, c)));
            var edges = List.of(
                    new TopologyPortal(1, 3, a, c, 10, 0),
                    new TopologyPortal(1, 2, a, b, 1, 0),
                    new TopologyPortal(2, 3, b, c, 1, 0));
            weighted.rebuild(points, edges);
            check(weighted.route(1, 3).nodes().equals(List.of(1L, 3L)), "default geometric objective");
            try (var retained = weighted.incremental(s -> s.algorithm(algorithm))) {
                check(retained.refresh(3).status() == PathResultStatus.SUCCESS, "weighted baseline");
                retained.find(1);
                weighted.rebuild(points, edges, ConnectivityCostMode.EXPLICIT);
                check(retained.find(1).info().status() == PathResultStatus.STALE_VOLUME, "cost mode generation");
                check(retained.refresh(3).status() == PathResultStatus.SUCCESS, "weighted refresh");
                var exact = retained.find(1).route().orElseThrow();
                check(exact.nodes().equals(List.of(1L, 2L, 3L)) && exact.estimatedCost() == 2, "native weighted route");
                check(retained.flowField().entries().getFirst().cost() == 2, "weighted flow field");
            }
        }
        System.out.println("Java incremental/flow contracts passed");
    }

    private static void check(boolean ok, String message) {
        if (!ok) throw new AssertionError(message);
    }
}
