// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static java.nio.charset.StandardCharsets.US_ASCII;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Triangle;
import rgn.geometry.Vec3;
import rgn.mission.MissionAction;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionInstance.ObservationView;
import rgn.mission.MissionInstance;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.navigation.ground.GroundSamplingProvider;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** One body crosses a gap from a supported or already airborne observation. */
public final class JniMixedJourneyContract {
    private static final long WORK = 1000000, BYTES = 1 << 20, BODY = 41;
    private static final Revision WORLD = new Revision(53, 1), PROFILE = new Revision(73, 1);
    private static final MissionValue DESTINATION = MissionValue.integer(2);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final double STEP = .125, HALF = .25;
    private static final RobotJourney.Limits LIMITS = new RobotJourney.Limits(
        new Robot.Limits(new MissionInstance.Limits(2, BYTES, BYTES, 0, 0), 16 * BYTES, 2, BYTES,
                         WORK, WORK, 64, BYTES, BYTES),
        BYTES, BYTES, BYTES);
    private enum Exit { VERIFIED, ENDPOINTS, DISCONNECTED }
    private static void require(boolean valid, String message) {
        if (!valid)
            throw new AssertionError(message);
    }
    private static OptionalLong support(Vec3 p) {
        if (p.y() != HALF || p.z() < HALF || p.z() > 8 - HALF)
            return OptionalLong.empty();
        if (p.x() >= HALF && p.x() <= 6 - HALF)
            return OptionalLong.of(1);
        if (p.x() >= 10 + HALF && p.x() <= 16 - HALF)
            return OptionalLong.of(2);
        return OptionalLong.empty();
    }
    private static State platform(double x) {
        var p = new Vec3(x, HALF, 4);
        return new State(p, ZERO, support(p), 0);
    }
    private static State air(double x, double vy) {
        return new State(new Vec3(x, 4, 4), new Vec3(0, vy, 0), OptionalLong.empty(), 0);
    }
    private static MovementCatalogue.Entry entry(String name, int id, EndpointSupport ends,
                                                 double distance, List<Double> durations) {
        var model =
            new MovementDescription(24, 64, 16, id == 3 ? 4 : 2, 1, 0, 0, MovementMetric.SPATIAL,
                                    ends == EndpointSupport.REQUIRED ? Contact.CONTINUOUS_SUPPORT
                                                                     : Contact.ENDPOINT_SUPPORT,
                                    ends, OptionalDouble.of(72), false, Optional.empty());
        return new MovementCatalogue.Entry(
            name, new MovementCatalogue.Declared(new Revision(51, id), model),
            new MovementCatalogue.Generation(distance, durations));
    }
    private static NavigationProfile profile() {
        var catalogueRevision = new Revision(70, 1);
        var moves = List.of(entry("surface", 1, EndpointSupport.REQUIRED, 3, List.of(1.0)),
                            entry("space", 2, EndpointSupport.FORBIDDEN, 12, List.of(2.0)),
                            entry("transfer", 3, EndpointSupport.ANY, 0, List.of(2.0, 4.0)));
        try (
            var catalog =
                MovementCatalogue
                    .create(catalogueRevision, moves,
                            new MovementCatalogue.Limits(8, 1024, 16, BYTES, BYTES, WORK, BYTES))
                    .catalogue()
                    .orElseThrow();
            var selected = catalog.select(new MovementCatalogue.SelectionLimits(8, 1024, 16, BYTES),
                                          "surface", "space", "transfer");
            var builder = NavigationProfile.profile(new ProfileComposition.Settings(
                new ProfileComposition.Revisions(new Revision(71, 1), PROFILE, new Revision(73, 3)),
                new NavigationProfile.SetupLimits(WORK, BYTES, 8, 1024, BYTES, BYTES),
                new ProfileComposition.CaptureLimits(256, 8, 8, 16, 16, BYTES),
                new ProfileComposition.StagingLimits(4096, 8, 65536, 8), 128, BYTES, 32, 65536))) {
            return builder.movements(selected)
                .commonRoutingDomains(Domain.GROUND, Domain.VOLUME)
                .routing(SearchStrategy.A_STAR)
                .repair(new NavigationProfile.RepairSettings(
                    new Revision(73, 2), IncrementalStrategy.LPA_STAR, 1 << 18, 32))
                .execution(new PreparationSettings(1e-7, 1e-7, 1e-7, STEP))
                .limits(new NavigationProfile.Limits(512, 4096, BYTES, 65536, 4096, 16, 1 << 18,
                                                     1 << 18, 4096))
                .resolve(catalogueRevision);
        }
    }
    private static NavigationContext scene(Domain initial, Exit exit) {
        var triangles = new ArrayList<Triangle>();
        for (double x : new double[] {0, 10}) {
            var a = new Vec3(x, 0, 0);
            var b = new Vec3(x, 0, 8);
            var c = new Vec3(x + 6, 0, 8);
            var d = new Vec3(x + 6, 0, 0);
            triangles.add(new Triangle(a, b, c));
            triangles.add(new Triangle(a, c, d));
        }
        var mesh = new Mesh(triangles, ZERO, Up.POSITIVE_Y,
                            new Bounds(new Vec3(-1, -1, -1), new Vec3(17, 2, 9)), .5, .25, 1, .25,
                            .25, .0001, 45, 1.3F, 12, 0, 0, 6);
        var sampler = new GroundSamplingProvider() {
            @Override
            public Acquisition acquire(long body, long available) {
                require(body == BODY && available > 0, "ground body");
                return new Acquisition(Status.READY, WORLD, 1);
            }
            @Override
            public Samples sample(long body, Revision policy, int polygon, Vec3 point,
                                  long capacity, long available) {
                var p = new Vec3(point.x(), HALF, point.z());
                var s = support(p);
                return new Samples(
                    Status.READY, s.isPresent() ? List.of(new State(p, ZERO, s, 0)) : List.of(), 1);
            }
        };
        var geometry = new NavigationContext.GeometryLimits(BYTES, BYTES, 4096);
        var ground = new NavigationSourceComposition.Ground(
            new NavigationSourceComposition.GroundBuild(new Revision(54, 1), mesh, geometry),
            new NavigationProfile.GroundSource(2, .5, 128, 1 << 18), sampler,
            new GroundSamplingProvider.Limits(2, BYTES), List.of("surface"));
        var volume = new NavigationSourceComposition.Volume(
            new NavigationSourceComposition.VolumeBuild(
                new Revision(55, 1),
                new VolumeRequest.Domain(ZERO, new Bounds(ZERO, new Vec3(16, 8, 8)), 3), geometry,
                (bounds, available) -> new VolumeHost.Classification(Status.READY, Region.FREE, 1)),
            List.of(new VolumeRequest.Variant(ZERO, 0)),
            new NavigationContext.VolumeSource(1 << 18, 1 << 18, 128), ZERO, List.of("space"),
            Optional.empty());
        var ports = List.of(new NavigationSourceComposition.Port(Domain.GROUND, platform(4)),
                            new NavigationSourceComposition.Port(Domain.VOLUME, air(4, 1)),
                            new NavigationSourceComposition.Port(Domain.VOLUME, air(12, -1)),
                            new NavigationSourceComposition.Port(Domain.GROUND, platform(12)));
        var links = List.of(new NavigationSourceComposition.Transfer(0, 1, "transfer", 2),
                            new NavigationSourceComposition.Transfer(1, 0, "transfer", 2),
                            new NavigationSourceComposition.Transfer(2, 3, "transfer", 2),
                            new NavigationSourceComposition.Transfer(3, 2, "transfer", 2));
        var setup = new NavigationSourceComposition(
            Optional.of(ground), Optional.of(volume), ports,
            exit == Exit.DISCONNECTED ? links.subList(0, 2) : links, initial, Domain.GROUND,
            new NavigationSourceComposition.Limits(16, 16, 16, 1024, 2 * BYTES, BYTES));
        return NavigationContext.composition(
            setup, new NavigationContext.Limits(32, 32, 32, BYTES, WORK, BYTES, BYTES));
    }
    private static final class World implements MovementWorld {
        private final Exit exit;
        int landings;
        World(Exit exit) { this.exit = exit; }
        @Override
        public Metadata metadata() {
            return new Metadata(WORLD, new Vec3(0, -8, 0));
        }
        @Override
        public Check validate(Candidate candidate, MovementTrajectory path) {
            require(candidate.source().equals(WORLD) && candidate.body() == BODY && path.consume(1),
                    "body and budget");
            var phase = candidate.phase();
            var from = phase.initial();
            var to = phase.terminal();
            var a = from.position();
            var b = to.position();
            require(from.hostState() == 0 && to.hostState() == 0 && phase.model().identity() == 51,
                    "model");
            var refusal = MovementRefusal.NONE;
            if (!support(a).equals(from.support()) || !support(b).equals(to.support()) ||
                (phase.model().revision() == 1 &&
                 (!from.support().equals(to.support()) || !ZERO.equals(from.velocity()) ||
                  !ZERO.equals(to.velocity()))))
                refusal = MovementRefusal.SUPPORT;
            else if (phase.model().revision() == 3 &&
                     (from.support().isPresent() == to.support().isPresent() || a.x() != b.x() ||
                      a.z() != b.z()))
                refusal = MovementRefusal.CAPABILITY;
            else {
                var bounds = path.bounds(0, path.duration()).value().orElseThrow();
                var low = bounds.minimum();
                var high = bounds.maximum();
                if (low.y() < HALF - 1e-7 ||
                    (low.x() <= 10 + HALF && high.x() >= 6 - HALF && low.y() <= 2 + HALF))
                    refusal = MovementRefusal.COLLISION;
            }
            if (refusal != MovementRefusal.NONE)
                return new Check(MovementStatus.REFUSED, refusal, MovementCoverage.WHOLE_MOVEMENT,
                                 WORLD);
            if (from.support().isEmpty() && to.support().orElse(0) == 2) {
                ++landings;
                if (exit == Exit.ENDPOINTS)
                    return new Check(MovementStatus.READY, MovementRefusal.NONE,
                                     MovementCoverage.ENDPOINTS, WORLD);
            }
            return new Check(MovementStatus.READY, MovementRefusal.NONE,
                             MovementCoverage.WHOLE_MOVEMENT, WORLD);
        }
    }
    private record Effect(CommandKind kind, Revision model, Receipt receipt) {}
    private record Case(int id, Domain initial, Exit exit) {
        State start() { return initial == Domain.GROUND ? platform(2) : air(4, 1); }
        RobotTrace.Scenario scene() {
            return new RobotTrace.Scenario(
                new Revision(6, 1), PROFILE, WORLD, BODY, 1, 1,
                "A* LPA* step .125 surface 3/1 space 12/2 transfer 0/2,4 v24 a64 control72"
                    .getBytes(US_ASCII),
                ("two platforms x0..6 10..16 y0 z0..8 gravity -8 barrier x6..10 y0..2 half .25 ports x4,12 y4 z4 variant " +
                 id)
                    .getBytes(US_ASCII));
        }
    }
    private static final class Pilot implements RobotHost, RobotJourney.Target {
        final Case scene;
        final ExecutionDriver driver;
        final World live, planning;
        final List<Effect> effects = new ArrayList<>();
        Pilot(Case scene) {
            this.scene = scene;
            driver = new ExecutionDriver(BODY, WORLD, scene.start());
            live = new World(scene.exit);
            planning = new World(scene.exit);
        }
        @Override
        public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
            throw new AssertionError("Unexpected predicate");
        }
        @Override
        public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                 QueryContext context) {
            require(order.input().equals(DESTINATION) && identity == BODY && context.consume(1),
                    "mixed intent");
            return NavigationInput.ready(new Route(
                live, planning, driver.current,
                new Endpoint(driver.current.state(), Optional.of(scene.initial)),
                new Endpoint(platform(14), Optional.of(Domain.GROUND)),
                new Revisions(new Revision(22, 1), new Revision(40, 1), new Revision(41, 1)), 800,
                Optional.empty()));
        }
        @Override
        public Receipt submit(Command command, Optional<SampleResult> samples,
                              QueryContext context) {
            require(context.consume(1), "physical credit");
            return apply(command, samples);
        }
        Receipt apply(Command command, Optional<SampleResult> samples) {
            require(command.execution().identity() == 800 &&
                        command.sequence() == effects.size() + 1 &&
                        command.end() - command.begin() <= STEP,
                    "execution order");
            var refs = samples.map(s -> s.references().orElseThrow()).orElse(null);
            var receipt = driver.apply(
                command, refs,
                state
                -> new State(state.position(), state.velocity(), support(state.position()), 0));
            var p = driver.current.state().position();
            require(receipt.disposition() == Disposition.APPLIED && p.y() >= HALF &&
                        (p.x() < 6 - HALF || p.x() > 10 + HALF || p.y() > 2 + HALF),
                    "observed clearance");
            effects.add(new Effect(command.kind(), command.phase().model(), receipt));
            return receipt;
        }
        @Override
        public Receipt reconcile(Revision execution, long sequence, QueryContext context) {
            throw new AssertionError("Unexpected lost receipt");
        }
        Robot.Builder builder(NavigationContext context, NavigationProfile profile) {
            return Robot.builder(51, BODY).usingProfile(profile).in(context).host(this);
        }
        private void verify(RobotJourney journey, Robot.Planning result) {
            require(journey.finished() && driver.current.owner().isEmpty() &&
                        journey.pendingMovement().isEmpty(),
                    "release");
            var checks = live.landings + planning.landings;
            if (scene.exit == Exit.VERIFIED) {
                require(journey.phase() == RobotJourney.Phase.ARRIVED &&
                            driver.current.state().equals(platform(14)) &&
                            journey.navigation()
                                .orElseThrow()
                                .execution()
                                .orElseThrow()
                                .arrival()
                                .isPresent() &&
                            checks > 0 &&
                            effects.size() == (scene.initial == Domain.GROUND ? 69 : 43),
                        "mixed arrival " + scene + " " + journey.phase() + " " + result + " " +
                            driver.current);
            } else {
                require(journey.phase() == RobotJourney.Phase.FAILED && effects.isEmpty() &&
                            driver.current.version() == 1 &&
                            (scene.exit == Exit.DISCONNECTED
                                 ? result.status() == Status.NO_PATH && checks == 0
                                 : result.status() == Status.UNSUPPORTED && checks > 0),
                        "refuse unsafe exit " + scene + " " + result + " " + checks);
            }
        }
        private int replay(NavigationContext context, NavigationProfile profile,
                           RobotJourney journey, RobotTrace.Limits limits) {
            var capture = journey.capture();
            require(capture.status() == RobotTrace.Status.COMPLETE, "capture mixed journey");
            var offline = new Pilot(scene);
            var input = new RobotTrace.Replay(
                capture.bytes(), scene.scene(), limits, 512 * WORK, (now, o, step, events) -> {
                    require(events.length == 0, "unexpected terrain event");
                    offline.driver.current = o;
                    return Optional.of(new RobotTrace.Restored());
                });
            var report =
                offline.builder(context, profile).replayTo(DESTINATION, LIMITS, WORK, 0, input);
            require(report.status() == RobotTrace.Status.COMPLETE &&
                        report.receipts() == effects.size() && offline.effects.isEmpty() &&
                        offline.live.landings == live.landings &&
                        offline.planning.landings == planning.landings,
                    "isolated replay " + report);
            return capture.bytes().length;
        }
        long run(NavigationContext context, NavigationProfile profile, boolean automatic,
                 ThreadMXBean bean, boolean measure) {
            var trace = new RobotTrace.Limits(1 << 18, 1);
            long thread = Thread.currentThread().threadId();
            long allocated = bean.getThreadAllocatedBytes(thread),
                 cpu = bean.getCurrentThreadCpuTime();
            long start = System.nanoTime(), first = start, motion = start;
            var target =
                automatic
                    ? Optional.of(new RobotJourney.Actuation(
                          this, WORK, BYTES, Optional.of(new RobotJourney.Sampling(WORK, BYTES))))
                    : Optional.<RobotJourney.Actuation>empty();
            var opened = builder(context, profile).navigateTo(DESTINATION, LIMITS, WORK, 0, target);
            try (var journey = opened.journey().orElseThrow()) {
                if (!automatic)
                    require(journey.startRecording(scene.scene(), trace) == RobotTrace.Status.READY,
                            "start capture");
                for (int i = 0; i < 256 && !journey.finished(); ++i) {
                    var next = journey.tick(i, driver.current, STEP, WORK);
                    if (next.cause().isPresent())
                        throw new AssertionError("terrain callback", next.cause().orElseThrow());
                    if (next.command().isPresent()) {
                        require(!automatic, "single dispatch");
                        var cmd = next.command().orElseThrow();
                        var samples = cmd.kind() == CommandKind.ADVANCE
                                          ? Optional.of(journey.samplePending(cmd.sequence(), WORLD,
                                                                              WORK, BYTES))
                                          : Optional.<SampleResult>empty();
                        require(journey.receiveMovement(apply(cmd, samples), WORK).status() ==
                                    MissionStatus.READY,
                                "receipt");
                    }
                    if (first == start && !effects.isEmpty())
                        first = System.nanoTime();
                    if (motion == start && driver.current.time() > 0)
                        motion = System.nanoTime();
                }
                long elapsed = System.nanoTime() - start;
                cpu = bean.getCurrentThreadCpuTime() - cpu;
                allocated = bean.getThreadAllocatedBytes(thread) - allocated;
                var result = journey.navigation().orElseThrow().planning().orElseThrow();
                verify(journey, result);
                int written = !automatic && !measure ? replay(context, profile, journey, trace) : 0;
                if (measure)
                    System.out.printf("sample %d %d %d %d %d %d %d %d %d %d %d%n", scene.id,
                                      automatic ? 0 : 1, first - start, motion - start, elapsed,
                                      cpu, allocated, result.planningWork(),
                                      result.memory().sourceResidentBytes(),
                                      planning.landings + live.landings, effects.size());
                else if (!automatic)
                    System.out.println("mixed trace " + scene.id + " " + written);
                return result.planningWork();
            }
        }
        private static long scaled(double x) {
            return x < 0 ? -Math.round(-x * 1e6) : Math.round(x * 1e6);
        }
        void emit() {
            for (var effect : effects) {
                var o = effect.receipt.observation().orElseThrow();
                var p = o.state().position();
                var v = o.state().velocity();
                System.out.printf("rgn-mixed %d %d %d %d %d %d %d %d %d %d %d %d %d%n", scene.id,
                                  effect.receipt.sequence(), effect.kind.ordinal(),
                                  scaled(o.time()), scaled(p.x()), scaled(p.y()), scaled(p.z()),
                                  scaled(v.x()), scaled(v.y()), scaled(v.z()),
                                  o.state().support().orElse(0), effect.model.revision(),
                                  o.owner().isEmpty() ? 1 : 0);
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        int id = 0;
        try (var profile = profile()) {
            for (var exit : Exit.values()) {
                for (var initial : List.of(Domain.GROUND, Domain.VOLUME)) {
                    var input = new Case(++id, initial, exit);
                    try (var context = scene(initial, exit)) {
                        if (args[1].equals("journey")) {
                            var automatic = new Pilot(input);
                            var recorded = new Pilot(input);
                            require(automatic.run(context, profile, true, bean, false) ==
                                            recorded.run(context, profile, false, bean, false) &&
                                        automatic.effects.equals(recorded.effects) &&
                                        automatic.planning.landings == recorded.planning.landings &&
                                        automatic.live.landings == recorded.live.landings,
                                    "same mixed effects");
                            recorded.emit();
                        } else {
                            require(args[1].equals("target") || args[1].equals("recorded"),
                                    "unknown mode");
                            for (int i = 0; i < Integer.parseInt(args[2]); ++i)
                                new Pilot(input).run(context, profile, args[1].equals("target"),
                                                     bean, true);
                        }
                    }
                }
            }
        }
    }
}
