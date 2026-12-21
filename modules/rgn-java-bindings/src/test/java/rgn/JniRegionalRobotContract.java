// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.Locale;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.MovementMetric;
import rgn.movement.EndpointSupport;
import rgn.mission.MissionAction;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionCondition.Truth;
import rgn.mission.MissionInstance;
import rgn.mission.MissionInstance.ObservationView;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotRegional;
import rgn.navigation.NavigationFrame;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.execution.NavigationRecovery.Continuation;
import rgn.navigation.execution.NavigationStop;
import rgn.navigation.regional.RegionalGeometry;
import rgn.support.QueryContext;
import rgn.RegionalRouteContract.DetailKind;
import rgn.internal.jni.navigation.context.RequestWorld;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementValidator;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.References;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute;
import rgn.navigation.regional.RegionalWorld;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.search.SearchRegistry;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.RegionalRouteContract.REST;
import static rgn.RegionalRouteContract.WORLD;
import static rgn.RegionalRouteContract.finish;
import static rgn.RegionalRouteContract.nativeRegion;
import static rgn.RegionalRouteContract.permitFor;
import static rgn.RegionalRouteContract.prepare;
import static rgn.RegionalRouteContract.refinementProfile;
import static rgn.RegionalRouteContract.region;
import static rgn.RegionalRouteContract.stateAt;
import static rgn.RegionalRouteContract.tileState;
import static rgn.RegionalRouteContract.windowFor;

/** Same three-window physical host for explicit staging and native Robot ownership. */
public final class JniRegionalRobotContract {
    private static final long BYTES = 1 << 21, WORK = 1 << 24;
    private static final Revision GRAPH = new Revision(3, 1);
    private static final Revision OWNER = new Revision(53, 1);
    private static final int GOAL = 3;
    private static final double STEP = .25;

    private static void require(boolean valid, String message) {
        if (!valid)
            throw new AssertionError(message);
    }

    private record Effect(Command command, Observation observation) {}

    private static final class Scene {
        final DetailKind kind;
        final RegionalRoute.Host topology;
        final ExecutionDriver driver;
        final RequestWorld world;
        final List<Effect> trace;
        long firstCommand, firstMotion, peak;
        int validations, transfers, startWindow;
        Revision owner = OWNER;

        Scene(DetailKind kind, boolean capture) {
            this.kind = kind;
            trace = capture ? new ArrayList<>() : null;
            topology = new RegionalRouteContract.Host(false, false,
                                                      kind == DetailKind.DECLARED ? 1 : 0, GOAL);
            driver = new ExecutionDriver(4, WORLD, state(0));
            world = RequestWorld.create(new AgentPlanRequest.World(WORLD, REST,
                (body, phase, bounds, work) -> {
                    ++validations;
                    require(body == driver.current.body(), "validation uses the selected body");
                    return new MovementValidator.Validation(Status.READY, 1);
                }));
        }

        State state(int index) {
            return kind == DetailKind.DECLARED ? stateAt(100 + index)
                                               : tileState(2 * index + .5, kind);
        }

        Receipt apply(Command command, References refs) {
            if (firstCommand == 0)
                firstCommand = System.nanoTime();
            if (command.kind() == CommandKind.TRANSITION && command.regionalContinuation().isPresent())
                ++transfers;
            require(command.execution().equals(owner)
                    && (command.kind() == CommandKind.INTERRUPT ? command.regionalRevision().isEmpty()
                        : command.regionalRevision().orElseThrow().equals(windowFor(startWindow + transfers))),
                    "one owner through each numbered region");
            var receipt = driver.apply(command, refs);
            if (firstMotion == 0 && !driver.current.state().position().equals(state(0).position()))
                firstMotion = System.nanoTime();
            if (trace != null)
                trace.add(new Effect(command, driver.current));
            return receipt;
        }

