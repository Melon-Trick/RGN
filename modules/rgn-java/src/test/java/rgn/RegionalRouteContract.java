// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.GroundExecution.Authority;
import rgn.GroundExecution.CommandKind;
import rgn.GroundExecution.Issue;
import rgn.GroundExecution.Phase;
import rgn.GroundExecution.Receipt;
import rgn.GroundPlanner.Status;
import rgn.GroundPlanner.Plan;
import rgn.GroundRequest.Bounds;
import rgn.GroundRequest.Contact;
import rgn.GroundRequest.EndpointSupport;
import rgn.GroundRequest.Metric;
import rgn.GroundRequest.Mesh;
import rgn.GroundRequest.Move;
import rgn.GroundRequest.Revision;
import rgn.GroundRequest.State;
import rgn.GroundRequest.Strategy;
import rgn.GroundRequest.Triangle;
import rgn.GroundRequest.Up;
import rgn.GroundRequest.Vec3;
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
    private static final Revision WORLD = new Revision(49, 1);
    private static final Vec3 REST = new Vec3(0, 0, 0);

    private enum DetailKind { DECLARED, GROUND, VOLUME }

    private static final class Host implements RegionalRoute.Host {
        private final boolean blocked;
        private final boolean missingPort;
        private final long arrival;
        private int anchorCalls;
        private int portCalls;

        private Host(boolean blocked, boolean missingPort) {
            this(blocked, missingPort, false);
        }

        private Host(boolean blocked, boolean missingPort, boolean physical) {
            this(blocked, missingPort, physical ? 1 : 2);
        }

        private Host(boolean blocked, boolean missingPort, long arrival) {
            this.blocked = blocked;
            this.missingPort = missingPort;
            this.arrival = arrival;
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
            return new PortLookup(Status.READY, Optional.of(new Port(1, arrival, movement)), 1);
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

    private static State stateAt(double x) {
        return new State(new Vec3(x, 0, 0), REST, OptionalLong.empty(), 0);
    }

    private static RegionalRefinement.Load region(Revision revision) {
        double x = revision.identity();
        var bounds = new Bounds(new Vec3(x - .5, -1, -1), new Vec3(x + .5, 1, 1));
        var move = new Move(revision, 2, 4, 4, 2, 0, 2, 0, 0, 0,
            Metric.SPATIAL, Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY);
        var nodes = List.of(new RegionalRefinement.Node(stateAt(x), 0, 1),
            new RegionalRefinement.Node(stateAt(x + .25), 1, 1));
        var edges = List.of(new RegionalRefinement.Edge(1, move), new RegionalRefinement.Edge(0, move));
        return new RegionalRefinement.Load(Status.READY,
            new RegionalRefinement.Region(revision, bounds, nodes, edges, true), 1);
    }

    private static RegionalRefinement physicalInput(long transferBytes) {
        return physicalInput(WINDOW, transferBytes, 4096);
    }

    private static RegionalRefinement physicalInput(Revision window, long transferBytes, long loadBytes) {
        return new RegionalRefinement(WORLD, window, REST,
            new RegionalRefinement.Settings(Strategy.A_STAR, .001, .001, .001, .25),
            new RegionalRefinement.Limits(100000, 0, transferBytes, loadBytes, 32, 32, 65536,
                4096, 4096, 8, 65536, 65536, 4096));
    }

    private static RegionalRefinement geometryInput(Revision window, long loadBytes) {
        return new RegionalRefinement(WORLD, window, REST,
            new RegionalRefinement.Settings(Strategy.A_STAR, .001, .001, .001, .25),
            new RegionalRefinement.Limits(1000000, 0, 4096, loadBytes, 2048, 2048, 1 << 21,
                4096, 4096, 8, 65536, 65536, 4096));
    }

    private static State tileState(double x, DetailKind kind) {
        return new State(new Vec3(x, .5, .5), REST,
            kind == DetailKind.GROUND ? OptionalLong.of(7) : OptionalLong.empty(), 0);
    }

    private static RegionalGeometry.Load nativeRegion(Revision revision, DetailKind kind) {
        double x = 2 * (revision.identity() - 100);
        boolean ground = kind == DetailKind.GROUND;
        var move = new Move(new Revision(ground ? 80 : 81, 1), 2, 4, 4, 2, 2, 2, 1, 0, 0,
            Metric.SPATIAL, ground ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT,
            ground ? EndpointSupport.REQUIRED : EndpointSupport.ANY);
        var entry = tileState(.5, kind);
        var exit = tileState(1.5, kind);
        RegionalGeometry.Source source;
        if (ground) {
            var a = REST;
            var b = new Vec3(0, 0, 2);
            var c = new Vec3(2, 0, 0);
            var d = new Vec3(2, 0, 2);
            var mesh = new Mesh(List.of(new Triangle(a, b, c), new Triangle(c, b, d)), REST, Up.POSITIVE_Y,
                new Bounds(new Vec3(-.5, -1, -.5), new Vec3(2.5, 2, 2.5)), .25, .125, 1, .125,
                .25, .00001, 45, 1.3f, 12, 0, 0, 6);
            source = new RegionalGeometry.Ground(mesh, List.of(entry, exit), List.of(move), 1, 1,
                new RegionalGeometry.GroundLimits(1 << 20, 1 << 20, 4096, 1024, 1 << 20, 1),
                (polygon, point, available) -> new GroundHost.Sample(Status.READY,
                    new State(new Vec3(point.x(), .5, point.z()), REST, OptionalLong.of(7), 0), 1));
        } else {
            var domain = new VolumeRequest.Domain(REST, new Bounds(REST, new Vec3(2, 2, 2)), 2);
            source = new RegionalGeometry.Volume(domain, entry, exit, List.of(new VolumeRequest.Variant(REST, 0)),
                List.of(new VolumeRequest.Move(move, 8)), new RegionalGeometry.VolumeLimits(1 << 20, 1 << 20,
                    4096, 1 << 20, 1 << 16, 128), (bounds, available) ->
                        new VolumeHost.Classification(Status.READY, VolumeHost.Region.FREE, 1));
        }
        var region = new RegionalGeometry.Region(revision, new Bounds(new Vec3(x, 0, 0), new Vec3(x + 2, 2, 2)),
            new Vec3(x, 0, 0), Optional.empty(), source);
        return new RegionalGeometry.Load(Status.READY, region, 1);
    }

    private static GroundPlanner.Report prepare(Plan plan) {
        for (int i = 0; i < 32 && plan.report().status() == Status.PLANNING; ++i) {
            plan.advance(1);
        }
        return plan.report();
    }

    private static RegionalRefinement.Result refine(Path library) throws Exception {
        var loaded = new ArrayList<Long>();
        RegionalRefinement.Provider provider = (revision, bytes, work) -> {
            loaded.add(revision.identity());
            return region(revision);
        };
        GroundHost.Validator world = (body, phase, bounds, work) -> {
            require(body == 4, "the plan validates the same body as the guide");
            return new GroundHost.Validation(Status.READY, 1);
        };
        try (var route = RegionalRoute.open(library, input(Strategy.DIJKSTRA, true, 2),
            new Host(false, false, true))) {
            require(finish(route).status() == Status.READY && loaded.isEmpty(), "no physical loads during search");
            try (var ignored = route.refine(4, physicalInput(0), provider, world)) {
                throw new AssertionError("accepted an empty transfer grant");
            } catch (GroundPlanner.PlanningException failure) {
                require(failure.report().status() == Status.MEMORY_LIMIT && loaded.equals(List.of(104L)),
                    "transfer quota stops before loading a second region");
            }
            loaded.clear();
            var physical = physicalInput(4096);
            try (var last = route.refine(10, physical, provider, world)) {
                require(last.finalStep() && loaded.equals(List.of(110L, 111L)),
                    "last step describes the guide only");
            }
            loaded.clear();
            var result = route.refine(4, physical, provider, world);
            require(!result.finalStep() && result.detailResidentBytes() > 0
                && result.detailResidentBytes() <= result.detailPeakBytes()
                && result.detailPeakBytes() <= physical.limits().maximumLoadBytes()
                && loaded.equals(List.of(104L, 105L)), "bounded detail for only the selected step");
            return result;
        }
    }

    private static void observedStep(Path library) throws Exception {
        try (var refined = refine(library)) {
            var plan = refined.plan();
            var prepared = prepare(plan);
            require(prepared.status() == Status.READY && prepared.phases() == 3,
                "the plan owns the two local edges and the cross-region port");
            var driver = new ExecutionDriver(4, WORLD, stateAt(104));
            var execution = plan.admit(new Revision(52, 1));
            double step = .25;
            long maximumTicks = (long) (prepared.duration() / step) + prepared.phases() + 1;
            for (long tick = 0; tick < maximumTicks && execution.report().phase() != Phase.COMPLETED; ++tick) {
                var proposal = execution.propose(driver.current, step);
                require(proposal.report().arrival().isEmpty(), "publication alone confirms no arrival");
                require(proposal.command().isPresent(), "regional command at tick " + tick + " " + proposal.report());
                var command = proposal.command().orElseThrow();
                require(command.regionalRevision().orElseThrow().equals(WINDOW), "command carries the checked window");
                var receipt = driver.apply(command, ExecutionDriver.references(execution, command));
                if (tick == 0) {
                    var unqualified = new Receipt(receipt.execution(), receipt.sequence(), receipt.disposition(),
                        receipt.issue(), receipt.movement(), receipt.observation(), Optional.of(new Revision(50, 2)));
                    var rejected = execution.acknowledge(unqualified);
                    require(rejected.phase() == Phase.AWAITING_RECEIPT && rejected.issue() == Issue.INVALID_RECEIPT
                        && rejected.pendingSequence() == command.sequence(), "wrong window cannot settle the effect");
                }
                var acknowledged = execution.acknowledge(receipt);
                require(acknowledged.phase() == Phase.ACTIVE || acknowledged.phase() == Phase.COMPLETED,
                    "qualified host observation settles the effect");
            }
            var report = execution.report();
            var arrival = report.arrival().orElseThrow();
            require(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                && arrival.equals(driver.current) && Math.abs(arrival.state().position().x() - 105) < .001
                && !refined.finalStep(), "observed arrival at this step, with more guide steps ahead");
        }
    }

    private static Revision windowFor(int index) {
        return new Revision(WINDOW.identity(), index + 1);
    }

    private static Revision permitFor(int index) {
        return new Revision(60, index + 1);
    }

    private static RegionalRefinement.Result loadStep(RegionalRoute route, RegionalWorld world, int index,
                                                       long loadBytes, DetailKind kind) {
        var window = windowFor(index);
        var result = kind == DetailKind.DECLARED
            ? route.refineInWorld(index, physicalInput(window, 4096, loadBytes),
                (revision, bytes, work) -> region(revision), world)
            : route.refineGeometry(index, geometryInput(window, loadBytes),
                (revision, bytes, work) -> nativeRegion(revision, kind), world);
        if (prepare(result.plan()).status() != Status.READY) {
            result.close();
            throw new AssertionError("regional continuation plan failed to prepare");
        }
        return result;
    }

    private static long stage(RegionalRoute route, RegionalWorld world, GroundExecution execution, int index,
                              long sharedLimit, boolean verifyQuota, DetailKind kind) {
        long current = execution.regionalResidentBytes();
        try (var next = loadStep(route, world, index, sharedLimit - current, kind)) {
            long combined = current + next.detailResidentBytes();
            require(next.detailResidentBytes() == current && current + next.detailPeakBytes() <= sharedLimit
                && next.finalStep() == (index == REGIONS - 2),
                "prepare only the next window under remaining allowance");
            if (verifyQuota) {
                require(execution.stageRegional(next.plan(), permitFor(index), combined - 1) == Status.MEMORY_LIMIT
                    && next.plan().report().status() == Status.READY && execution.regionalResidentBytes() == current,
                    "one byte short preserves both plans and the current window");
            }
            require(execution.stageRegional(next.plan(), permitFor(index), sharedLimit) == Status.READY
                && execution.regionalResidentBytes() == combined, "adopt one successor under the shared quota");
            try {
                next.plan().report();
                throw new AssertionError("staged successor still usable as an independent plan");
            } catch (IllegalStateException expected) {
                require(execution.regionalResidentBytes() == combined, "consumed handle closes without losing its window");
            }
            return next.detailResidentBytes();
        }
    }

    private static void observedContinuation(Path library, DetailKind kind, int first) throws Exception {
        int last = REGIONS - 2;
        boolean declared = kind == DetailKind.DECLARED;
        long sharedLimit = declared ? 8192 : 1 << 21;
        GroundHost.Validator validator = (body, phase, bounds, work) -> new GroundHost.Validation(Status.READY, 1);
        try (var world = RegionalWorld.open(library, WORLD, REST, validator);
             var route = RegionalRoute.open(library, input(Strategy.A_STAR, true, 2), new Host(false, false, declared ? 1L : 0L))) {
            require(finish(route).status() == Status.READY, "guide for rolling execution");
            try (var initial = loadStep(route, world, first, sharedLimit, kind)) {
                try {
                    world.close();
                    throw new AssertionError("closed world with a live plan");
                } catch (GroundPlanner.PlanningException failure) {
                    require(failure.report().status() == Status.AUTHORITY_UNRESOLVED, "plan retains the shared validator");
                }
                var identity = new Revision(53, 1);
                var execution = initial.plan().admit(identity);
                var start = declared ? stateAt(100 + first) : tileState(2 * first + .5, kind);
                var driver = new ExecutionDriver(4, WORLD, start);
                int current = first;
                long nextBytes = 0;
                int transfers = 0;
                for (int tick = 0; tick < 32 * (last - first + 1) && execution.report().phase() != Phase.COMPLETED; ++tick) {
                    var proposal = execution.propose(driver.current, .25);
                    require(proposal.report().arrival().isEmpty(), "no intermediate arrival");
                    var command = proposal.command().orElseThrow();
                    boolean transfer = command.kind() == CommandKind.TRANSITION && command.regionalContinuation().isPresent();
                    require(command.execution().equals(identity)
                        && command.regionalRevision().orElseThrow().equals(windowFor(transfer ? current + 1 : current)),
                        "all windows use the original authority and exact revisions");
                    if (command.regionalContinuation().isPresent()) {
                        require(command.regionalContinuation().orElseThrow().equals(permitFor(current + 1)),
                            "both frontier and transfer carry the successor permit");
                    }
                    var receipt = driver.apply(command, ExecutionDriver.references(execution, command));
                    if (transfer && transfers == 0) {
                        long occupied = execution.regionalResidentBytes();
                        var wrong = new Receipt(receipt.execution(), receipt.sequence(), receipt.disposition(),
                            receipt.issue(), receipt.movement(), receipt.observation(), receipt.regionalRevision(),
                            Optional.of(permitFor(current + 2)));
                        var rejected = execution.acknowledge(wrong);
                        require(rejected.phase() == Phase.AWAITING_RECEIPT && rejected.issue() == Issue.INVALID_RECEIPT
                            && execution.regionalResidentBytes() == occupied, "wrong permit leaves both windows in place");
                    }
                    var accepted = execution.acknowledge(receipt);
                    require(accepted.phase() == Phase.ACTIVE || accepted.phase() == Phase.COMPLETED,
                        "each effect is settled once by the original authority");
                    if (tick == 0) {
                        try (var disconnected = loadStep(route, world, last, sharedLimit - initial.detailResidentBytes(), kind)) {
                            require(execution.stageRegional(disconnected.plan(), permitFor(last), sharedLimit) == Status.INVALID
                                && disconnected.plan().report().status() == Status.READY,
                                "an incompatible anchor leaves its successor unconsumed");
                        }
                        nextBytes = stage(route, world, execution, current + 1, sharedLimit, true, kind);
                    }
                    if (transfer) {
                        current++;
                        transfers++;
                        require(execution.regionalResidentBytes() == nextBytes
                            && driver.current.owner().orElseThrow().equals(identity), "receipt retires the old window without releasing authority");
                        if (current < last) {
                            nextBytes = stage(route, world, execution, current + 1, sharedLimit, false, kind);
                            if (current + 1 == last) {
                                route.close();
                            }
                        }
                    }
                }
                var report = execution.report();
                double goal = declared ? 100 + last + 1 : 2 * (last + 1) + .5;
                require(transfers == last - first && report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                    && report.arrival().orElseThrow().equals(driver.current)
                    && Math.abs(driver.current.state().position().x() - goal) < .001,
                    "all transfers and one final arrival observed after closing the guide");
            }
        }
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
        observedStep(library);
        observedContinuation(library, DetailKind.DECLARED, REGIONS - 4);
        observedContinuation(library, DetailKind.GROUND, REGIONS - 4);
        observedContinuation(library, DetailKind.VOLUME, 0);
        System.out.println("Regional Java: declared, Ground and Volume windows with observed rolling transfers");
    }
}
