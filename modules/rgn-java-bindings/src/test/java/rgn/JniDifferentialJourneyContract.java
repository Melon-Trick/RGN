// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.mission.MissionAction;
import rgn.mission.Robot;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.movement.Contact;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.Reference;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;
import static java.nio.charset.StandardCharsets.US_ASCII;
import static rgn.JourneyPilot.BODY;
import static rgn.JourneyPilot.BYTES;
import static rgn.JourneyPilot.DESTINATION;
import static rgn.JourneyPilot.WORK;
import static rgn.JourneyPilot.WORLD;
import static rgn.JourneyPilot.require;

/** The source offers three timed commands. RGN selects a feasible edge.
 * The test target integrates the actual wheel measurements independently. */
public final class JniDifferentialJourneyContract {
    private static final Revision GRAPH = new Revision(22, 1), PROFILE = new Revision(61, 1);
    private static final int TICKS = 32;
    private static final double TRACK = .5, RADIUS = 2, ANGLE = Math.PI / 3,
                                LENGTH = 2 * RADIUS * Math.sqrt(3);
    private static final List<Integer> SIDES = List.of(0, 1, -1);
    private static State pose(Vec3 p, double speed, double yaw) {
        return new State(p, new Vec3(speed * Math.cos(yaw), 0, speed * Math.sin(yaw)),
                         OptionalLong.of(1), 2000000 + Math.round(yaw * 1e6));
    }
    private static final State START = pose(new Vec3(0, 0, 0), 0, 0),
                               GOAL = pose(new Vec3(LENGTH, 0, 0), 0, 0);
    private static double curve(int side, int segment) {
        return switch (segment) {
            case 0, 3 -> side / RADIUS;
            case 1, 2 -> -side / RADIUS;
            default -> throw new AssertionError("tick outside command");
        };
    }
    private static double fraction(double u) {
        return u <= .5 ? 2 * u * u : 1 - 2 * (1 - u) * (1 - u);
    }
    private static State knot(int side, int tick) {
        if (tick == 0)
            return START;
        if (tick == TICKS)
            return GOAL;
        if (side == 0) {
            double u = (double)tick / TICKS;
            return pose(new Vec3(LENGTH * fraction(u), 0, 0),
                        4 * LENGTH * Math.min(u, 1 - u) / TICKS, 0);
        }
        double x = 0, z = 0, yaw = 0;
        for (int segment = 0; segment <= tick / 8; ++segment) {
            double u = Math.min(1, (tick - segment * 8) / 8.);
            double k = curve(side, segment), end = yaw + k * RADIUS * ANGLE * fraction(u);
            x += (Math.sin(end) - Math.sin(yaw)) / k;
            z += (Math.cos(yaw) - Math.cos(end)) / k;
            yaw = end;
        }
        double u = (tick % 8) / 8.;
        return pose(new Vec3(x, 0, z), 4 * RADIUS * ANGLE * Math.min(u, 1 - u) / 8, yaw);
    }
    private static Bounds sweep(Vec3 a, Vec3 b) {
        // No axis changes direction inside these ticks. Include rounding slack.
        return new Bounds(
            new Vec3(Math.min(a.x(), b.x()) - 1e-10, -1e-10, Math.min(a.z(), b.z()) - 1e-10),
            new Vec3(Math.max(a.x(), b.x()) + 1e-10, 1e-10, Math.max(a.z(), b.z()) + 1e-10));
    }
    private static MovementModel model(int index) {
        int side = SIDES.get(index);
        var steps = new ArrayList<SampledMovementStep>(TICKS);
        var last = START;
        for (int i = 1; i <= TICKS; ++i) {
            var next = knot(side, i);
            steps.add(new SampledMovementStep(next, sweep(last.position(), next.position())));
            last = next;
        }
        var trace = new SampledMovement(new Revision(90, index + 1), START, steps,
                                        Contact.CONTINUOUS_SUPPORT,
                                        side == 0 ? LENGTH : 4 * RADIUS * ANGLE, 0, 1 << 16);
        return MovementModel
            .sampled(WORLD, BODY, trace, new MovementModel.Limits(BYTES, BYTES, WORK, BYTES))
            .model()
            .orElseThrow();
    }
    private static MovementCatalogue.Entry entry(String name, MovementModel model) {
        return new MovementCatalogue.Entry(
            name, new MovementCatalogue.Hosted(model.info().model(), model),
            new MovementCatalogue.Generation(LENGTH, List.of((double)TICKS)));
    }
    private static final class PathSource implements MovementSource {
        @Override
        public Revision revision() {
            return GRAPH;
        }
        @Override
        public Node state(long id, Context context) {
            require(context.consume(1) && (id == 0 || id == 1), "state");
            return new Node(Availability.READY, Optional.of(id == 0 ? START : GOAL));
        }
        @Override
        public Presence presence(long id, Context context) {
            return new Presence(Availability.READY, id == 0 || id == 1);
        }
        @Override
        public Lookup describe(long id, Context context) {
            require(context.consume(1) && id >= 0 && id < SIDES.size(), "action");
            return new Lookup(
                Availability.READY,
                Optional.of(new Transition(0, 1, id, id,
                                           new MovementModel.Request(START, GOAL, BODY, TICKS))));
        }
        @Override
        public Availability expand(long id, Sink sink, Context context) {
            if (id == 0)
                for (int i = 0; i < SIDES.size(); i++)
                    if (!sink.offer(describe(i, context).transition().orElseThrow()))
                        break;
            return Availability.READY;
        }
        @Override
        public Availability incoming(long id, Sink sink, Context context) {
            return id == 1 ? expand(0, sink, context) : Availability.READY;
        }
    }

