// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.mission.MissionAction;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionCondition.Truth;
import rgn.mission.MissionInstance.ObservationView;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotRegional;
import rgn.mission.RobotTrace;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.regional.RegionalRefinement;
import rgn.navigation.regional.RegionalRoute;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.JniRegionalRobotContract.standardLimits;
import static rgn.RegionalRouteContract.REST;

/** Supported unit-speed crossings, with at most two resident windows. */
final class RegionalStreamContract implements RobotHost, RegionalRoute.Host, RobotJourney.Target {
    private static final long BYTES = 1 << 21, WORK = 1 << 24;
    private static final Revision GRAPH = new Revision(3, 1);
    private static final Revision OWNER = new Revision(53, 1);
    private static final double STEP = .25;

    private static void require(boolean valid, String message) {
        if (!valid)
            throw new AssertionError(message);
    }

    private record Effect(Command command, Observation observation) {}

    private static final Revision LIVE = new Revision(9, 1);
    private static final Revision WINDOW = new Revision(4, 1);
    private static final Vec3 VELOCITY = new Vec3(1, 0, 0);
    private final int count;
    private final ExecutionDriver driver = new ExecutionDriver(1, LIVE, endpoint(0));

    private enum Mode { READY, DELAYED, MISSING, CLOSED, COLLISION, GAP, QUOTA }
    private final Mode mode;
    private final long cap;
    private long absent, peak;
    private int loads, demands, sweeps;
    private boolean publish;
    private final List<Effect> effects = new ArrayList<>();

    private RegionalStreamContract(int count, Mode mode) {
        this.count = count;
        this.mode = mode;
        cap = mode == Mode.QUOTA ? 1 : 1 << 17;
        absent = switch (mode) {
            case DELAYED -> 4;
            case MISSING -> 3;
            case GAP -> 5;
            default -> 0;
        };
    }

    private static State endpoint(long index) {
        return new State(new Vec3(10.5 + 2 * index, .5, .5), VELOCITY, OptionalLong.of(1 + index),
                         7);
    }

