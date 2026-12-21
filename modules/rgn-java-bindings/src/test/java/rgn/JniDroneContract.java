// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import static java.nio.charset.StandardCharsets.US_ASCII;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.mission.MissionAction;
import rgn.mission.MissionCondition.Predicate;
import rgn.mission.MissionCondition.Reading;
import rgn.mission.MissionInstance;
import rgn.mission.MissionInstance.ObservationView;
import rgn.mission.MissionStatus;
import rgn.mission.MissionValue;
import rgn.mission.Robot;
import rgn.mission.RobotHost;
import rgn.mission.RobotJourney;
import rgn.mission.RobotTrace;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.State;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution.SampleResult;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Explicit and automatic pilots over the same immutable roof and live clearance panel. */
public final class JniDroneContract {
    private static final long WORK = 1_000_000, BYTES = 1 << 20;
    private static final MissionValue GOAL = MissionValue.integer(17);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    enum Expected { ARRIVAL, COLLISION, ACCELERATION }
    record Flight(NavigationProfile profile, Revision profileRevision, Revision world, long body,
                  double half, double lane, double force, int seconds, Expected expected,
                  String model, boolean divided) {
        State start() { return new State(new Vec3(.5, 1, lane), ZERO, OptionalLong.empty(), 0); }
        State goal() { return new State(new Vec3(7, 5.5, lane), ZERO, OptionalLong.empty(), 0); }
        long owner() { return 799 + body; }
        RobotTrace.Scenario scene() {
            var config = model + " step .125 mass 2 LPA* owner " + owner() + " goal 17 force " +
                         force + " duration " + seconds;
            var geometry = "cube 0 8 depth 2 roof 2.5 5.2 2.1 " +
                           (divided ? "panels 1.35 1.55 divider 3.9 4.1" : "panel 1.35 full-z") +
                           " zero-gravity start .5 1 end 7 5.5 lane " + lane + " half .2 " + half +
                           " .2";
            return new RobotTrace.Scenario(new Revision(4, 2), profileRevision, world, body, 1, 1,
                                           config.getBytes(US_ASCII), geometry.getBytes(US_ASCII));
        }
    }
    private static final RobotJourney.Limits LIMITS = new RobotJourney.Limits(
        new Robot.Limits(new MissionInstance.Limits(2, BYTES, BYTES, 0, 0), 16 * BYTES, 2, BYTES,
                         WORK, WORK, 64, BYTES, BYTES),
        BYTES, BYTES, BYTES);

    static void require(boolean value, String why) {
        if (!value)
            throw new AssertionError(why);
    }

    private static VolumeHost.Classification classify(Bounds cell, long available) {
        var lo = cell.minimum();
        var hi = cell.maximum();
        var region = lo.x() >= 2.5 && hi.x() <= 5.2 && lo.y() >= 2.1 ? Region.BLOCKED
                     : hi.x() < 2.5 || lo.x() > 5.2 || hi.y() < 2.1  ? Region.FREE
                                                                     : Region.MIXED;
        return new VolumeHost.Classification(Status.READY, region, 1);
    }

    private static final class Airspace implements MovementWorld {
        private final Metadata metadata;
        private final Flight flight;
        private int collisions;
        Airspace(Flight flight) {
            metadata = new Metadata(flight.world, ZERO);
            this.flight = flight;
        }
        @Override
        public Metadata metadata() {
            return metadata;
        }
        boolean clear(Vec3 lo, Vec3 hi) {
            if (flight.divided && hi.z() + .2 >= 3.9 && lo.z() - .2 <= 4.1)
                return false;
            double clearance = flight.divided && lo.z() - .2 > 4.1 ? 1.55 : 1.35;
            return lo.x() >= .2 && lo.y() >= flight.half && lo.z() >= .2 && hi.x() <= 7.8 &&
                hi.y() <= 8 - flight.half && hi.z() <= 7.8 &&
                (hi.x() + .2 < 2.5 || lo.x() - .2 > 5.2 || hi.y() + flight.half < clearance);
        }
        @Override
        public Check validate(Candidate candidate, MovementTrajectory path) {
            require(candidate.body() == flight.body &&
                        candidate.source().equals(metadata.source()) && path.consume(1),
                    "Coherent airspace");
            var bounds = path.bounds(0, path.duration()).value().orElseThrow();
            boolean safe = clear(bounds.minimum(), bounds.maximum());
            var initial = candidate.phase().initial().position();
            var terminal = candidate.phase().terminal().position();
            if (!safe && initial.z() == 1 && terminal.z() == 1 && initial.y() == 1 &&
                terminal.y() == 1)
                ++collisions;
            return new Check(safe ? MovementStatus.READY : MovementStatus.REFUSED,
                             safe ? MovementRefusal.NONE : MovementRefusal.COLLISION,
                             MovementCoverage.WHOLE_MOVEMENT, metadata.source());
        }
    }

