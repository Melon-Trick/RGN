// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.mission.MissionAction;
import rgn.mission.Robot;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.motion.controls.PlanarControls;
import rgn.motion.controls.PlanarDrive;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.GravityTransfer;
import rgn.movement.GravityTransfer.Interval;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.Reference;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;
import static java.nio.charset.StandardCharsets.US_ASCII;
import static rgn.JourneyPilot.BODY;
import static rgn.JourneyPilot.BYTES;
import static rgn.JourneyPilot.DESTINATION;
import static rgn.JourneyPilot.STEP;
import static rgn.JourneyPilot.WORK;
import static rgn.JourneyPilot.WORLD;
import static rgn.JourneyPilot.require;

/** Discrete host input with an independently integrated body. */
public final class JniDiscreteJourneyContract {
    private static final Revision GRAPH = new Revision(22, 1), PROFILE = new Revision(61, 1);
    private static final Vec3 EAST = new Vec3(1, 0, 0), SOUTH = new Vec3(0, 0, 1),
                              UP = new Vec3(0, 1, 0);
    private static final double SPEED = 2, ACCELERATION = 4, QUARTER = Math.PI / 2;
    private static State stance(double x, double z, double vx, double vz, int support) {
        return new State(new Vec3(x, 0, z), new Vec3(vx, 0, vz), OptionalLong.of(support), 0);
    }
    private static final List<State> POSES =
        List.of(stance(0, 0, 0, 0, 1), stance(.5, 0, 2, 0, 1), stance(1.5, 0, 2, 0, 1),
                stance(2, 0, 0, 0, 1), stance(2, .5, 0, 2, 1), stance(2, 2.5, 0, 2, 2),
                stance(2, 3, 0, 0, 2));

    private static final class PathSource implements MovementSource {
        @Override
        public Revision revision() {
            return GRAPH;
        }
        @Override
        public Node state(long id, Context context) {
            require(context.consume(1), "state credit");
            return new Node(Availability.READY, Optional.of(POSES.get(Math.toIntExact(id))));
        }
        @Override
        public Presence presence(long id, Context context) {
            return new Presence(Availability.READY, id >= 0 && id < POSES.size());
        }
        @Override
        public Lookup describe(long id, Context context) {
            require(context.consume(1), "transition credit");
            int i = Math.toIntExact(id);
            var from = POSES.get(i);
            var to = POSES.get(i + 1);
            boolean gap = !from.support().equals(to.support());
            // Catalogue ordinals follow sorted names, "jump" then "walk".
            return new Lookup(Availability.READY,
                              Optional.of(new Transition(
                                  id, id + 1, id, gap ? 0 : 1,
                                  new MovementModel.Request(from, to, BODY, gap ? 1 : .5))));
        }
        @Override
        public Availability expand(long id, Sink sink, Context context) {
            if (id < POSES.size() - 1)
                sink.offer(describe(id, context).transition().orElseThrow());
            return Availability.READY;
        }
        @Override
        public Availability incoming(long id, Sink sink, Context context) {
            return id == 0 ? Availability.READY : expand(id - 1, sink, context);
        }
    }

    private static MovementCatalogue.Entry entry(boolean gap) {
        var impulse = new Interval(4, 4);
        var transfer = new GravityTransfer(impulse, new Interval(-4, -4), impulse, impulse);
        var description =
            new MovementDescription(3, 6, 3, 1, 1, 0, 0, MovementMetric.GRAVITY_PLANE,
                                    gap ? Contact.TAKEOFF_AND_LANDING : Contact.CONTINUOUS_SUPPORT,
                                    EndpointSupport.REQUIRED, OptionalDouble.of(gap ? 1e-12 : 10),
                                    false, gap ? Optional.of(transfer) : Optional.empty());
        return new MovementCatalogue.Entry(
            gap ? "jump" : "walk",
            new MovementCatalogue.Declared(new Revision(51, gap ? 2 : 1), description),
            new MovementCatalogue.Generation(3, List.of(gap ? 1. : .5)));
    }
    private static NavigationProfile profile() {
        // The source already owns its model catalogue. Staging a second
        // movement selection would give the same physical edge two owners.
        try (
            var builder = NavigationProfile.profile(new ProfileComposition.Settings(
                new ProfileComposition.Revisions(new Revision(60, 1), PROFILE, new Revision(73, 3)),
                new NavigationProfile.SetupLimits(WORK, BYTES, 8, 1024, BYTES, BYTES),
                new ProfileComposition.CaptureLimits(256, 8, 8, 16, 16, BYTES),
                new ProfileComposition.StagingLimits(4096, 8, 65536, 8), 128, BYTES, 32, 65536))) {
            return builder.routing(SearchStrategy.A_STAR)
                .repair(new NavigationProfile.RepairSettings(
                    new Revision(73, 2), IncrementalStrategy.LPA_STAR, 1 << 18, 32))
                .execution(new PreparationSettings(1e-7, 1e-7, 1e-7, STEP))
                .limits(new NavigationProfile.Limits(512, 4096, BYTES, 65536, 4096, 16, 1 << 18,
                                                     1 << 18, 4096))
                .resolveForSource();
        }
    }