    private record Wheels(double left, double right) {
        static final Wheels REST = new Wheels(0, 0);
        static Wheels command(int side, int tick, double speed) {
            double ratio = curve(side, tick / 8) * TRACK / 2;
            return new Wheels(speed * (1 + ratio), speed * (1 - ratio));
        }
    }
    private static final class Terrain implements MovementWorld {
        final int id;
        int checks, collisions, tight, fast;
        Terrain(int id) { this.id = id; }
        @Override
        public Metadata metadata() {
            return new Metadata(WORLD, new Vec3(0, -8, 0));
        }
        private double crossing(double t) {
            if (id == 1)
                return 4 + .3 * t;
            if (id == 4)
                return 6 * (t - 15.5);
            return (id == 3 ? -1 : 1) * (.45 + .3 * (t - 16));
        }
        boolean clear(Bounds b, int i) {
            double a = crossing(i), z = crossing(i + 1);
            double dx =
                Math.max(0, Math.max(b.minimum().x() - LENGTH / 2, LENGTH / 2 - b.maximum().x()));
            double dz = Math.max(
                0, Math.max(b.minimum().z() - Math.max(a, z), Math.min(a, z) - b.maximum().z()));
            return Math.hypot(dx, dz) > .7;
        }
        MovementRefusal capability(Wheels from, Wheels to) {
            if (Math.max(Math.abs(to.left), Math.abs(to.right)) > (id == 6 ? .52 : .6))
                return MovementRefusal.VELOCITY;
            if (Math.max(Math.abs(to.left - from.left), Math.abs(to.right - from.right)) > .15)
                return MovementRefusal.ACCELERATION;
            double ds = (from.left + to.left + from.right + to.right) / 4;
            double yaw = ((from.left + to.left) - (from.right + to.right)) / (2 * TRACK);
            if (ds + 1e-12 < (id == 5 ? 2.1 : 2) * Math.abs(yaw))
                return MovementRefusal.CAPABILITY;
            return MovementRefusal.NONE;
        }
        @Override
        public Check validate(Candidate candidate, MovementTrajectory path) {
            ++checks;
            require(candidate.body() == BODY && candidate.source().equals(WORLD) &&
                        path.duration() == TICKS,
                    "trace");
            int side = SIDES.get(Math.toIntExact(path.model().revision() - 1));
            var wheels = Wheels.REST;
            for (int i = 0; i < TICKS; ++i) {
                require(path.consume(1), "check budget");
                var bounds = path.bounds(i, i + 1).value().orElseThrow();
                var end = path.sample(i + 1).value().orElseThrow().state();
                var next = Wheels.command(side, i, end.velocity().length());
                var refusal = capability(wheels, next);
                if (refusal == MovementRefusal.NONE && !clear(bounds, i))
                    refusal = MovementRefusal.COLLISION;
                if (refusal != MovementRefusal.NONE) {
                    if (refusal == MovementRefusal.COLLISION)
                        ++collisions;
                    if (refusal == MovementRefusal.CAPABILITY)
                        ++tight;
                    if (refusal == MovementRefusal.VELOCITY)
                        ++fast;
                    return new Check(MovementStatus.REFUSED, refusal,
                                     MovementCoverage.WHOLE_MOVEMENT, WORLD);
                }
                wheels = next;
            }
            require(wheels.equals(Wheels.REST), "both wheels stop");
            return new Check(MovementStatus.READY, MovementRefusal.NONE,
                             MovementCoverage.WHOLE_MOVEMENT, WORLD);
        }
    }
    private record
        Effect(long sequence, int side, Wheels wheels, double yaw, Observation observed) {}
    private static final class Pilot extends JourneyPilot<Effect> {
        final Terrain live, planning;
        Observation current = new Observation(BODY, WORLD, 1, 0, START, Optional.empty());
        Wheels wheels = Wheels.REST;
        double yaw;
        Pilot(int id) {
            super(id);
            live = new Terrain(id);
            planning = new Terrain(id);
        }
        @Override
        double interval() {
            return 1;
        }
        @Override
        Pilot fresh() {
            return new Pilot(id);
        }
        @Override
        Checks checks() {
            return new Checks(live.checks, planning.checks);
        }
        @Override
        Observation observed() {
            return current;
        }
        @Override
        void restore(Observation o) {
            current = o;
        }
        @Override
        RobotTrace.Scenario scenario() {
            return new RobotTrace.Scenario(
                new Revision(8, 1), PROFILE, WORLD, BODY, 1, .25,
                "LPA* 32 ticks track .5 radius 2 speed .6 accel .15 radius2.1@5 speed.52@6"
                    .getBytes(US_ASCII),
                ("radii .35 x 2sqrt3 arcs 60deg z 4+.3t@1 +-(.45+.3(t-16)) reverse@3 6(t-15.5)@4 case " +
                 id)
                    .getBytes(US_ASCII));
        }
        @Override
        public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                 QueryContext context) {
            require(identity == BODY && order.input().equals(DESTINATION) && context.consume(1),
                    "drive intent");
            return NavigationInput.ready(
                new Route(live, planning, current, new Endpoint(current.state(), Optional.empty()),
                          new Endpoint(GOAL, Optional.empty()),
                          new Revisions(GRAPH, new Revision(40, 1), new Revision(41, 1)), 800,
                          Optional.empty()));
        }
        private void advance(int side, Command command, Reference end) {
            int i = (int)current.time();
            require(command.begin() == i && command.end() == i + 1 && i < TICKS &&
                        current.owner().orElseThrow().equals(command.execution()),
                    "timing and ownership");
            var next = Wheels.command(side, i, end.velocity().length());
            require(live.capability(wheels, next) == MovementRefusal.NONE, "wheel envelope");
            double l = (wheels.left + next.left) / 2, r = (wheels.right + next.right) / 2;
            double ds = (l + r) / 2, turn = (l - r) / TRACK;
            // Measured travel under a constant curvature over this tick.
            double chord = turn == 0 ? ds : 2 * ds * Math.sin(turn / 2) / turn;
            var before = current.state().position();
            var position = before.add(
                new Vec3(chord * Math.cos(yaw + turn / 2), 0, chord * Math.sin(yaw + turn / 2)));
            require(live.clear(sweep(before, position), i), "live crossing");
            wheels = next;
            yaw += turn;
            var state = pose(position, (wheels.left + wheels.right) / 2, yaw);
            require(position.subtract(end.position()).length() < 1e-8 &&
                        state.velocity().subtract(end.velocity()).length() < 1e-8 &&
                        state.hostState() == end.hostState(),
                    "encoder feedback");
            current = new Observation(BODY, WORLD, current.version() + 1, i + 1, state,
                                      command.finalAdvance() ? Optional.empty() : current.owner());
        }
        @Override
        Receipt apply(Command command, Optional<SampleResult> samples) {
            require(command.sequence() == effects.size() + 1 && command.before().equals(current),
                    "fresh dispatch");
            int side = SIDES.get(Math.toIntExact(command.phase().model().revision() - 1));
            if (command.kind() == CommandKind.BEGIN) {
                require(effects.isEmpty() && current.owner().isEmpty(), "single start");
                current = new Observation(BODY, WORLD, current.version() + 1, current.time(),
                                          current.state(), Optional.of(command.execution()));
            } else {
                require(command.kind() == CommandKind.ADVANCE && side == effects.getFirst().side,
                        "one route");
                advance(side, command, samples.orElseThrow().references().orElseThrow().end());
            }
            effects.add(new Effect(command.sequence(), side, wheels, yaw, current));
            return new Receipt(command.execution(), command.sequence(), Disposition.APPLIED,
                               Issue.NONE, Status.READY, Optional.of(current));
        }
        @Override
        void verify(RobotJourney journey, Robot.Planning result) {
            require(journey.finished() && current.owner().isEmpty() &&
                        journey.pendingMovement().isEmpty(),
                    "release");
            if (id >= 4) {
                require(journey.phase() == RobotJourney.Phase.FAILED &&
                            result.status() == Status.NO_PATH && effects.isEmpty() &&
                            current.version() == 1 && planning.collisions > 0,
                        "blocked " + result);
                require((id != 5 || planning.tight > 0) && (id != 6 || planning.fast > 0),
                        "refusal cause");
                return;
            }
            require(journey.phase() == RobotJourney.Phase.ARRIVED && effects.size() == TICKS + 1 &&
                        journey.navigation()
                            .orElseThrow()
                            .execution()
                            .orElseThrow()
                            .arrival()
                            .orElseThrow()
                            .equals(current) &&
                        current.state().position().subtract(GOAL.position()).length() < 1e-8 &&
                        current.state().velocity().length() == 0 &&
                        current.state().hostState() == GOAL.hostState() && current.time() == TICKS,
                    "observed stop");
            require(wheels.equals(Wheels.REST) && Math.abs(yaw) < 1e-8 &&
                        effects.getFirst().side == (id == 1   ? 0
                                                    : id == 2 ? -1
                                                              : 1),
                    "wheel stop and branch");
        }
        @Override
        void emit() {
            for (var e : effects) {
                var p = e.observed.state().position();
                var v = e.observed.state().velocity();
                System.out.printf("rgn-differential %d %d %d %d %d %d %d %d %d %d %d%n", id,
                                  e.sequence, e.side, scaled(e.wheels.left), scaled(e.wheels.right),
                                  scaled(e.yaw), scaled(p.x()), scaled(p.z()), scaled(v.x()),
                                  scaled(v.z()), e.observed.owner().isEmpty() ? 1 : 0);
            }
        }
    }

    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        try (var straight = model(0); var positive = model(1); var negative = model(2);
             var catalog =
                 MovementCatalogue
                     .create(new Revision(70, 1),
                             List.of(entry("a.straight", straight), entry("b.positive", positive),
                                     entry("c.negative", negative)),
                             new MovementCatalogue.Limits(8, 1024, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var profile = JourneyPilot.sourceProfile(PROFILE, 1);
             var context = NavigationContext.source(
                 new NavigationContext.Source(new PathSource(), catalog, 0, 1,
                                              new MovementSource.Limits(BYTES)),
                 new NavigationContext.Limits(16, 16, 16, BYTES, WORK, BYTES, BYTES))) {
            JourneyPilot.exercise(args, context, profile, 6, Pilot::new);
        }
    }
}