    private record Effect(CommandKind kind, Receipt receipt) {}

    private static final class Pilot implements RobotHost, RobotJourney.Target {
        final Airspace live, planning;
        final ExecutionDriver body;
        final List<Effect> effects = new ArrayList<>();

        final Flight flight;
        Pilot(Flight flight) {
            this.flight = flight;
            live = new Airspace(flight);
            planning = new Airspace(flight);
            body = new ExecutionDriver(flight.body, flight.world, flight.start());
        }
        @Override
        public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
            throw new AssertionError("Unexpected predicate");
        }
        @Override
        public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                 QueryContext context) {
            require(order.input().equals(GOAL) && identity == flight.body && context.consume(1),
                    "Drone route");
            return NavigationInput.ready(new Route(
                live, planning, body.current, new Endpoint(body.current.state(), Optional.empty()),
                new Endpoint(flight.goal(), Optional.empty()),
                new Revisions(new Revision(22, 1), new Revision(40, 1),
                              new Revision(41, flight.body)),
                flight.owner(), Optional.empty()));
        }
        @Override
        public Receipt submit(Command command, Optional<SampleResult> samples,
                              QueryContext context) {
            require(context.consume(1), "Actuator work");
            return apply(command, samples);
        }
        Receipt apply(Command command, Optional<SampleResult> samples) {
            require(command.execution().identity() == flight.owner() &&
                        command.before().body() == flight.body &&
                        command.phase().duration() == flight.seconds &&
                        command.sequence() == effects.size() + 1 &&
                        command.end() - command.begin() <= .125,
                    "Sequence and step");
            var refs = samples.map(s -> s.references().orElseThrow()).orElse(null);
            if (refs != null) {
                // Linear acceleration on these cubic phases. Its norm peaks at an interval endpoint.
                for (var a : List.of(refs.begin().acceleration(), refs.end().acceleration()))
                    require(2 * Math.hypot(Math.hypot(a.x(), a.y()), a.z()) <= flight.force,
                            "Available thrust");
            }
            var receipt = body.apply(command, refs);
            var position = body.current.state().position();
            require(receipt.disposition() == Disposition.APPLIED && position.z() == flight.lane &&
                        live.clear(position, position),
                    "Observed drone clearance");
            effects.add(new Effect(command.kind(), receipt));
            return receipt;
        }
        @Override
        public Receipt reconcile(Revision execution, long sequence, QueryContext context) {
            throw new AssertionError("No lost receipts");
        }
        Robot.Builder builder(NavigationContext context) {
            return Robot.builder(flight.owner(), flight.body)
                .usingProfile(flight.profile)
                .in(context)
                .host(this);
        }
    }

    static final class Run implements AutoCloseable {
        final Pilot pilot;
        final RobotJourney journey;
        final boolean automatic;
        final RobotTrace.Limits trace;
        long throughFirst, afterFirst;
        int written;
        Run(NavigationContext context, Flight flight, boolean automatic) {
            this.automatic = automatic;
            pilot = new Pilot(flight);
            trace = new RobotTrace.Limits(flight.seconds > 2 ? 1 << 18 : 1 << 17, 8);
            var target =
                automatic
                    ? Optional.of(new RobotJourney.Actuation(
                          pilot, WORK, BYTES, Optional.of(new RobotJourney.Sampling(WORK, BYTES))))
                    : Optional.<RobotJourney.Actuation>empty();
            var opened = pilot.builder(context).navigateTo(GOAL, LIMITS, WORK, 0, target);
            require(opened.status() == MissionStatus.READY, "Drone open " + opened);
            journey = opened.journey().orElseThrow();
            if (!automatic)
                require(journey.startRecording(flight.scene(), trace) == RobotTrace.Status.READY,
                        "Record drone");
        }
        void tick(int i) {
            if (journey.finished())
                return;
            boolean preparing = pilot.effects.isEmpty();
            long start = System.nanoTime();
            var result = journey.tick(i, pilot.body.current, .125, WORK);
            if (result.cause().isPresent() ||
                (result.status() != MissionStatus.READY && !journey.finished()))
                throw new AssertionError("Poll " + result);
            if (result.command().isPresent()) {
                require(!automatic, "Single dispatch");
                var command = result.command().orElseThrow();
                var samples =
                    command.kind() == CommandKind.ADVANCE
                        ? Optional.of(journey.samplePending(
                              command.sequence(), pilot.body.current.source(), WORK, BYTES))
                        : Optional.<SampleResult>empty();
                require(journey.receiveMovement(pilot.apply(command, samples), WORK).status() ==
                            MissionStatus.READY,
                        "Settle drone");
            }
            long elapsed = System.nanoTime() - start;
            if (preparing)
                throughFirst += elapsed;
            else
                afterFirst += elapsed;
        }
        void verify(NavigationContext context) {
            var flight = pilot.flight;
            require(journey.finished() && pilot.body.current.owner().isEmpty() &&
                        journey.pendingMovement().isEmpty(),
                    "Release");
            if (flight.expected == Expected.ARRIVAL) {
                require(journey.phase() == RobotJourney.Phase.ARRIVED &&
                            pilot.body.current.state().equals(flight.goal()) &&
                            pilot.body.current.time() == 7 * flight.seconds &&
                            journey.navigation()
                                .orElseThrow()
                                .execution()
                                .orElseThrow()
                                .arrival()
                                .isPresent(),
                        "Fly to goal " + journey.phase() + " " + pilot.body.current);
            } else {
                require(journey.phase() == RobotJourney.Phase.FAILED &&
                            journey.navigation().orElseThrow().planning().orElseThrow().status() ==
                                Status.NO_PATH &&
                            (pilot.planning.collisions > 0) ==
                                (flight.expected == Expected.COLLISION) &&
                            pilot.effects.isEmpty() &&
                            pilot.body.current.state().equals(flight.start()),
                        "Refusal before dispatch");
            }
            if (!automatic) {
                var capture = journey.capture();
                require(capture.status() == RobotTrace.Status.COMPLETE, "Drone trace");
                var bytes = capture.bytes();
                written = bytes.length;
                var offline = new Pilot(flight);
                var input = new RobotTrace.Replay(
                    bytes, flight.scene(), trace, 512 * WORK, (now, observation, step, events) -> {
                        require(events.length == 0, "Unknown drone event");
                        offline.body.current = observation;
                        return Optional.of(new RobotTrace.Restored());
                    });
                var replay = offline.builder(context).replayTo(GOAL, LIMITS, WORK, 0, input);
                require(replay.status() == RobotTrace.Status.COMPLETE &&
                            replay.receipts() == pilot.effects.size() && offline.body.effects == 0,
                        "Replay " + replay);
            }
        }
        void compare(NavigationContext context, Run other) {
            verify(context);
            other.verify(context);
            require(pilot.effects.equals(other.pilot.effects), "Equivalent pilots");
        }
        void report(int scenario) {
            System.out.printf("flight-time %d %d %s %d %d %d %d%n", scenario, pilot.flight.body,
                              automatic ? "auto" : "recorded", throughFirst, afterFirst,
                              pilot.effects.size(), written);
        }
        @Override
        public void close() {
            journey.close();
        }
        void emit(String family, int variant) {
            for (var effect : pilot.effects) {
                var o = effect.receipt.observation().orElseThrow();
                var p = o.state().position();
                var v = o.state().velocity();
                System.out.printf("%s %d %d %d %d %d %d %d %d %d %d %d%n", family, variant,
                                  effect.receipt.sequence(), effect.kind.ordinal(),
                                  scaled(o.time()), scaled(p.x()), scaled(p.y()), scaled(p.z()),
                                  scaled(v.x()), scaled(v.y()), scaled(v.z()),
                                  o.owner().isEmpty() ? 1 : 0);
            }
        }
    }
    private static long scaled(double x) { return Math.round(x * 1e6); }

    static void drive(Run one, Run two) {
        boolean simultaneous = false;
        for (int tick = 0; tick < 512; ++tick) {
            one.tick(tick);
            if (two != null) {
                two.tick(tick);
                var a = one.pilot.body.current.owner();
                var b = two.pilot.body.current.owner();
                if (a.isPresent() && b.isPresent()) {
                    require(!a.equals(b), "Distinct active authorities");
                    simultaneous = true;
                }
            }
            if (one.journey.finished() && (two == null || two.journey.finished()))
                break;
        }
        if (two != null && one.journey.phase() == RobotJourney.Phase.ARRIVED &&
            two.journey.phase() == RobotJourney.Phase.ARRIVED)
            require(simultaneous, "Concurrent ownership");
    }

    private static void ceiling(NavigationContext context) {
        try (var profile = NavigationContextContract.profile(true)) {
            for (int variant = 1; variant <= 4; variant++) {
                var flight = new Flight(profile, new Revision(200, 1), new Revision(7, variant), 1,
                                        variant / 10., 1, 1000, 2,
                                        variant == 4 ? Expected.COLLISION : Expected.ARRIVAL,
                                        "drone spatial 100 100 100 10 cost 1 0 0", false);
                try (var automatic = new Run(context, flight, true);
                     var manual = new Run(context, flight, false)) {
                    drive(automatic, null);
                    drive(manual, null);
                    manual.compare(context, automatic);
                    manual.emit("rgn-drone", variant);
                }
            }
        }
    }

    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        try (var context = NavigationContext.volume(NavigationContextContract.VOLUME,
                                                    JniDroneContract::classify,
                                                    NavigationContextContract.LIMITS)) {
            switch (args[1]) {
            case "ceiling" -> ceiling(context);
            case "shared" -> SharedFlightContract.run(context);
            default -> throw new IllegalArgumentException(args[1]);
            }
        }
    }
}