        RegionalRefinement.Result window(RegionalRoute route, RegionalWorld live,
                                          NavigationProfile profile, int index, long resident) {
            var input = new RegionalRefinement.Profiled(WORLD, windowFor(index), REST, profile,
                new RegionalRefinement.WindowLimits(WORK, 4096, 4096, BYTES - resident));
            var result = kind == DetailKind.DECLARED
                ? route.refineInWorld(index, input, (id, bytes, work) -> region(id), live)
                : route.refineGeometry(index, input, (id, bytes, work) -> nativeRegion(id, kind), live);
            require(prepare(result.plan()).status() == Status.READY, "regional plan ready");
            return result;
        }

        void manual(NavigationProfile profile) {
            var input = new RegionalRoute.Input(GRAPH, 0, GOAL, 4, SearchStrategy.DIJKSTRA, true,
                new RegionalRoute.Limits(WORK, 2048, 2048, BYTES, 2, 4096, 4096));
            try (var live = RegionalWorld.open(world, BYTES);
                 var route = RegionalRoute.open(input, topology)) {
                require(finish(route).status() == Status.READY, "three-window guide");
                try (var first = window(route, live, profile, 0, 0)) {
                    var execution = first.plan().admit(OWNER);
                    int staged = 0;
                    for (int tick = 0; tick < 128; ++tick) {
                        if (staged == transfers && staged + 1 < GOAL) {
                            try (var next = window(route, live, profile, ++staged,
                                                   execution.regionalResidentBytes())) {
                                require(execution.stageRegional(next.plan(), permitFor(staged), BYTES)
                                            == Status.READY, "stage the next window");
                            }
                            peak = Math.max(peak, execution.regionalResidentBytes());
                        }
                        var command = execution.propose(driver.current, STEP).command().orElseThrow();
                        var receipt = apply(command, ExecutionDriver.references(execution, command));
                        var report = execution.acknowledge(receipt);
                        if (report.phase() == Phase.COMPLETED) {
                            require(report.arrival().isPresent() && execution.regionalResidentBytes() == 0,
                                    "observed release retires every lease");
                            return;
                        }
                    }
                    throw new AssertionError("manual regional journey exceeded its tick limit");
                }
            }
        }

        void verify() {
            require(firstMotion > firstCommand && transfers == (startWindow == 0 ? GOAL - 1 : GOAL - 2)
                    && driver.current.owner().isEmpty() && driver.current.state().equals(state(GOAL))
                    && peak > 0 && peak <= BYTES, "observed goal after two regional transfers");
        }
    }

    private enum Case {
        READY, TIMED, SLOW, LATE, MISSING, REFUSED, FOREIGN, STALE, RENEW, REUSED, RESTART, NO_MAPPING,
        TRANSPORT, RESIDENCE, PLANNING, DISPLACED, NO_CONNECTOR
    }

    private static final class Host implements RobotHost {
        final Scene scene;
        final Case mode;
        NavigationProfile connectorProfile;
        Revision graph = GRAPH;
        MissionAction.Ticket ticket;
        int demands, permits, renewals, restarts;
        boolean delayed;

        private void acquire() {
            if (mode == Case.SLOW && !delayed) {
                delayed = true;
                try {
                    Thread.sleep(40);
                } catch (InterruptedException error) {
                    Thread.currentThread().interrupt();
                    throw new AssertionError(error);
                }
            }
        }

        Host(Scene scene, Case mode) {
            this.scene = scene;
            this.mode = mode;
        }

        @Override public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
            return Reading.observed(Truth.TRUE);
        }

