package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.coordination.MapfAgent;
import fr.vriege.beyondthestar.navigation.coordination.ReservationStatus;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.TopologyNode;
import fr.vriege.beyondthestar.navigation.world.TopologyPortal;
import java.util.ArrayList;
import java.util.List;

final class JavaMapfTest {
    private JavaMapfTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var positions =
                List.of(new Vec3(-2, 0, 0), Vec3.ZERO, new Vec3(2, 0, 0), new Vec3(0, -2, 0), new Vec3(0, 2, 0));
        var nodes = new ArrayList<TopologyNode>();
        var portals = new ArrayList<TopologyPortal>();
        for (int i = 0; i < positions.size(); ++i)
            nodes.add(new TopologyNode(i + 1, new Bounds3(positions.get(i), positions.get(i))));
        for (int i : new int[] {1, 3, 4, 5}) {
            portals.add(new TopologyPortal(i, 2, positions.get(i - 1), positions.get(1), 0, 0));
            portals.add(new TopologyPortal(2, i, positions.get(1), positions.get(i - 1), 0, 0));
        }
        var first =
                MapfAgent.configure(a -> a.id(1).start(1).goal(3).radius(.3F).maximumSpeed(2));
        var second =
                MapfAgent.configure(a -> a.id(2).start(4).goal(5).radius(.3F).maximumSpeed(2));
        var graph = sdk.connectivity();
        try {
            graph.rebuild(nodes, portals);
            try (var job = graph.mapf(c -> c.maximumAgents(2)
                    .maximumNodes(5)
                    .maximumPortals(8)
                    .maximumTimeSteps(32)
                    .maximumHighLevelNodes(128)
                    .maximumLowLevelStates(1024)
                    .maximumExpansions(4096)
                    .maximumRetainedSteps(8192)
                    .timeStepSeconds(.25))) {
                job.add(first).add(second);
                var info = job.execute(10);
                check(
                        info.status() == PathResultStatus.SUCCESS && info.sumArrivalSeconds() == 4.5,
                        "native CBS result");
                var result = job.result();
                var publishedPortals = graph.portals();
                check(result.routes().size() == 2 && result.info().equals(job.info()), "copied route count/info");
                try (var reservations = sdk.reservations(s -> s.maximumAgents(2).maximumPoints(256))) {
                    check(reservations.advance(info.generation(), 0) == ReservationStatus.SUCCESS, "reservation clock");
                    for (int i = 0; i < 2; ++i) {
                        var route = result.routes().get(i);
                        check(route.points().getLast().seconds() == 8, "goal dwell");
                        check(!route.steps().isEmpty(), "executable transition identities");
                        for (var step : route.steps()) {
                            check(step.endSeconds() > step.beginSeconds(), "positive step interval");
                            if (step.portalIndex() == -1L) {
                                check(step.from() == step.to(), "wait remains at its node");
                            } else {
                                var portal = publishedPortals.get(Math.toIntExact(step.portalIndex()));
                                check(
                                        portal.from() == step.from() && portal.to() == step.to(),
                                        "published portal identity preserved");
                            }
                        }
                        check(
                                reservations
                                                .reserve(info.generation(), route.agent(), .3F, route.points())
                                                .status()
                                        == ReservationStatus.SUCCESS,
                                "continuous schedules");
                    }
                }
                graph.rebuild(nodes, List.of());
                check(graph.info().generation() != result.info().generation(), "detect obsolete schedule generation");
                check(result.routes().getFirst().points().size() > 2, "captured output survives mutation");
            }
            graph.rebuild(nodes, portals);
            try (var limited = graph.mapf(c -> c.maximumHighLevelNodes(1))) {
                limited.add(first).add(second);
                check(
                        limited.execute(10).status() == PathResultStatus.BUDGET_EXCEEDED
                                && limited.result().routes().isEmpty(),
                        "no partial schedule under quota");
            }
            try (var cancelled = graph.mapf(c -> c.maximumTimeSteps(32))) {
                cancelled.add(first);
                cancelled.cancel();
                check(cancelled.execute(10).status() == PathResultStatus.CANCELLED, "native cancellation");
            }
            try (var retained = graph.mapf(c -> c.maximumTimeSteps(32))) {
                retained.add(first);
                graph.close();
                check(retained.execute(10).status() == PathResultStatus.SUCCESS, "native graph retained after close");
            }
        } finally {
            graph.close();
        }
        mergedPairs(sdk);
        System.out.println("Java MAPF contracts passed");
    }

    private static void mergedPairs(BeyondTheStars sdk) {
        var positions = List.of(Vec3.ZERO, new Vec3(1, 0, 0), new Vec3(1, 1, 0), new Vec3(0, 1, 0));
        var nodes = new ArrayList<TopologyNode>();
        var portals = new ArrayList<TopologyPortal>();
        for (int i = 0; i < positions.size(); ++i) {
            int next = (i + 1) % positions.size();
            nodes.add(new TopologyNode(i + 1, new Bounds3(positions.get(i), positions.get(i))));
            portals.add(new TopologyPortal(i + 1, next + 1, positions.get(i), positions.get(next), 0, 0));
            portals.add(new TopologyPortal(next + 1, i + 1, positions.get(next), positions.get(i), 0, 0));
        }
        try (var graph = sdk.connectivity()) {
            graph.rebuild(nodes, portals);
            try (var job = graph.mapf(c -> c.timeStepSeconds(1).maximumTimeSteps(12))) {
                job.add(MapfAgent.configure(
                                a -> a.id(1).start(1).goal(2).radius(.1F).maximumSpeed(.5F)))
                        .add(MapfAgent.configure(
                                a -> a.id(2).start(2).goal(1).radius(.2F).maximumSpeed(1.F / 3)));
                var info = job.execute(10);
                check(
                        info.status() == PathResultStatus.SUCCESS && info.sumArrivalSeconds() == 9,
                        "unequal-speed ring optimum through Java/C");
                try (var reservations = sdk.reservations(c -> c.maximumAgents(2).maximumPoints(256))) {
                    check(reservations.advance(info.generation(), 0) == ReservationStatus.SUCCESS, "ring clock");
                    for (var route : job.result().routes())
                        check(
                                reservations
                                                .reserve(
                                                        info.generation(),
                                                        route.agent(),
                                                        route.agent() == 1 ? .1F : .2F,
                                                        route.points())
                                                .status()
                                        == ReservationStatus.SUCCESS,
                                "ring body clearance");
                }
            }
            graph.rebuild(nodes.subList(0, 2), portals.subList(0, 2));
            for (boolean limited : new boolean[] {false, true}) {
                try (var job = graph.mapf(
                        c -> c.timeStepSeconds(1).maximumTimeSteps(128).maximumLowLevelStates(limited ? 64 : 4096))) {
                    job.add(MapfAgent.configure(
                                    a -> a.id(1).start(1).goal(2).radius(.1F).maximumSpeed(1)))
                            .add(MapfAgent.configure(
                                    a -> a.id(2).start(2).goal(1).radius(.1F).maximumSpeed(1)));
                    var expected = limited ? PathResultStatus.BUDGET_EXCEEDED : PathResultStatus.NO_PATH;
                    check(
                            job.execute(10).status() == expected
                                    && job.result().routes().isEmpty(),
                            "merged refusal publishes no partial result through Java/C");
                }
            }
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
