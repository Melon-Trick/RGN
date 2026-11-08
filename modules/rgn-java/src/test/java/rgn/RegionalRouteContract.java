// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import rgn.GroundPlanner.Status;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.EndpointSupport;
import rgn.GroundRequest.Metric;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.Strategy;
import rgn.RegionalRoute.Anchor;
import rgn.RegionalRoute.AnchorLookup;
import rgn.RegionalRoute.Edge;
import rgn.RegionalRoute.Evaluation;
import rgn.RegionalRoute.Expansion;
import rgn.RegionalRoute.Input;
import rgn.RegionalRoute.Limits;
import rgn.RegionalRoute.Port;
import rgn.RegionalRoute.PortLookup;

public final class RegionalRouteContract {
    private static final int REGIONS = 12;
    private static final long FIRST_ACTION = 90;
    private static final Revision TOPOLOGY = new Revision(3, 1);
    private static final Revision WINDOW = new Revision(50, 1);

    private static final class Host implements RegionalRoute.Host {
        private final boolean blocked;
        private final boolean missingPort;
        private int anchorCalls;
        private int portCalls;

        private Host(boolean blocked, boolean missingPort) {
            this.blocked = blocked;
            this.missingPort = missingPort;
        }

        @Override
        public Evaluation evaluate(long state, long availableWork) {
            return new Evaluation(Status.READY, REGIONS - 1 - state, 1);
        }

        @Override
        public Expansion expand(long state, long capacity, long availableWork) {
            long action = FIRST_ACTION + 2 * state;
            var edges = blocked ? List.<Edge>of() : List.of(new Edge(state + 1, action, 3, 1),
                new Edge(state + 1, action + 1, 1, 0));
            return new Expansion(Status.READY, edges, 1);
        }

        @Override
        public AnchorLookup anchor(long state, long availableWork) {
            anchorCalls++;
            return new AnchorLookup(Status.READY, new Anchor(new Revision(100 + state, 1), 0), 1);
        }

        @Override
        public PortLookup port(long from, long target, long action, long availableWork) {
            portCalls++;
            require(target == from + 1 && action == FIRST_ACTION + 2 * from + 1, "selected action");
            if (missingPort) {
                return new PortLookup(Status.MISSING_DATA, Optional.empty(), 1);
            }
            var movement = new Move(new Revision(action, 1), 2, 4, 4, 2, 0, 2, 0, 0, 0,
                Metric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY);
            return new PortLookup(Status.READY, Optional.of(new Port(1, 2, movement)), 1);
        }
    }

    private static void require(boolean condition, String detail) {
        if (!condition) {
            throw new AssertionError(detail);
        }
    }

    private static Input input(Strategy strategy, boolean complete, long edgeCapacity) {
        return new Input(TOPOLOGY, 0, REGIONS - 1, 4, strategy, complete,
            new Limits(4096, 32, 32, 1 << 18, edgeCapacity, 128, 4096));
    }

    private static RegionalRoute.Report finish(RegionalRoute route) {
        for (int step = 0; step < 32 && route.report().status() == Status.PLANNING; step++) {
            route.advance(1);
        }
        return route.report();
    }

    private static void journey(Path library, Strategy strategy) throws Exception {
        var host = new Host(false, false);
        try (var route = RegionalRoute.open(library, input(strategy, true, 2), host)) {
            var report = finish(route);
            require(report.status() == Status.READY && report.cost() == REGIONS - 1
                && report.pathSteps() == REGIONS, "search the regional guide");
            var copy = route.copyPath();
            require(copy.status() == Status.READY && copy.path().size() == REGIONS
                && copy.path().getFirst().action().isEmpty()
                && copy.path().get(1).action().orElseThrow() == FIRST_ACTION + 1, "preserve parallel action IDs");
            require(host.anchorCalls == 0 && host.portCalls == 0, "no detail queries in search");
            var result = route.resolve(4, WINDOW, 0);
            var step = result.step().orElseThrow();
            require(result.status() == Status.READY && step.initial().region().equals(new Revision(104, 1))
                && step.terminal().region().equals(new Revision(105, 1)) && step.window().equals(WINDOW)
                && step.port().orElseThrow().model().equals(new Revision(FIRST_ACTION + 9, 1))
                && host.anchorCalls == 2 && host.portCalls == 1, "lookup only the chosen step");
            require(route.publishRevision(new Revision(3, 2)) == Status.READY
                && route.resolve(4, WINDOW, 0).status() == Status.STALE && host.anchorCalls == 2,
                "stale before consulting old anchors");
        }
    }

    private static void refusal(Path library, Input input, Host host, Status expected) throws Exception {
        try (var route = RegionalRoute.open(library, input, host)) {
            require(finish(route).status() == expected, "explicit topology refusal " + expected);
        } catch (GroundPlanner.PlanningException failure) {
            require(failure.report().status() == expected, "explicit refusal at open " + expected);
        }
        require(host.anchorCalls == 0 && host.portCalls == 0, "no lookup on a refused guide");
    }

    public static void main(String[] args) throws Exception {
        var library = Path.of(args[0]);
        journey(library, Strategy.A_STAR);
        journey(library, Strategy.DIJKSTRA);
        refusal(library, input(Strategy.A_STAR, true, 0), new Host(true, false), Status.NO_PATH);
        refusal(library, input(Strategy.A_STAR, false, 0), new Host(true, false), Status.MISSING_DATA);
        refusal(library, input(Strategy.A_STAR, true, 1), new Host(false, false), Status.MEMORY_LIMIT);
        try (var route = RegionalRoute.open(library, input(Strategy.A_STAR, true, 2), new Host(false, true))) {
            require(finish(route).status() == Status.READY && route.resolve(0, WINDOW, 0).status() == Status.MISSING_DATA,
                "a missing port is an explicit detail refusal");
        }
        System.out.println("Regional Java: strategies, exact ports, bounded callbacks and revision refusals");
    }
}