    private static final class Terrain implements MovementWorld {
        final int id;
        int checks, refusals;
        Terrain(int id) { this.id = id; }
        OptionalLong support(Vec3 p) {
            if (p.y() != 0)
                return OptionalLong.empty();
            if (p.z() <= .625)
                return OptionalLong.of(1);
            return id != 6 && p.z() >= 2.375 ? OptionalLong.of(2) : OptionalLong.empty();
        }
        @Override
        public Metadata metadata() {
            return new Metadata(WORLD, new Vec3(0, -8, 0));
        }
        @Override
        public Check validate(Candidate candidate, MovementTrajectory path) {
            ++checks;
            require(candidate.body() == BODY && candidate.source().equals(WORLD) && path.consume(1),
                    "terrain credits");
            var phase = candidate.phase();
            var a = phase.initial();
            var b = phase.terminal();
            var refusal = MovementRefusal.NONE;
            if (!a.support().equals(support(a.position())) ||
                !b.support().equals(support(b.position())))
                refusal = MovementRefusal.SUPPORT;
            else {
                var bounds = path.bounds(0, path.duration()).value().orElseThrow();
                var lo = bounds.minimum();
                var hi = bounds.maximum();
                if (lo.y() < -1e-7 || (id == 5 && hi.y() + 1 > 1.75))
                    refusal = MovementRefusal.COLLISION;
                else if (phase.model().revision() == 1) {
                    if (!a.support().equals(b.support()) || hi.y() > 1e-7 ||
                        (a.support().orElseThrow() == 1 ? hi.z() > .625 + 1e-7
                                                        : lo.z() < 2.375 - 1e-7))
                        refusal = MovementRefusal.SUPPORT;
                } else if (phase.duration() != 1 ||
                           !phase.initialVelocityChange().sameCoordinates(UP.multiply(4)) ||
                           !phase.terminalVelocityChange().sameCoordinates(UP.multiply(4)))
                    refusal = MovementRefusal.CAPABILITY;
            }
            boolean ready = refusal == MovementRefusal.NONE;
            if (!ready)
                ++refusals;
            return new Check(ready ? MovementStatus.READY : MovementStatus.REFUSED, refusal,
                             MovementCoverage.WHOLE_MOVEMENT, WORLD);
        }
    }
    private static Vec3 heading(int index) {
        return switch (index % 8) {
            case 0 -> EAST;
            case 1 -> new Vec3(1, 0, 1).unit().orElseThrow();
            case 2 -> SOUTH;
            case 3 -> new Vec3(-1, 0, 1).unit().orElseThrow();
            case 4 -> new Vec3(-1, 0, 0);
            case 5 -> new Vec3(-1, 0, -1).unit().orElseThrow();
            case 6 -> new Vec3(0, 0, -1);
            default -> new Vec3(1, 0, -1).unit().orElseThrow();
        };
    }
    private record Keys(int forward, int right, int turn, boolean launch, boolean land) {}
    private record Effect(CommandKind kind, Receipt receipt, Keys keys, int heading) {}
    private static final class Pilot extends JourneyPilot<Effect> {
        private static final PlanarDrive.Settings CONTROLS = new PlanarDrive.Settings(
            new PlanarControls.Settings(UP, 1e-8, 1e-12, true), PlanarDrive.Actuation.DISCRETE,
            new PlanarDrive.Response(SPEED, ACCELERATION, 4 * QUARTER, 8 * QUARTER / STEP, 0),
            new PlanarDrive.Weights(1, 4, 0, 0, .01, .05, .25));
        final PlanarControls controls;
        final Terrain live, planning;
        Observation current =
            new Observation(BODY, WORLD, 1, 0, POSES.getFirst(), Optional.empty());
        int view;
        double rate;
        Pilot(int id, PlanarControls controls) {
            super(id);
            this.controls = controls;
            live = new Terrain(id);
            planning = new Terrain(id);
            view = ((id - 1) % 4) * 2;
        }
        @Override
        Pilot fresh() {
            return new Pilot(id, controls);
        }
        @Override
        void restore(Observation o) {
            current = o;
        }
        @Override
        Observation observed() {
            return current;
        }
        @Override
        int checks() {
            return live.checks + planning.checks;
        }
        @Override
        RobotTrace.Scenario scenario() {
            return new RobotTrace.Scenario(
                new Revision(7, 1), PROFILE, WORLD, BODY, 1, 1,
                "LPA* dt .125 speed 2 accel 4 turn 45deg/tick jump 4 g -8 foot .125 height 1"
                    .getBytes(US_ASCII),
                ("x0..2 z0..3 floor z<=.75 or z>=2.25 ceiling1.75@5 noLanding@6 variant " + id)
                    .getBytes(US_ASCII));
        }
        @Override
        public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                 QueryContext context) {
            require(order.input().equals(DESTINATION) && identity == BODY && context.consume(1),
                    "discrete intent");
            return NavigationInput.ready(
                new Route(live, planning, current, new Endpoint(current.state(), Optional.empty()),
                          new Endpoint(POSES.getLast(), Optional.empty()),
                          new Revisions(GRAPH, new Revision(40, 1), new Revision(41, 1)), 800,
                          Optional.empty()));
        }
        private Keys advance(Command command, Reference end) {
            var phase = command.phase();
            boolean airborne = phase.contact() == Contact.TAKEOFF_AND_LANDING;
            require(command.end() - command.begin() == STEP, "cadence");
            var target = new PlanarDrive.Target(
                end.position(), end.velocity(), phase.terminal().position().x() < 2 ? EAST : SOUTH,
                phase.terminal().velocity(), .032, airborne ? SPEED : 0,
                airborne ? OptionalDouble.of(1e-8) : OptionalDouble.empty());
            var selected =
                controls
                    .drive(CONTROLS,
                           new PlanarDrive.Input(current, heading(view), rate, STEP, target,
                                                 airborne ? PlanarDrive.Gate.PROTECTED_PHASE
                                                          : PlanarDrive.Gate.ACTIVE,
                                                 Optional.empty()))
                    .command()
                    .orElseThrow();
            int f = (int)selected.axes().longitudinal(), r = (int)selected.axes().lateral(),
                turn = (int)Math.round(selected.turnRate() * STEP * 2 / QUARTER);
            require(Math.abs(f) <= 1 && Math.abs(r) <= 1 && Math.abs(turn) <= 1 &&
                        f == selected.axes().longitudinal() && r == selected.axes().lateral() &&
                        Math.abs(selected.turnRate() - rate) <=
                            CONTROLS.response().turnAcceleration() * STEP &&
                        Math.abs(turn * QUARTER / 2 - selected.turnRate() * STEP) < 1e-8,
                    "saturation and quantization");
            // Integrate the applied keys and gravity. Never copy a predicted pose into the receipt.
            var vector = heading(view).multiply(f).add(heading(view + 2).multiply(r));
            var desired = vector.unit().orElse(new Vec3(0, 0, 0)).multiply(SPEED);
            view = (view + turn + 8) % 8;
            rate = selected.turnRate();
            var state = current.state();
            var v = state.velocity();
            var flat = new Vec3(v.x(), 0, v.z());
            var delta = desired.subtract(flat);
            if (delta.length() > ACCELERATION * STEP)
                delta = delta.unit().orElseThrow().multiply(ACCELERATION * STEP);
            var next = flat.add(delta);
            if (airborne)
                next = new Vec3(next.x(), v.y() - 8 * STEP, next.z());
            var p = state.position().add(v.add(next).multiply(STEP / 2));
            var floor = live.support(p);
            require(p.subtract(end.position()).length() < 1e-7 &&
                        next.subtract(end.velocity()).length() < 1e-7,
                    "actual sampled motion");
            boolean land = airborne && command.phaseFinal();
            if (land) {
                require(floor.orElseThrow() == 2 && next.y() == -4, "landing contact");
                next = new Vec3(next.x(), 0, next.z());
            } else
                require(floor.isEmpty() == airborne, "phase contact");
            current = new Observation(BODY, WORLD, current.version() + 1, current.time() + STEP,
                                      new State(p, next, floor, 0),
                                      command.finalAdvance() ? Optional.empty() : current.owner());
            return new Keys(f, r, turn, false, land);
        }
        @Override
        Receipt apply(Command command, Optional<SampleResult> samples) {
            require(command.sequence() == effects.size() + 1 && command.before().equals(current),
                    "fresh command");
            var owner = Optional.of(command.execution());
            Keys keys;
            if (command.kind() == CommandKind.ADVANCE) {
                require(owner.equals(current.owner()), "advance owner");
                keys = advance(command, samples.orElseThrow().references().orElseThrow().end());
            } else {
                require(
                    (command.kind() == CommandKind.BEGIN && current.owner().isEmpty()) ||
                        (command.kind() == CommandKind.TRANSITION && owner.equals(current.owner())),
                    "handoff");
                var state = current.state();
                boolean launch = command.phase().contact() == Contact.TAKEOFF_AND_LANDING;
                if (launch) {
                    require(state.support().orElseThrow() == 1 && view == 2 &&
                                state.velocity().sameCoordinates(SOUTH.multiply(SPEED)),
                            "aligned launch");
                    state = new State(state.position(), state.velocity().add(UP.multiply(4)),
                                      state.support(), 0);
                }
                current = new Observation(BODY, WORLD, current.version() + 1, current.time(), state,
                                          owner);
                keys = new Keys(0, 0, 0, launch, false);
            }
            var receipt = new Receipt(command.execution(), command.sequence(), Disposition.APPLIED,
                                      Issue.NONE, Status.READY, Optional.of(current));
            effects.add(new Effect(command.kind(), receipt, keys, view));
            return receipt;
        }
        @Override
        void verify(RobotJourney journey, Robot.Planning result) {
            require(journey.finished() && current.owner().isEmpty() &&
                        journey.pendingMovement().isEmpty(),
                    "release");
            if (id >= 5) {
                require(journey.phase() == RobotJourney.Phase.FAILED &&
                            result.status() == Status.NO_PATH && effects.isEmpty() &&
                            current.version() == 1 && planning.refusals > 0,
                        "blocked " + result);
                return;
            }
            require(journey.phase() == RobotJourney.Phase.ARRIVED && effects.size() == 34 &&
                        journey.navigation()
                            .orElseThrow()
                            .execution()
                            .orElseThrow()
                            .arrival()
                            .orElseThrow()
                            .equals(current) &&
                        current.state().equals(POSES.getLast()) && current.time() == 3.5 &&
                        view == 2,
                    "stopped arrival " + result + " " + current);
            require(effects.stream().filter(e -> e.keys.launch).count() == 1 &&
                        effects.stream().filter(e -> e.keys.land).count() == 1 &&
                        effects.stream().filter(e -> e.keys.turn != 0).count() >= 2 &&
                        effects.getLast().keys.equals(new Keys(0, 0, 0, false, false)),
                    "turn, jump, stop");
        }
        void emit() {
            for (var e : effects) {
                var o = e.receipt.observation().orElseThrow();
                var p = o.state().position();
                var v = o.state().velocity();
                var k = e.keys;
                System.out.printf(
                    "rgn-discrete %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d%n", id,
                    e.receipt.sequence(), e.kind.ordinal(), k.forward, k.right, k.turn,
                    k.launch ? 1 : 0, k.land ? 1 : 0, e.heading, scaled(o.time()), scaled(p.x()),
                    scaled(p.y()), scaled(p.z()), scaled(v.x()), scaled(v.y()), scaled(v.z()),
                    o.state().support().orElse(0), o.owner().isEmpty() ? 1 : 0);
            }
        }
    }
    public static void main(String[] args) throws Exception {
        var controls = PlanarControls.load(Path.of(args[0]));
        var bean = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        try (var catalog =
                 MovementCatalogue
                     .create(new Revision(70, 1), List.of(entry(false), entry(true)),
                             new MovementCatalogue.Limits(8, 1024, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var profile = profile();
             var context = NavigationContext.source(
                 new NavigationContext.Source(new PathSource(), catalog, 0, POSES.size() - 1,
                                              new MovementSource.Limits(BYTES)),
                 new NavigationContext.Limits(16, 16, 16, BYTES, WORK, BYTES, BYTES))) {
            for (int id = 1; id <= 6; ++id) {
                if (args[1].equals("journey")) {
                    var automatic = new Pilot(id, controls);
                    var recorded = new Pilot(id, controls);
                    require(automatic.run(context, profile, true, bean, false) ==
                                    recorded.run(context, profile, false, bean, false) &&
                                automatic.effects.equals(recorded.effects) &&
                                automatic.checks() == recorded.checks(),
                            "same controls");
                    recorded.emit();
                } else {
                    require(args[1].equals("target") || args[1].equals("recorded"), "mode");
                    for (int i = 0; i < Integer.parseInt(args[2]); ++i)
                        new Pilot(id, controls)
                            .run(context, profile, args[1].equals("target"), bean, true);
                }
            }
        }
    }
}
