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
    private static final State START = new State(new Vec3(.5, 1, 1), ZERO, OptionalLong.empty(), 0);
    private static final State END = new State(new Vec3(7, 5.5, 1), ZERO, OptionalLong.empty(), 0);
    private static final RobotTrace.Limits TRACE = new RobotTrace.Limits(1 << 17, 8);
    private static final RobotJourney.Limits LIMITS = new RobotJourney.Limits(
        new Robot.Limits(new MissionInstance.Limits(2, BYTES, BYTES, 0, 0), 16 * BYTES, 2, BYTES,
                         WORK, WORK, 64, BYTES, BYTES),
        BYTES, BYTES, BYTES);

    private static void require(boolean value, String why) {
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
        private final double half;
        private int collisions;
        Airspace(int variant) {
            metadata = new Metadata(new Revision(7, variant), ZERO);
            half = variant / 10.;
        }
        @Override
        public Metadata metadata() {
            return metadata;
        }
        boolean clear(Vec3 lo, Vec3 hi) {
            return lo.x() >= .2 && lo.y() >= half && lo.z() >= .2 && hi.x() <= 7.8 &&
                hi.y() <= 8 - half && hi.z() <= 7.8 &&
                (hi.x() + .2 < 2.5 || lo.x() - .2 > 5.2 || hi.y() + half < 1.35);
        }
        @Override
        public Check validate(Candidate candidate, MovementTrajectory path) {
            require(candidate.body() == 1 && candidate.source().equals(metadata.source()) &&
                        path.consume(1),
                    "Coherent airspace");
            var bounds = path.bounds(0, path.duration()).value().orElseThrow();
            boolean safe = clear(bounds.minimum(), bounds.maximum());
            if (!safe)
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

        Pilot(int variant) {
            live = new Airspace(variant);
            planning = new Airspace(variant);
            body = new ExecutionDriver(1, live.metadata().source(), START);
        }
        @Override
        public Reading read(Predicate predicate, ObservationView view, QueryContext context) {
            throw new AssertionError("Unexpected predicate");
        }
        @Override
        public NavigationInput resolveNavigation(MissionAction.Order order, long identity,
                                                 QueryContext context) {
            require(order.input().equals(GOAL) && identity == 1 && context.consume(1),
                    "Drone route");
            return NavigationInput.ready(new Route(
                live, planning, body.current, new Endpoint(body.current.state(), Optional.empty()),
                new Endpoint(END, Optional.empty()),
                new Revisions(new Revision(22, 1), new Revision(40, 1), new Revision(41, 1)), 800,
                Optional.empty()));
        }
        @Override
        public Receipt submit(Command command, Optional<SampleResult> samples,
                              QueryContext context) {
            require(context.consume(1), "Actuator work");
            return apply(command, samples);
        }
        Receipt apply(Command command, Optional<SampleResult> samples) {
            require(command.sequence() == effects.size() + 1 &&
                        command.end() - command.begin() <= .125,
                    "Sequence and step");
            var refs = samples.map(s -> s.references().orElseThrow()).orElse(null);
            if (refs != null) {
                // Linear acceleration on these cubic phases. Its norm peaks at an interval endpoint.
                for (var a : List.of(refs.begin().acceleration(), refs.end().acceleration()))
                    require(2 * Math.hypot(Math.hypot(a.x(), a.y()), a.z()) <= 1000,
                            "Available thrust");
            }
            var receipt = body.apply(command, refs);
            var position = body.current.state().position();
            require(receipt.disposition() == Disposition.APPLIED && live.clear(position, position),
                    "Observed drone clearance");
            effects.add(new Effect(command.kind(), receipt));
            return receipt;
        }
        @Override
        public Receipt reconcile(Revision execution, long sequence, QueryContext context) {
            throw new AssertionError("No lost receipts");
        }
        Robot.Builder builder(NavigationContext context, NavigationProfile profile) {
            return Robot.builder(800, 1).usingProfile(profile).in(context).host(this);
        }
    }

    private static List<Effect> fly(NavigationContext context, NavigationProfile profile,
                                    int variant, boolean automatic) {
        var pilot = new Pilot(variant);
        var scene = new RobotTrace.Scenario(
            new Revision(3, 1), new Revision(200, 1), pilot.live.metadata().source(), 1, 1, 1,
            "drone-java-v1 lpa* spatial 100 100 100 10 duration 2 cost 1 0 0 step .125 mass 2 force 1000 owner 800 goal 17"
                .getBytes(US_ASCII),
            "cube 0 8 voxel 2 roof 2.5 5.2 2.1 panel 1.35 full-z zero-gravity start .5 1 1 end 7 5.5 1 half .2 variant/10 .2"
                .getBytes(US_ASCII));
        var target =
            automatic
                ? Optional.of(new RobotJourney.Actuation(
                      pilot, WORK, BYTES, Optional.of(new RobotJourney.Sampling(WORK, BYTES))))
                : Optional.<RobotJourney.Actuation>empty();
        var opened = pilot.builder(context, profile).navigateTo(GOAL, LIMITS, WORK, 0, target);
        require(opened.status() == MissionStatus.READY, "Drone open " + opened);
        try (var journey = opened.journey().orElseThrow()) {
            if (!automatic)
                require(journey.startRecording(scene, TRACE) == RobotTrace.Status.READY,
                        "Record drone");
            for (int i = 0; i < 512 && !journey.finished(); ++i) {
                var result = journey.tick(i, pilot.body.current, .125, WORK);
                require(result.cause().isEmpty() &&
                            (result.status() == MissionStatus.READY || journey.finished()),
                        "Poll " + result);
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
            }
            require(journey.finished() && pilot.body.current.owner().isEmpty() &&
                        journey.pendingMovement().isEmpty(),
                    "Release");
            if (variant < 4) {
                require(journey.phase() == RobotJourney.Phase.ARRIVED &&
                            pilot.body.current.state().equals(END) &&
                            journey.navigation()
                                .orElseThrow()
                                .execution()
                                .orElseThrow()
                                .arrival()
                                .isPresent(),
                        "Fly to goal " + journey.phase() + " " + pilot.body.current);
            } else {
                require(journey.phase() == RobotJourney.Phase.FAILED &&
                            pilot.planning.collisions > 0 && pilot.effects.isEmpty() &&
                            pilot.body.current.state().equals(START),
                        "Block oversized drone");
            }
            if (!automatic) {
                var capture = journey.capture();
                require(capture.status() == RobotTrace.Status.COMPLETE, "Drone trace");
                var offline = new Pilot(variant);
                var input = new RobotTrace.Replay(
                    capture.bytes(), scene, TRACE, 512 * WORK, (now, observation, step, events) -> {
                        require(events.length == 0, "Unknown drone event");
                        offline.body.current = observation;
                        return Optional.of(new RobotTrace.Restored());
                    });
                var replay =
                    offline.builder(context, profile).replayTo(GOAL, LIMITS, WORK, 0, input);
                require(replay.status() == RobotTrace.Status.COMPLETE &&
                            replay.receipts() == pilot.effects.size() && offline.body.effects == 0,
                        "Replay " + replay);
            }
            return pilot.effects;
        }
    }

    private static long scaled(double x) { return Math.round(x * 1e6); }
    public static void main(String[] args) throws Exception {
        NavigationContext.load(Path.of(args[0]));
        try (var context = NavigationContext.volume(NavigationContextContract.VOLUME,
                                                    JniDroneContract::classify,
                                                    NavigationContextContract.LIMITS);
             var profile = NavigationContextContract.profile(true)) {
            for (int variant = 1; variant <= 4; variant++) {
                var effects = fly(context, profile, variant, true);
                require(effects.equals(fly(context, profile, variant, false)), "Equivalent pilots");
                for (var effect : effects) {
                    var o = effect.receipt.observation().orElseThrow();
                    var p = o.state().position();
                    var v = o.state().velocity();
                    System.out.printf("rgn-drone %d %d %d %d %d %d %d %d %d %d %d%n", variant,
                                      effect.receipt.sequence(), effect.kind.ordinal(),
                                      scaled(o.time()), scaled(p.x()), scaled(p.y()), scaled(p.z()),
                                      scaled(v.x()), scaled(v.y()), scaled(v.z()),
                                      o.owner().isEmpty() ? 1 : 0);
                }
            }
        }
    }
}