    @Override
    public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
        return Reading.observed(Truth.TRUE);
    }

    @Override
    public RegionalRoute.Evaluation evaluate(long state, long work) {
        return new RegionalRoute.Evaluation(Status.READY, 0, 0);
    }
    @Override
    public RegionalRoute.Expansion expand(long state, long capacity, long work) {
        return new RegionalRoute.Expansion(
            Status.READY,
            state == count || (mode == Mode.CLOSED && state == 1)
                ? List.of()
                : List.of(new RegionalRoute.Edge(state + 1, 1, 1, 0)),
            0);
    }
    @Override
    public RegionalRoute.AnchorLookup anchor(long state, long work) {
        return new RegionalRoute.AnchorLookup(
            Status.READY, new RegionalRoute.Anchor(new Revision(2 + state, 1), 0), 0);
    }
    @Override
    public RegionalRoute.PortLookup port(long from, long to, long action, long work) {
        require(from < count && to == from + 1 && action == 1, "linear crossing");
        var model =
            new CubicMovement(new Revision(5, 1), 4, 4, 4, 2, 0, 2, 1, 0, 0, MovementMetric.SPATIAL,
                              Contact.ENDPOINT_SUPPORT, EndpointSupport.ANY);
        return new RegionalRoute.PortLookup(Status.READY,
                                            Optional.of(new RegionalRoute.Port(0, 0, model)), 0);
    }

    @Override
    public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                             QueryContext context) {
        var world = new MovementWorld() {
            @Override
            public Metadata metadata() {
                return new Metadata(LIVE, REST);
            }
            @Override
            public Check validate(Candidate candidate, MovementTrajectory path) {
                var phase = candidate.phase();
                require(candidate.source().equals(LIVE) && candidate.body() == 1 &&
                            path.consume(1) && phase.initial().hostState() == 7 &&
                            phase.terminal().hostState() == 7 &&
                            phase.initial().velocity().equals(VELOCITY) &&
                            phase.terminal().velocity().equals(VELOCITY),
                        "supported crossing");
                var bounds = path.bounds(0, path.duration()).value().orElseThrow();
                ++sweeps;
                boolean collision = mode == Mode.COLLISION && bounds.minimum().x() <= 11 &&
                                    bounds.maximum().x() >= 11;
                return new Check(collision ? MovementStatus.REFUSED : MovementStatus.READY,
                                 collision ? MovementRefusal.COLLISION : MovementRefusal.NONE,
                                 MovementCoverage.WHOLE_MOVEMENT, LIVE);
            }
        };
        var detail = new RobotRegional.Declared((id, bytes, work) -> {
            ++loads;
            if (id.identity() == absent)
                return new RegionalRefinement.Load(Status.MISSING_DATA, null, 1);
            long index = id.identity() - 2;
            double x = 10 + 2 * index;
            var bounds = new Bounds(new Vec3(x, 0, 0), new Vec3(x + 1, 1, 1));
            var nodes = List.of(new RegionalRefinement.Node(endpoint(index), 0, 0));
            return new RegionalRefinement.Load(
                Status.READY, new RegionalRefinement.Region(id, bounds, nodes, List.of(), true), 1);
        });
        var route = new RobotRegional.Route(
            this,
            ()
                -> GRAPH,
            true, detail, 0, count, new RobotRegional.Limits(2, 4096, 4096, 4096, cap, 2, 0), 1,
            STEP, STEP);
        return NavigationInput.ready(Route.regional(
            world, driver.current, endpoint(count),
            new Revisions(WINDOW, GRAPH, new Revision(64, 1)), OWNER.identity(), route));
    }

    @Override
    public Optional<RobotRegional.Permit> permitRegional(RobotRegional.Handoff handoff,
                                                         QueryContext context) {
        return Optional.of(
            new RobotRegional.Permit(handoff, new Revision(60, handoff.successor().revision())));
    }

    @Override
    public void requestRegion(RobotRegional.Demand demand, QueryContext context) {
        require(demand.body() == 1 && demand.world().equals(LIVE) &&
                    demand.topology().equals(GRAPH) &&
                    demand.region().equals(new Revision(absent, 1)),
                "requested missing region");
        ++demands;
        if (mode == Mode.GAP) {
            require(driver.current.owner().isPresent() &&
                        demand.reason() == RobotRegional.Reason.PREFETCH &&
                        demand.usefulTime().orElseThrow() > 0,
                    "prefetch while moving");
        } else {
            require(driver.current.owner().isEmpty() &&
                        demand.reason() == RobotRegional.Reason.BRAKING_RESERVE,
                    "urgent departure");
            publish = mode == Mode.DELAYED;
        }
    }

    private void restore(Observation observation, byte[] events) {
        require(publish ? events.length == 1 && events[0] == 1 : events.length == 0,
                "ordered publication");
        if (publish) {
            absent = 0;
            publish = false;
        }
        driver.current = observation;
    }

    @Override
    public Receipt reconcile(Revision execution, long sequence, QueryContext context) {
        throw new AssertionError("unexpected lost receipt");
    }

    @Override
    public Receipt submit(Command command, Optional<SampleResult> samples, QueryContext context) {
        require(context.consume(1), "physical credit");
        return apply(command, samples);
    }

    private Receipt apply(Command command, Optional<SampleResult> samples) {
        var refs = samples.map(s -> s.references().orElseThrow()).orElse(null);
        require((refs != null) == (command.kind() == CommandKind.ADVANCE), "sample each advance");
        var receipt = driver.apply(command, refs, state -> {
            // The unit-speed fixture uses a 1e-12 resolution velocity sensor.
            var v = state.velocity();
            require(Math.abs(v.x() - 1) <= 1e-12 && v.y() == 0 && v.z() == 0,
                    "constant-speed integration error");
            var measured = new Vec3(Math.rint(v.x() * 1e12) / 1e12, v.y(), v.z());
            return new State(state.position(), measured,
                             command.phaseFinal() ? command.phase().terminal().support()
                                                  : OptionalLong.empty(),
                             state.hostState());
        });
        effects.add(new Effect(command, driver.current));
        return receipt;
    }

    private Robot.Builder builder(NavigationProfile profile) {
        return Robot.builder(51, 1).usingProfile(profile).regional().host(this);
    }

    private RobotTrace.Scenario scene() {
        return new RobotTrace.Scenario(
            new Revision(5, 1), new Revision(7, 1), LIVE, 1, 1, 1,
            "Dijkstra 2048 2048 2097152 L=4096 step=.25 retries=2 supported v=1 duration=2 model=5/1 owner=53"
                .getBytes(StandardCharsets.UTF_8),
            ("unit tiles x=10+2i region=2+i y=z=.5 anchor=0 count=" + count + " stream=" + mode +
             " cap=" + cap)
                .getBytes(StandardCharsets.UTF_8));
    }

    private RobotRegional.Progress run(NavigationProfile profile, boolean automatic) {
        var actuation =
            automatic ? Optional.of(new RobotJourney.Actuation(
                            this, WORK, BYTES, Optional.of(new RobotJourney.Sampling(WORK, BYTES))))
                      : Optional.<RobotJourney.Actuation>empty();
        var goal = MissionValue.integer(count);
        var opened = builder(profile).navigateTo(goal, standardLimits(), WORK, 0, actuation);
        try (var journey = opened.journey().orElseThrow()) {
            var trace = new RobotTrace.Limits(1 << 18, 1);
            if (!automatic)
                require(journey.startRecording(scene(), trace) == RobotTrace.Status.READY,
                        "start stream capture");
            for (int tick = 0; tick < 512 && !journey.finished(); ++tick) {
                byte[] events = publish ? new byte[] {1} : new byte[0];
                restore(driver.current, events);
                var next = automatic ? journey.tick(tick, driver.current, STEP, WORK)
                                     : journey.tickRecorded(tick, driver.current, STEP, WORK,
                                                            Optional.empty(), events);
                if (next.cause().isPresent())
                    throw new AssertionError("regional callback", next.cause().orElseThrow());
                if (next.command().isPresent()) {
                    require(!automatic, "single dispatch");
                    var command = next.command().orElseThrow();
                    var samples =
                        command.kind() == CommandKind.ADVANCE
                            ? Optional.of(journey.samplePending(
                                  command.sequence(), command.before().source(), WORK, BYTES))
                            : Optional.<SampleResult>empty();
                    var receipt = apply(command, samples);
                    require(journey.receiveMovement(receipt, WORK).status() == MissionStatus.READY,
                            "settled receipt");
                }
                var progress = journey.navigation().flatMap(Robot.Navigation::regional);
                if (progress.isPresent())
                    peak = Math.max(peak, progress.orElseThrow().residentBytes());
                require(peak <= cap, "combined resident ceiling");
            }
            var progress = journey.navigation().orElseThrow().regional().orElseThrow();
            require(journey.finished() && journey.pendingMovement().isEmpty() &&
                        progress.residentBytes() == 0 && driver.current.owner().isEmpty(),
                    "terminal release");
            verifyOutcome(progress, journey.phase());
            if (!automatic) {
                var capture = journey.capture();
                require(capture.status() == RobotTrace.Status.COMPLETE, "bounded stream capture");
                var offline = new RegionalStreamContract(count, mode);
                var replay =
                    new RobotTrace.Replay(capture.bytes(), offline.scene(), trace, 1024 * WORK,
                                          (now, o, step, events) -> {
                                              offline.restore(o, events);
                                              return Optional.of(new RobotTrace.Restored());
                                          });
                var report =
                    offline.builder(profile).replayTo(goal, standardLimits(), WORK, 0, replay);
                require(report.status() == RobotTrace.Status.COMPLETE &&
                            report.receipts() == effects.size() && offline.effects.isEmpty() &&
                            offline.loads == loads && offline.demands == demands,
                        "stream replay " + mode + " " + report);
            }
            return progress;
        }
    }

    private void verifyOutcome(RobotRegional.Progress progress, RobotJourney.Phase phase) {
        if (mode == Mode.READY || mode == Mode.DELAYED) {
            require(phase == RobotJourney.Phase.ARRIVED &&
                        driver.current.state().equals(endpoint(count)) &&
                        progress.confirmedTransfers() == count - 1 && effects.size() == 9 * count &&
                        peak > 0 && demands == (mode == Mode.DELAYED ? 1 : 0),
                    "physical arrival " + progress);
            return;
        }
        require(phase == RobotJourney.Phase.FAILED, "terminal refusal");
        if (mode == Mode.GAP) {
            var state = driver.current.state();
            require(progress.status() == Status.MISSING_DATA &&
                        progress.confirmedTransfers() == 1 && demands == 1 &&
                        state.velocity().equals(REST) && state.position().x() > 12.5 &&
                        state.position().x() < 13 && effects.size() == 11 &&
                        effects.getLast().command().kind() == CommandKind.INTERRUPT,
                    "confirmed brake " + progress);
            return;
        }
        require(effects.isEmpty() && driver.current.version() == 1, "no departure");
        var expected = switch (mode) {
            case QUOTA -> Status.MEMORY_LIMIT;
            case MISSING -> Status.MISSING_DATA;
            default -> Status.NO_PATH;
        };
        require(progress.status() == expected && demands == (mode == Mode.MISSING ? 2 : 0) &&
                    (mode != Mode.CLOSED || loads == 0) && (mode != Mode.COLLISION || sweeps > 0),
                "refusal " + mode + " " + progress);
    }

    private void emit(String prefix) {
        for (var effect : effects) {
            var sample = effect.observation();
            var command = effect.command();
            System.out.printf(
                Locale.ROOT, "%s %d %s %d %d %d %d %d %.6f %.6f %.6f %d %d%n", prefix, count,
                command.kind(), command.sequence(), command.execution().identity(),
                command.regionalRevision().map(Revision::revision).orElse(0L),
                command.regionalContinuation().map(Revision::revision).orElse(0L), sample.version(),
                sample.time(), sample.state().position().x(), sample.state().velocity().x(),
                sample.state().support().orElse(0), sample.owner().isEmpty() ? 1 : 0);
        }
    }

    static void verify(NavigationProfile profile, boolean parity) {
        if (parity) {
            for (int count = 1; count <= 3; ++count) {
                var relay = new RegionalStreamContract(count, Mode.READY);
                relay.run(profile, true);
                relay.emit("rgn-regional");
            }
            return;
        }
        long peak = 0;
        record Scene(int count, Mode mode) {}
        for (var scene : List.of(new Scene(3, Mode.READY), new Scene(8, Mode.DELAYED),
                                 new Scene(24, Mode.READY), new Scene(3, Mode.MISSING),
                                 new Scene(3, Mode.CLOSED), new Scene(3, Mode.COLLISION),
                                 new Scene(4, Mode.GAP), new Scene(3, Mode.QUOTA))) {
            var count = scene.count();
            var mode = scene.mode();
            var explicit = new RegionalStreamContract(count, mode);
            var automatic = new RegionalStreamContract(count, mode);
            var result = explicit.run(profile, false);
            require(automatic.run(profile, true).equals(result) &&
                        explicit.effects.equals(automatic.effects) &&
                        explicit.peak == automatic.peak && explicit.demands == automatic.demands &&
                        explicit.loads == automatic.loads,
                    "equivalent stream " + mode);
            if (!explicit.effects.isEmpty()) {
                if (peak == 0)
                    peak = explicit.peak;
                require(explicit.peak == peak, "bounded window residence");
            }
            explicit.emit("rgn-stream");
        }
    }
}