        @Override public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                            QueryContext context) {
            require(ticket == null && order.input().equals(MissionValue.integer(GOAL))
                    && identity == scene.driver.current.body(), "one resolution of the original goal");
            ticket = order.ticket();
            RobotRegional.Detail detail = scene.kind == DetailKind.DECLARED
                ? new RobotRegional.Declared((id, bytes, work) -> {
                    acquire();
                    return region(id);
                })
                : new RobotRegional.Geometry((id, bytes, work) -> {
                    acquire();
                    if (mode == Case.MISSING || (mode == Case.LATE && demands == 0))
                        return new RegionalGeometry.Load(Status.MISSING_DATA, null, 1);
                    return nativeRegion(id, scene.kind);
                });
            var limits = new RobotRegional.Limits(2, 4096, 4096, 4096,
                mode == Case.RESIDENCE ? 0 : BYTES, 2, 1);
            var route = new RobotRegional.Route(scene.topology, () -> graph, true, detail, 0,
                                                GOAL, limits, 1, STEP, STEP);
            return NavigationInput.ready(Route.regional(scene.world, scene.driver.current,
                scene.state(GOAL), new Revisions(windowFor(0), graph, new Revision(64, 1)),
                OWNER.identity(), route));
        }

        @Override public void requestRegion(RobotRegional.Demand demand, QueryContext context) {
            require(demand.ticket().equals(ticket) && demand.body() == 4 && demand.world().equals(WORLD)
                    && demand.topology().equals(graph) && demand.region().equals(new Revision(100, 1))
                    && demand.reason() == RobotRegional.Reason.BRAKING_RESERVE
                    && demand.usefulTime().orElseThrow() == 0, "missing departure is urgent");
            ++demands;
        }

        @Override public Optional<RobotRegional.Permit> permitRegional(RobotRegional.Handoff handoff,
                                                                      QueryContext context) {
            require(handoff.ticket().equals(ticket) && handoff.body() == 4 && handoff.world().equals(WORLD)
                    && handoff.topology().equals(graph) && handoff.execution().equals(scene.owner)
                    && handoff.successor().revision() == handoff.current().revision() + 1,
                    "exact ownership and frontier pair");
            ++permits;
            if (mode == Case.REFUSED)
                return Optional.empty();
            if (mode == Case.STALE)
                graph = new Revision(3, 2);
            if (mode == Case.FOREIGN)
                handoff = new RobotRegional.Handoff(ticket, scene.owner, WORLD, graph, handoff.current(),
                    handoff.successor(), handoff.frontier(), 5, handoff.renewal());
            if (handoff.renewal().isPresent()) {
                var old = handoff.renewal().orElseThrow();
                ++renewals;
                var observed = scene.driver.current;
                require(old.previous().equals(permitFor(1)) && old.observationVersion() == observed.version()
                        && old.time() == observed.time() && handoff.frontier().equals(observed.state()),
                        "renewal binds the real frontier");
                if (mode == Case.REUSED)
                    return Optional.of(new RobotRegional.Permit(handoff, old.previous()));
            }
            return Optional.of(new RobotRegional.Permit(handoff, permitFor(permits)));
        }

        @Override public Optional<RobotRegional.Restart> restartRegional(RobotRegional.RestartKey key,
                Observation stopped, QueryContext context) {
            ++restarts;
            require(key.ticket().equals(ticket) && key.previous().equals(OWNER)
                    && key.topology().equals(graph) && key.world().equals(WORLD)
                    && key.destination() == GOAL && stopped.equals(scene.driver.current)
                    && stopped.owner().isEmpty() && stopped.state().equals(
                        displaced() ? RegionalRouteContract.withLateralOffset(scene.state(1), .25) : scene.state(1))
                    && stopped.version() == key.observationVersion(), "restart requires an actual stop");
            if (mode == Case.NO_MAPPING)
                return Optional.empty();
            scene.owner = new Revision(54, 2);
            scene.startWindow = (int)key.firstWindow().revision() - 1;
            var connector = Optional.ofNullable(connectorProfile).map(RegionalRestartContract::stopConnector);
            return Optional.of(new RobotRegional.Restart(key, 1, connector, 128, 54));
        }

        boolean displaced() {
            return mode == Case.DISPLACED || mode == Case.NO_CONNECTOR;
        }
    }

    private static References sample(RobotJourney journey, Command command) {
        if (command.kind() != CommandKind.ADVANCE)
            return null;
        return journey.samplePending(command.sequence(), command.before().source(), WORK, BYTES)
            .references().orElseThrow();
    }

    private static RobotJourney.Limits limits(Case mode) {
        var limits = new Robot.Limits(new MissionInstance.Limits(2, 65536, 65536, 0, 0),
            16 * BYTES, 1, 65536, mode == Case.PLANNING ? 1 : WORK, WORK, 4096, 65536,
            mode == Case.TRANSPORT ? 1 : 65536,
            mode == Case.SLOW || mode == Case.TIMED ? OptionalLong.of(20_000_000) : OptionalLong.empty());
        return new RobotJourney.Limits(limits, 16384, 32768, 8192);
    }

    private static void robot(Scene scene, Case mode, NavigationProfile profile) {
        robot(scene, mode, profile, null, null);
    }

    private static void robot(Scene scene, Case mode, NavigationProfile profile,
                              SearchRegistry registry, NavigationProfile connectorProfile) {
        var host = new Host(scene, mode);
        host.connectorProfile = connectorProfile;
        var builder = Robot.builder(51, 4).usingProfile(profile);
        var opened = (registry == null ? builder.regional() : builder.regional(registry)).host(host)
            .navigateTo(MissionValue.integer(GOAL), limits(mode), WORK, 0);
        require(opened.journey().isPresent(), "regional open " + opened.status());
        try (var journey = opened.journey().orElseThrow()) {
            boolean disturbed = false, verifiedDelay = false;
            for (int tick = 0; tick < 160 && !journey.finished(); ++tick) {
                var step = journey.tick(tick, scene.driver.current, STEP, WORK);
                if (step.cause().isPresent())
                    throw new AssertionError("regional callback", step.cause().orElseThrow());
                if (host.delayed && !verifiedDelay) {
                    var state = journey.navigation().orElseThrow();
                    var frame = state.frame().orElseThrow();
                    require(frame.stop() == NavigationFrame.Stop.TIME_LIMIT && frame.overran() &&
                                frame.steps() == 0 && frame.preparation().credits() > 0 &&
                                frame.validation().credits() == 0 && frame.memory().isPresent() &&
                                frame.workUsed() == state.regional().orElseThrow().planningWork() &&
                                step.command().isEmpty() && host.permits == 0,
                            "late acquisition must not start a search or publish a movement");
                    verifiedDelay = true;
                }
                if (mode == Case.TRANSPORT && step.status() == MissionStatus.MEMORY_LIMIT) {
                    journey.cancel();
                    continue;
                }
                if (step.command().isEmpty())
                    continue;
                var command = step.command().orElseThrow();
                if (command.kind() == CommandKind.BEGIN || command.kind() == CommandKind.TRANSITION) {
                    var progress = journey.navigation().orElseThrow().regional().orElseThrow();
                    scene.peak = Math.max(scene.peak, progress.residentBytes());
                    require(progress.planningWork() <= WORK && progress.executionWork() <= WORK,
                            "cumulative planning and execution grants");
                }
                var refs = sample(journey, command);
                var receipt = scene.apply(command, refs);
                if (!disturbed && command.kind() == CommandKind.ADVANCE
                        && command.regionalContinuation().isPresent()) {
                    disturbed = true;
                    if (mode == Case.RESTART || mode == Case.NO_MAPPING)
                        host.graph = new Revision(3, 2);
                    if (mode == Case.RENEW || mode == Case.REUSED || host.displaced()) {
                        var old = scene.driver.current;
                        scene.driver.current = new Observation(4, WORLD, old.version() + 1, old.time(),
                            RegionalRouteContract.withLateralOffset(old.state(), host.displaced() ? .25 : .125), old.owner());
                    }
                }
                require(journey.receiveMovement(receipt, WORK).status() == MissionStatus.READY,
                        "regional physical receipt accepted");
            }
            var navigation = journey.navigation().orElseThrow();
            require(journey.finished() && scene.driver.current.owner().isEmpty()
                    && journey.pendingMovement().isEmpty() && navigation.ticket().equals(host.ticket),
                    "no orphan command or body");
            if (mode == Case.TRANSPORT || mode == Case.PLANNING || mode == Case.RESIDENCE) {
                require(journey.phase() != RobotJourney.Phase.ARRIVED && scene.driver.effects == 0,
                        "a refused budget cannot move the body");
                return;
            }
            require(verifiedDelay == (mode == Case.SLOW), "observe the slow provider once");
            require(navigation.frame().isPresent() == (mode == Case.TIMED || mode == Case.SLOW),
                    "only opted-in journeys retain frame measurements");
            var progress = navigation.regional().orElseThrow();
            require(progress.residentBytes() == 0 && progress.confirmedTransfers() == scene.transfers
                    && host.demands == (mode == Case.LATE ? 1 : mode == Case.MISSING ? 2 : 0)
                    && host.renewals == (mode == Case.RENEW || mode == Case.REUSED ? 1 : 0)
                    && host.restarts == (mode == Case.RESTART || mode == Case.NO_MAPPING || host.displaced() ? 1 : 0),
                    "bounded callbacks, confirmed transfers and released windows for " + mode + " " + progress);
            switch (mode) {
                case READY, TIMED, SLOW, LATE, RENEW, RESTART, DISPLACED -> {
                    require(journey.phase() == RobotJourney.Phase.ARRIVED
                            && progress.restarts() == host.restarts && !progress.restarting()
                            && navigation.execution().orElseThrow().arrival().isPresent(),
                            "observed global arrival for " + mode + " " + progress);
                    scene.verify();
                }
                case NO_MAPPING, NO_CONNECTOR, REUSED -> {
                    require(journey.phase() == RobotJourney.Phase.FAILED, "no unapproved restart");
                    try (var stop = journey.stopped(new NavigationStop.Limits(BYTES, BYTES)).orElseThrow()) {
                        require(stop.info().observation().equals(scene.driver.current),
                                "actual stopped body remains observable");
                    }
                }
                default -> require(journey.phase() == RobotJourney.Phase.FAILED && scene.driver.effects == 0,
                                   "unauthorized first successor blocks departure");
            }
        }
    }

    private static void measure(boolean automatic, int warmup, int count) {
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        long id = Thread.currentThread().threadId();
        for (int i = -warmup; i < count; ++i) {
            for (var kind : DetailKind.values()) {
                var scene = new Scene(kind, false);
                long bytes = bean.getThreadAllocatedBytes(id), cpu = bean.getCurrentThreadCpuTime();
                long start = System.nanoTime();
                try (var profile = refinementProfile(2048)) {
                    if (automatic)
                        robot(scene, Boolean.getBoolean("rgn.benchmark.frame") ? Case.TIMED : Case.READY, profile);
                    else
                        scene.manual(profile);
                }
                long elapsed = System.nanoTime() - start;
                cpu = bean.getCurrentThreadCpuTime() - cpu;
                bytes = bean.getThreadAllocatedBytes(id) - bytes;
                scene.verify();
                if (i >= 0)
                    System.out.println("sample " + kind + " " + (scene.firstCommand - start) + " "
                        + (scene.firstMotion - start) + " " + elapsed + " " + cpu + " " + bytes
                        + " " + scene.validations + " " + scene.driver.effects + " " + scene.peak);
            }
        }
    }

    // Same supported linear motion as the C++ translated single-anchor fixture.
    private static final class Relay implements RobotHost, RegionalRoute.Host {
        private static final Revision LIVE = new Revision(9, 1);
        private static final Revision WINDOW = new Revision(4, 1);
        private static final Vec3 VELOCITY = new Vec3(1, 0, 0);
        private final int count;
        private final ExecutionDriver driver = new ExecutionDriver(1, LIVE, endpoint(0));

        Relay(int count) { this.count = count; }

        private static State endpoint(long index) {
            return new State(new Vec3(10.5 + 2 * index, .5, .5), VELOCITY,
                             OptionalLong.of(1 + index), 7);
        }

        @Override public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
            return Reading.observed(Truth.TRUE);
        }

        @Override public RegionalRoute.Evaluation evaluate(long state, long work) {
            return new RegionalRoute.Evaluation(Status.READY, 0, 0);
        }
        @Override public RegionalRoute.Expansion expand(long state, long capacity, long work) {
            return new RegionalRoute.Expansion(Status.READY, state == count ? List.of()
                : List.of(new RegionalRoute.Edge(state + 1, 1, 1, 0)), 0);
        }
        @Override public RegionalRoute.AnchorLookup anchor(long state, long work) {
            return new RegionalRoute.AnchorLookup(Status.READY,
                new RegionalRoute.Anchor(new Revision(2 + state, 1), 0), 0);
        }
        @Override public RegionalRoute.PortLookup port(long from, long to, long action, long work) {
            require(from < count && to == from + 1 && action == 1, "linear crossing");
            var model = new CubicMovement(new Revision(5, 1), 4, 4, 4, 2, 0, 2, 1, 0, 0,
                                          MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
                                          EndpointSupport.ANY);
            return new RegionalRoute.PortLookup(Status.READY,
                Optional.of(new RegionalRoute.Port(0, 0, model)), 0);
        }

        @Override public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                            QueryContext context) {
            var world = RequestWorld.create(new AgentPlanRequest.World(LIVE, REST,
                (body, phase, bounds, work) -> {
                    require(body == 1 && phase.initial().hostState() == 7
                            && phase.terminal().hostState() == 7 && phase.initial().velocity().equals(VELOCITY)
                            && phase.terminal().velocity().equals(VELOCITY), "supported crossing");
                    return new MovementValidator.Validation(Status.READY, 1);
                }));
            var detail = new RobotRegional.Declared((id, bytes, work) -> {
                long index = id.identity() - 2;
                double x = 10 + 2 * index;
                var bounds = new Bounds(new Vec3(x, 0, 0), new Vec3(x + 1, 1, 1));
                var nodes = List.of(new RegionalRefinement.Node(endpoint(index), 0, 0));
                return new RegionalRefinement.Load(Status.READY,
                    new RegionalRefinement.Region(id, bounds, nodes, List.of(), true), 1);
            });
            var route = new RobotRegional.Route(this, () -> GRAPH, true, detail, 0, count,
                new RobotRegional.Limits(2, 4096, 4096, 4096, 1 << 17, 0, 0), 1, STEP, STEP);
            return NavigationInput.ready(Route.regional(world, driver.current, endpoint(count),
                new Revisions(WINDOW, GRAPH, new Revision(64, 1)), OWNER.identity(), route));
        }

        @Override public Optional<RobotRegional.Permit> permitRegional(RobotRegional.Handoff handoff,
                                                                      QueryContext context) {
            return Optional.of(new RobotRegional.Permit(handoff, new Revision(60, handoff.successor().revision())));
        }

        void trace(NavigationProfile profile) {
            var opened = Robot.builder(51, 1).usingProfile(profile).regional().host(this)
                .navigateTo(MissionValue.integer(count), limits(Case.READY), WORK, 0);
            try (var journey = opened.journey().orElseThrow()) {
                for (int tick = 0; tick < 96 && !journey.finished(); ++tick) {
                    var next = journey.tick(tick, driver.current, STEP, WORK);
                    if (next.cause().isPresent())
                        throw new AssertionError("regional parity callback", next.cause().orElseThrow());
                    if (next.command().isEmpty())
                        continue;
                    var command = next.command().orElseThrow();
                    var refs = sample(journey, command);
                    var receipt = driver.apply(command, refs, state -> {
                        // The unit-speed fixture uses a 1e-12 resolution velocity sensor.
                        // Assert the raw integration error before publishing its reading.
                        var v = state.velocity();
                        require(Math.abs(v.x() - 1) <= 1e-12 && v.y() == 0 && v.z() == 0,
                                "constant-speed integration error");
                        var measured = new Vec3(Math.rint(v.x() * 1e12) / 1e12, v.y(), v.z());
                        return new State(state.position(), measured,
                            command.phaseFinal() ? command.phase().terminal().support()
                                                 : OptionalLong.empty(), state.hostState());
                    });
                    require(journey.receiveMovement(receipt, WORK).status() == MissionStatus.READY,
                            "regional parity receipt");
                    var sample = driver.current;
                    System.out.printf(Locale.ROOT,
                        "rgn-regional %d %s %d %d %d %d %d %.6f %.6f %.6f %d %d%n",
                        count, command.kind(), command.sequence(), command.execution().identity(),
                        command.regionalRevision().orElseThrow().revision(),
                        command.regionalContinuation().map(Revision::revision).orElse(0L),
                        sample.version(), sample.time(), sample.state().position().x(),
                        sample.state().velocity().x(), sample.state().support().orElse(0),
                        sample.owner().isEmpty() ? 1 : 0);
                }
                var progress = journey.navigation().orElseThrow().regional().orElseThrow();
                require(journey.phase() == RobotJourney.Phase.ARRIVED && driver.current.state().equals(endpoint(count))
                        && progress.confirmedTransfers() == count - 1 && progress.residentBytes() == 0,
                        "physical parity arrival " + journey.phase() + " " + driver.current + " " + progress);
            }
        }
    }

    private static void source(Case mode) {
        try (var fixture = new JniRegionalPlanContract.Fixture();
             var profile = fixture.selectedProfile()) {
            fixture.missing = mode == Case.MISSING;
            fixture.stale = mode == Case.STALE;
            var body = JniRegionalPlanContract.BODY;
            var driver = new ExecutionDriver(body, fixture.host.revision, JniMovementSourceContract.state(0));
            var host = new RobotHost() {
                @Override public Reading read(Predicate id, ObservationView view, QueryContext context) {
                    return Reading.observed(Truth.TRUE);
                }

                @Override public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                                    QueryContext context) {
                    var route = new RobotRegional.Route(
                        new JniRegionalPlanContract.SourceGuideHost(1, 0, 0, 2), () -> GRAPH, true,
                        new RobotRegional.Source(fixture::loadSource), 0, 1,
                        new RobotRegional.Limits(2, BYTES, BYTES, 4096, BYTES, 0, 0), 1, STEP, STEP);
                    return NavigationInput.ready(Route.regional(fixture.host, driver.current,
                        JniMovementSourceContract.state(2), new Revisions(windowFor(0), GRAPH,
                        new Revision(64, 1)), OWNER.identity(), route));
                }
            };
            var opened = Robot.builder(51, body).usingProfile(profile).regional().host(host)
                .navigateTo(MissionValue.integer(1), limits(mode), WORK, 0);
            try (var journey = opened.journey().orElseThrow()) {
                for (int tick = 0; tick < 96 && !journey.finished(); ++tick) {
                    var next = journey.tick(tick, driver.current, STEP, WORK);
                    if (next.cause().isPresent())
                        throw new AssertionError("regional source callback", next.cause().orElseThrow());
                    if (next.command().isEmpty())
                        continue;
                    var command = next.command().orElseThrow();
                    var samples = sample(journey, command);
                    require(journey.receiveMovement(driver.apply(command, samples), WORK).status()
                                == MissionStatus.READY, "custom source receipt");
                }
                var progress = journey.navigation().orElseThrow().regional().orElseThrow();
                require(fixture.loads == 1 && journey.finished() && progress.residentBytes() == 0
                        && driver.current.owner().isEmpty(), "one source lease retired " + progress);
                if (mode == Case.READY) {
                    var observed = driver.current.state();
                    var expected = JniMovementSourceContract.state(2);
                    require(journey.phase() == RobotJourney.Phase.ARRIVED && driver.effects > 0
                            && observed.position().equals(expected.position())
                            && Math.abs(observed.velocity().x() - expected.velocity().x()) <= 1e-12
                            && observed.velocity().y() == 0 && observed.velocity().z() == 0
                            && observed.support().equals(expected.support())
                            && observed.hostState() == expected.hostState(),
                            "custom source arrival " + progress);
                } else
                    require(journey.phase() == RobotJourney.Phase.FAILED && driver.effects == 0,
                            "unavailable source refuses departure");
            }
        }
    }

    private static void test(String category) {
        if (category.equals("source")) {
            for (var mode : List.of(Case.READY, Case.MISSING, Case.STALE))
                source(mode);
            return;
        }
        if (category.equals("parity")) {
            try (var profile = refinementProfile(2048)) {
                for (int n = 1; n <= 3; ++n)
                    new Relay(n).trace(profile);
            }
            return;
        }
        for (var kind : DetailKind.values()) {
            switch (category) {
                case "windows" -> {
                    var manual = new Scene(kind, true);
                    var automatic = new Scene(kind, true);
                    try (var profile = refinementProfile(2048)) {
                        manual.manual(profile);
                        manual.verify();
                        robot(automatic, Case.READY, profile);
                        var delayed = new Scene(kind, true);
                        robot(delayed, Case.SLOW, profile);
                        require(delayed.trace.equals(manual.trace) && delayed.peak == manual.peak &&
                                    delayed.validations == manual.validations,
                                "resuming after a late load preserves effects, validation and residence");
                    }
                    require(manual.trace.equals(automatic.trace) && manual.peak == automatic.peak
                            && manual.validations == automatic.validations,
                            "public manual and Robot traces, validations and residence agree");
                    System.out.println(kind + " matched " + manual.trace.size() + " effects");
                }
                case "registry" -> {
                    var factory = new DelegatingSearchFixture();
                    factory.key = "rgn.dijkstra";
                    var key = RegionalRouteContract.PHYSICAL_SEARCH;
                    try (var registry = RegionalRouteContract.searchRegistry(key, factory, 2);
                         var profile = refinementProfile(2048, key)) {
                        robot(new Scene(kind, false), Case.READY, profile, registry, null);
                        require(factory.created == GOAL + 1 && factory.closed == factory.created
                                && registry.inspect().liveJavaQueries() == 0,
                                "one guide and three physical queries use and release the chosen registry");
                    }
                }
                case "permissions" -> {
                    try (var profile = refinementProfile(2048)) {
                        for (var mode : List.of(Case.REFUSED, Case.FOREIGN, Case.STALE))
                            robot(new Scene(kind, false), mode, profile);
                    }
                }
                case "resources" -> {
                    try (var profile = refinementProfile(2048)) {
                        for (var mode : List.of(Case.TRANSPORT, Case.PLANNING, Case.RESIDENCE))
                            robot(new Scene(kind, false), mode, profile);
                        if (kind != DetailKind.DECLARED) {
                            robot(new Scene(kind, false), Case.MISSING, profile);
                            robot(new Scene(kind, false), Case.LATE, profile);
                        }
                    }
                }
                case "recovery" -> {
                    var recovery = new NavigationRecovery(
                        Optional.of(new NavigationRecovery.DeviationLimits(.125, 0)),
                        Continuation.REPLAN, Continuation.REPLAN, false);
                    try (var profile = RegionalRouteContract.refinementProfile(2048, null, recovery)) {
                        for (var mode : List.of(Case.RENEW, Case.REUSED, Case.RESTART, Case.NO_MAPPING))
                            robot(new Scene(kind, false), mode, profile);
                        if (kind != DetailKind.DECLARED) {
                            try (var connector = RegionalRestartContract.connectorProfile(kind)) {
                                robot(new Scene(kind, false), Case.DISPLACED, profile, null, connector);
                            }
                            robot(new Scene(kind, false), Case.NO_CONNECTOR, profile);
                        }
                    }
                }
                default -> throw new IllegalArgumentException(category);
            }
        }
        System.out.println("JNI regional Robot " + category + " passed");
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        if (args.length == 4 && (args[1].equals("manual") || args[1].equals("robot")))
            measure(args[1].equals("robot"), Integer.parseInt(args[2]), Integer.parseInt(args[3]));
        else
            test(args[args.length - 1]);
    }
}
