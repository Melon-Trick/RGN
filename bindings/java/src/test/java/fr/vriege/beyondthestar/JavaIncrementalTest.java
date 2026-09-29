package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.ConnectivityCostMode;
import fr.vriege.beyondthestar.navigation.world.IncrementalAlgorithm;
import fr.vriege.beyondthestar.navigation.world.TopologyNode;
import fr.vriege.beyondthestar.navigation.world.TopologyPortal;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.List;

final class JavaIncrementalTest {
    private JavaIncrementalTest() {}

    static void run() {
        for (var algorithm :
                new IncrementalAlgorithm[] {IncrementalAlgorithm.REVERSE_LPA, IncrementalAlgorithm.D_STAR_LITE})
            run(algorithm);
    }

    // Deliberately close while the Engine still retains the native owner.
    @SuppressWarnings("try")
    private static void fineRoutes(BeyondTheStars sdk, IncrementalAlgorithm algorithm) {
        for (boolean flow : new boolean[] {false, true}) {
            try (var engine = sdk.createNavigationEngine();
                    var routes = sdk.domainRoutes(c -> c.algorithm(algorithm), flow)) {
                engine.buildVolume(
                        new TriangleMesh(new float[0]),
                        VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)), 1));
                engine.buildVolume(
                        new TriangleMesh(new float[0]),
                        VolumeConfig.defaults(new Bounds3(new Vec3(3, 0, 0), new Vec3(7, 4, 4)), 1));
                try (var agent = engine.agent(c -> c.flight().radius(.1F).incremental(routes))) {
                    agent.navigate(new Vec3(.5F, 1.5F, 1.5F), new Vec3(6.5F, 1.5F, 1.5F));
                    check(
                            routes.info().status() == PathResultStatus.SUCCESS
                                    && routes.info().nodeCount() >= 2,
                            "Engine must consume retained fine routing through the builder");
                    routes.clear();
                    check(routes.info().generation() == 0, "explicit context reset");
                    // Engine retains the native context independently of its Java owner.
                    routes.close();
                    agent.navigate(new Vec3(6.5F, 1.5F, 1.5F), new Vec3(.5F, 1.5F, 1.5F));
                    agent.clearIncremental();
                    agent.flowField(c -> c.algorithm(algorithm));
                    agent.navigate(new Vec3(.5F, 1.5F, 1.5F), new Vec3(6.5F, 1.5F, 1.5F));
                }
            }
        }
    }

    private static void internalRoutes(BeyondTheStars sdk, IncrementalAlgorithm algorithm) {
        var start = new Vec3(.5F, .5F, .5F);
        var goal = new Vec3(6.5F, 5.5F, 4.5F);
        var query = PathQuery.between(
                start, goal, c -> c.algorithm(SearchAlgorithm.DIJKSTRA).radius(.1F));
        var config = VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1);
        for (boolean flow : new boolean[] {false, true}) {
            try (var budget = sdk.retainedMemoryBudget(8 * 1024 * 1024);
                    var volume = sdk.createVolume(config);
                    var provider = volume.captureProvider();
                    var retained =
                            provider.incremental(c -> c.algorithm(algorithm).memoryBudget(budget), flow)) {
                try (var expected = provider.findPath(query);
                        var actual = retained.findPath(query)) {
                    check(expected.info().cost() == actual.info().cost(), "fine Java cost agrees with full search");
                }
                check(retained.info().nodeCount() == 512, "internal field contains terrain states");
                check(retained.flowField(query).entries().size() == 512, "fine field transport shares native entries");
                for (var entry : retained.flowField(query).entries())
                    check(
                            entry.position().x() >= .5F && entry.position().x() <= 7.5F,
                            "native flow origins survive ABI transport");
                long retainedBytes = budget.info().usedBytes();
                check(retainedBytes > 0, "fine native storage must be charged through the Java builder");
                try (var copy = retained.copy();
                        var path = copy.findPath(query)) {
                    check(budget.info().usedBytes() > retainedBytes, "copy charges its independent mutable states");
                    check(
                            path.pointCount() > 1 && copy.info().expandedNodes() == 0,
                            "copied Java context preserves computed costs");
                    copy.clear();
                    check(retained.info().nodeCount() == 512, "clearing copy leaves source intact");
                    check(budget.info().usedBytes() == retainedBytes, "copy clear releases only its own charges");
                }
                volume.setOccupied(3, 3, 3, true);
                try (var next = volume.captureProvider()) {
                    retained.source(next);
                    try (var expected = next.findPath(query);
                            var actual = retained.findPath(query)) {
                        check(
                                Math.abs(expected.info().cost() - actual.info().cost()) < .001F,
                                "replaced fine provider keeps exact search objective");
                        check(retained.info().reusedNodes() > 0, "new captured generation repairs retained values");
                    }
                }
                // Replacement is retained independently of its originating Java handle.
                try (var path = retained.findPath(query)) {
                    check(path.info().cost() > 0, "closed replacement handle remains queryable");
                }
                retained.clear();
                check(retained.info().nodeCount() == 0, "fine state released");
                check(budget.info().usedBytes() == 0, "all retained fine charges released");
            }
            try (var engine = sdk.createNavigationEngine();
                    var retained = sdk.domainRoutes(c -> c.algorithm(algorithm).fineGraph(true), flow)) {
                engine.buildVolume(new TriangleMesh(new float[0]), config);
                try (var agent = engine.agent(c -> c.flight().radius(.1F).incremental(retained))) {
                    agent.navigate(query);
                    check(retained.providerInfo(0).nodeCount() == 512, "Java Engine consumes fine terrain graph");
                }
            }
        }
    }

    private static void groundRoutes(BeyondTheStars sdk, IncrementalAlgorithm algorithm) {
        var geometry = new TriangleMesh(new float[] {0, 0, 0, 12, 0, 0, 12, 12, 0, 0, 0, 0, 12, 12, 0, 0, 12, 0});
        var bounds = new Bounds3(new Vec3(-1, -1, -1), new Vec3(13, 13, 3));
        var config = GroundNavigationConfig.defaults().withMaximumGeneratedLinks(0);
        var query = PathQuery.between(
                new Vec3(1, 1, 0),
                new Vec3(11, 11, 0),
                c -> c.algorithm(SearchAlgorithm.DIJKSTRA).radius(.3F));
        for (boolean flow : new boolean[] {false, true}) {
            try (var ground = sdk.createGroundNavigation(geometry, bounds, config);
                    var provider = ground.captureProvider();
                    var retained = provider.incremental(c -> c.algorithm(algorithm), flow)) {
                try (var path = retained.findPath(query)) {
                    check(
                            path.pointCount() > 1 && retained.info().nodeCount() > 0,
                            "Java fine Ground materializes its native surface");
                }
                check(retained.flowField(query).entries().size() > 0, "Java Ground fine field");
            }
            try (var engine = sdk.createNavigationEngine();
                    var retained = sdk.domainRoutes(c -> c.fineGraph(true).algorithm(algorithm), flow)) {
                engine.buildGround(geometry, bounds, config);
                try (var agent = engine.agent(c -> c.radius(.3F).incremental(retained))) {
                    agent.navigate(query);
                    check(retained.providerInfo(0).nodeCount() > 0, "Java Engine consumes Ground fine graph");
                }
            }
        }
    }

    private static void surfaceRoutes(BeyondTheStars sdk, IncrementalAlgorithm algorithm) {
        var query = PathQuery.between(
                new Vec3(.5F, .5F, 0), new Vec3(1.5F, .5F, 2), c -> c.algorithm(SearchAlgorithm.DIJKSTRA));
        for (boolean flow : new boolean[] {false, true}) {
            try (var engine = sdk.createNavigationEngine();
                    var retained = sdk.domainRoutes(c -> c.fineGraph(true).algorithm(algorithm), flow)) {
                engine.buildSurface(JavaSurfaceCorridorTest.foldedGeometry(), SurfaceNavigationConfig.defaults());
                try (var agent = engine.agent(c ->
                        c.domains(List.of(NavigationDomains.SURFACE)).radius(0).incremental(retained))) {
                    agent.navigate(query);
                    check(retained.providerInfo(0).nodeCount() == 6, "Java Engine consumes Surface fine graph");
                    try (var path = agent.route();
                            var corridor = path.corridor(0)) {
                        check(
                                path.pointCount() >= 5 && corridor.info().domain() == NavigationDomains.SURFACE,
                                "Surface retained route keeps its folded corridor through ABI");
                    }
                    agent.navigate(query);
                    check(retained.providerInfo(0).expandedNodes() == 0, "Java Surface destination costs reused");
                }
            }
        }
    }

    @SuppressWarnings("try")
    private static void retainedBudgetLifetime(BeyondTheStars sdk, IncrementalAlgorithm algorithm) {
        var query = PathQuery.between(
                new Vec3(.5F, .5F, .5F),
                new Vec3(2.5F, 2.5F, 2.5F),
                c -> c.algorithm(SearchAlgorithm.DIJKSTRA).radius(.1F));
        var config = VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)), 1);
        try (var volume = sdk.createVolume(config);
                var provider = volume.captureProvider();
                var budget = sdk.retainedMemoryBudget(1);
                var routes = provider.flowField(c -> c.algorithm(algorithm).memoryBudget(budget))) {
            budget.close();
            check(
                    routes.flowField(query).info().status() == PathResultStatus.BUDGET_EXCEEDED,
                    "retained budget survives closed Java owner and refuses allocation");
        }
    }

    private static void run(IncrementalAlgorithm algorithm) {
        var sdk = BeyondTheStars.loadDefault();
        retainedBudgetLifetime(sdk, algorithm);
        surfaceRoutes(sdk, algorithm);
        fineRoutes(sdk, algorithm);
        internalRoutes(sdk, algorithm);
        if (JavaBindingTestSuite.groundAvailable(sdk)) groundRoutes(sdk, algorithm);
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
