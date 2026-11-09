// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import rgn.coordination.GroupStart.Member;
import rgn.coordination.GroupStart;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.SeparationProof.ProofEpoch;
import rgn.motion.avoidance.SeparationProof;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase.Boundary;
import rgn.motion.steering.SteeringPhase.BoundaryProof;
import rgn.motion.steering.SteeringPhase.Coverage;
import rgn.motion.steering.SteeringPhase.CubicModel;
import rgn.motion.steering.SteeringPhase.Endpoint;
import rgn.motion.steering.SteeringPhase.Host;
import rgn.motion.steering.SteeringPhase.Locomotion;
import rgn.motion.steering.SteeringPhase.PhysicalLimits;
import rgn.motion.steering.SteeringPhase.Proof;
import rgn.motion.steering.SteeringPhase.Request;
import rgn.motion.steering.SteeringPhase.Trajectory;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringTargets.CollectionLimits;
import rgn.motion.steering.SteeringTargets.FormationAssignments;
import rgn.motion.steering.SteeringTargets.FormationFrame;
import rgn.motion.steering.SteeringTargets.FormationSlot;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.support.Revision;
import rgn.support.Status;

/** Three host bodies share a sampled ring and the native continuous admission proof. */
final class FormationGroupContract {
    private static final Revision WORLD = new Revision(80, 1);
    private static final Revision FRAME = new Revision(81, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final double RADIUS = 1.5, TURN = .125, STEP = .125, DURATION = 2, ERROR = 1e-6;
    private static final double LATERAL = Math.sqrt(3) * RADIUS / 2;
    private static final double GAP_BOUND = 2 * LATERAL * Math.cos(TURN / 2);
    private static final int PHASES = 4, STEPS = 16;
    private static final List<FormationSlot> SLOTS = List.of(new FormationSlot(1, new Vec3(RADIUS, 0, 0)),
        new FormationSlot(2, new Vec3(-RADIUS / 2, LATERAL, 0)),
        new FormationSlot(3, new Vec3(-RADIUS / 2, -LATERAL, 0)));
    private static final Bounds REGION = new Bounds(new Vec3(-16, -16, -16), new Vec3(16, 16, 16));
    private static final CollectionLimits TARGET_LIMITS = new CollectionLimits(6, 4096, 1024, 1024);
    private static final AvoidanceSnapshot.Separation SEPARATION = new AvoidanceSnapshot.Separation(DURATION, 4, .5, .04);
    private static final AvoidanceSnapshot.Projection PROJECTION =
        new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0);
    private static final AvoidanceSnapshot.Limits SNAPSHOT_LIMITS = new AvoidanceSnapshot.Limits(4096, 16384, 3, 2, 4096);
    private static final SeparationProof.ProofLimits PROOF_LIMITS = new SeparationProof.ProofLimits(65536, 16384, 3, 2, 12);
    private static final Settings SETTINGS =
        new Settings(4, 20, 0, 1, OptionalDouble.empty(), null, null, OptionalDouble.empty(), null);
    private static final PhysicalLimits PHYSICAL = new PhysicalLimits(ERROR, ERROR, ERROR, STEP, 4096, 4096, 4096);

    private FormationGroupContract() {}

    static void run(Steering steering) {
        ring(steering, true);
        ring(steering, false);
    }

    private static void ring(Steering steering, boolean ground) {
        double height = ground ? 0 : 1;
        var drivers = List.of(driver(1, new Vec3(RADIUS, height, 0), ground),
            driver(2, new Vec3(-RADIUS / 2, height, -LATERAL), ground),
            driver(3, new Vec3(-RADIUS / 2, height, LATERAL), ground));
        var slots = new ArrayList<>(SLOTS);
        slots.set(0, new FormationSlot(0, ZERO));
        double minimumGap = Double.POSITIVE_INFINITY;
        long work = 0, wireBytes = 0, conversionBytes = 0, peakConversion = 0;
        for (int phase = 1; phase <= PHASES + 1; ++phase) {
            boolean crossing = phase > PHASES;
            int step = Math.min(phase, PHASES);
            double angle = TURN * step;
            var center = new Vec3(.25 * step, height + (ground ? 0 : .125 * step), -.125 * step);
            var epoch = new Epoch(FRAME, drivers.getFirst().current.time());
            var population = new Revision(82, phase);
            var formation = new Revision(83, 2L * phase - 1);
            var frame = new Frame(center, new Vec3(Math.cos(angle), 0, -Math.sin(angle)), UP, ZERO, ZERO,
                epoch, formation);
            var assignments = new FormationAssignments(formation, population, slots);
            try (var snapshot = snapshot(drivers, population, FRAME)) {
                if (phase == 1) {
                    var self = drivers.getFirst().current;
                    var choice = steering.targets().selectFormationSlot(snapshot, new FormationFrame(frame, epoch, formation),
                        assignments, 0, self, SLOTS, .04, TARGET_LIMITS);
                    var proposal = choice.target().orElseThrow(() -> new AssertionError(choice));
                    require(proposal.slot() == 1 && proposal.matches(epoch, formation, population, self),
                        "unassigned body selects its available slot");
                    slots.set(0, SLOTS.getFirst());
                    formation = new Revision(83, 2);
                    require(!proposal.matches(epoch, formation, population, self), "publication retires the proposal");
                    frame = new Frame(frame.origin(), frame.forward(), UP, ZERO, ZERO, epoch, formation);
                    assignments = new FormationAssignments(formation, population, slots);
                }
                if (crossing) {
                    Collections.swap(slots, 0, 1);
                }
                var targets = new ArrayList<Target>(drivers.size());
                for (int index = 0; index < drivers.size(); ++index) {
                    var resolved = steering.targets().assignedFormationSlot(snapshot,
                        new FormationFrame(frame, epoch, formation), assignments, index,
                        drivers.get(index).current.body(), TARGET_LIMITS);
                    require(resolved.status() == Status.READY, "formation assignment " + resolved);
                    targets.add(resolved.target().orElseThrow());
                    if (!crossing) {
                        work += resolved.work();
                        wireBytes += resolved.wireBytes();
                        conversionBytes += resolved.conversionPeakBytes();
                        peakConversion = Math.max(peakConversion, resolved.conversionPeakBytes());
                    }
                }
                var previousCenter = crossing ? center : new Vec3(center.x() - .25,
                    center.y() - (ground ? 0 : .125), center.z() + .125);
                minimumGap = Math.min(minimumGap, drivePhase(steering, ground, drivers, targets,
                    snapshot, new ProofEpoch(WORLD, population, FRAME), phase, previousCenter, center, crossing));
            }
        }
        System.out.printf(Locale.ROOT, "Formation Java %s: gap=%.6f phases=%d lookupWork=%d wireBytes=%d "
            + "conversionBytes=%d peakConversion=%d%n",
            ground ? "ground" : "volume", minimumGap, PHASES, work, wireBytes, conversionBytes, peakConversion);
    }

    private static double drivePhase(Steering steering, boolean ground, List<ExecutionDriver> drivers,
                                     List<Target> targets, AvoidanceSnapshot snapshot, ProofEpoch epoch, int phase,
                                     Vec3 previousCenter, Vec3 center, boolean crossing) {
        try (var first = prepare(steering, ground, drivers.get(0), targets.get(0), phase, false);
             var second = prepare(steering, ground, drivers.get(1), targets.get(1), phase, false);
             var third = prepare(steering, ground, drivers.get(2), targets.get(2), phase, false)) {
            var owners = List.of(first.execution(), second.execution(), third.execution());
            var before = drivers.stream().map(driver -> driver.current).toList();
            var members = new ArrayList<Member>(owners.size());
            var commands = new ArrayList<Command>(owners.size());
            for (int index = 0; index < owners.size(); ++index) {
                var command = owners.get(index).propose(before.get(index), STEP).command().orElseThrow();
                require(command.kind() == CommandKind.BEGIN && command.releasesAtPhaseEnd()
                    && command.steeringBoundary().isEmpty(), "unpublished one-shot command");
                commands.add(command);
                members.add(new Member(owners.get(index), command.execution(), command.sequence(), index, ERROR));
            }
            if (phase == 1) {
                var next = new Revision(epoch.population().identity(), epoch.population().revision() + 1);
                require(GroupStart.verify(snapshot, new ProofEpoch(WORLD, next, FRAME), members, PROOF_LIMITS)
                    .status() == Status.STALE, "old population cannot authorize a new sample");
                var wrongFrame = new Revision(FRAME.identity(), FRAME.revision() + 1);
                try (var mismatched = snapshot(drivers, epoch.population(), wrongFrame)) {
                    require(GroupStart.verify(mismatched, new ProofEpoch(WORLD, epoch.population(), wrongFrame),
                        members, PROOF_LIMITS).status() == Status.STALE, "the bound steering frame must match");
                }
                try (var retained = prepare(steering, ground, drivers.getFirst(), targets.getFirst(), phase, true)) {
                    var owner = retained.execution();
                    var command = owner.propose(before.getFirst(), STEP).command().orElseThrow();
                    var candidate = new Member(owner, command.execution(), command.sequence(), 0, ERROR);
                    var group = List.of(candidate, members.get(1), members.get(2));
                    require(command.steeringBoundary().isPresent()
                        && GroupStart.verify(snapshot, epoch, group, PROOF_LIMITS).status() == Status.UNSUPPORTED,
                        "proof requires release at the endpoint and rejects a retained steering permit");
                    var declined = new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                        Issue.MOVEMENT_FAILURE, Status.UNSUPPORTED, Optional.of(before.getFirst()),
                        Optional.empty(), Optional.empty(), Optional.empty(), command.steeringBoundary());
                    require(owner.acknowledge(declined).authority() == Authority.FREE, "retained departure was never applied");
                }
            }
            var report = GroupStart.verify(snapshot, epoch, members, PROOF_LIMITS);
            require(report.status() == (crossing ? Status.UNSUPPORTED : Status.READY), "group proof " + report);
            require(before.equals(drivers.stream().map(driver -> driver.current).toList()), "proof has no host effect");
            if (crossing) {
                for (int index = 0; index < owners.size(); ++index) {
                    var command = commands.get(index);
                    var refused = new Receipt(command.execution(), command.sequence(), Disposition.DECLINED,
                        Issue.MOVEMENT_FAILURE, report.status(), Optional.of(before.get(index)));
                    require(owners.get(index).acknowledge(refused).authority() == Authority.FREE,
                        "crossing settles declined without acquiring any body");
                }
                return Double.POSITIVE_INFINITY;
            }
            for (int index = 0; index < owners.size(); ++index) {
                var receipt = drivers.get(index).apply(commands.get(index), null);
                require(owners.get(index).acknowledge(receipt).authority() == Authority.OWNED, "begin receipt");
            }
            double minimumGap = Double.POSITIVE_INFINITY;
            for (int tick = 1; tick <= STEPS; ++tick) {
                var samples = new ArrayList<MovementExecution.References>(owners.size());
                for (int index = 0; index < owners.size(); ++index) {
                    var owner = owners.get(index);
                    var command = owner.propose(drivers.get(index).current, STEP).command().orElseThrow();
                    require(command.kind() == CommandKind.ADVANCE && command.begin() == (tick - 1) * STEP
                        && command.end() == tick * STEP, "all owners agree on the proved interval");
                    commands.set(index, command);
                    samples.add(ExecutionDriver.references(owner, command));
                }
                for (int index = 0; index < owners.size(); ++index) {
                    var receipt = drivers.get(index).apply(commands.get(index), samples.get(index));
                    require(owners.get(index).acknowledge(receipt).authority()
                        == (tick == STEPS ? Authority.FREE : Authority.OWNED), "advance receipt");
                }
                minimumGap = Math.min(minimumGap, ringGeometry(drivers, previousCenter, center, tick));
            }
            for (int index = 0; index < owners.size(); ++index) {
                var arrival = owners.get(index).report();
                var observed = drivers.get(index).current;
                require(arrival.phase() == Phase.COMPLETED && arrival.arrival().orElseThrow().equals(observed)
                    && observed.owner().isEmpty() && distance(observed.state().position(), targets.get(index).position()) < ERROR,
                    "released receipt-backed formation endpoint");
            }
            return minimumGap;
        }
    }

    private static double ringGeometry(List<ExecutionDriver> drivers, Vec3 previous, Vec3 center, int tick) {
        var a = drivers.get(0).current;
        var b = drivers.get(1).current;
        var c = drivers.get(2).current;
        var p = a.state().position();
        var q = b.state().position();
        var r = c.state().position();
        double ab = distance(p, q), bc = distance(q, r), ca = distance(r, p);
        double fraction = (double) tick / STEPS;
        double blend = fraction * fraction * (3 - 2 * fraction);
        var centroid = new Vec3((p.x() + q.x() + r.x()) / 3, (p.y() + q.y() + r.y()) / 3, (p.z() + q.z() + r.z()) / 3);
        var expected = new Vec3(previous.x() + blend * (center.x() - previous.x()),
            previous.y() + blend * (center.y() - previous.y()), previous.z() + blend * (center.z() - previous.z()));
        require(a.time() == b.time() && b.time() == c.time() && Math.abs(ab - bc) < ERROR
            && Math.abs(bc - ca) < ERROR && ab >= GAP_BOUND - ERROR && distance(centroid, expected) < ERROR,
            "receipt geometry preserves the moving ring");
        return Math.min(ab, Math.min(bc, ca));
    }

    private static SteeringPhase prepare(Steering steering, boolean ground, ExecutionDriver driver, Target target,
                                         int phase, boolean retained) {
        var current = driver.current;
        var move = new CubicMovement(new Revision(84, 1), 4, 20, 10, DURATION, 0, DURATION, 1, 0, 0, MovementMetric.SPATIAL,
            ground ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT,
            ground ? EndpointSupport.REQUIRED : EndpointSupport.FORBIDDEN);
        var axes = new Composition(target, null, null, null, null);
        var composition = new ExtendedComposition(axes, "rgn.match-velocity", null, null, OptionalDouble.empty(),
            null, null, null, null, new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
        var request = new Request(new SteeringPhase.World(WORLD, FRAME, new Vec3(0, -10, 0)), current.body(),
            new Revision(85 + current.body(), phase), new Revision(90, 1), current, DURATION, SETTINGS,
            new Limits(2, 32, 4096, 0, 0, 8192), PHYSICAL,
            new CubicModel(move, ground ? OptionalDouble.empty() : OptionalDouble.of(20)), composition);
        var host = new Host() {
            @Override
            public Endpoint resolve(Locomotion input, long work) {
                var velocity = input.velocity().orElseThrow();
                require(input.observed().equals(current) && input.frame().equals(FRAME) && velocity.equals(ZERO),
                    "assigned endpoint is a rest target");
                var endpoint = new State(target.position(), velocity, current.state().support(), current.state().hostState());
                return new Endpoint(Status.READY, endpoint, 1);
            }

            @Override
            public Proof validate(Locomotion input, MovementPhase candidate, Trajectory trajectory, long work) {
                var bounds = trajectory.bounds(0, candidate.duration()).value().orElseThrow();
                boolean covered = withinRoom(bounds.minimum()) && withinRoom(bounds.maximum())
                    && (!ground || Math.abs(bounds.minimum().y()) < ERROR && Math.abs(bounds.maximum().y()) < ERROR);
                return new Proof(covered ? Status.READY : Status.COLLISION, WORLD, Coverage.WHOLE_MOVEMENT, 1);
            }
        };
        // At rest, the validated endpoint can also hold inside the same room.
        var prepared = retained ? steering.prepareRetainedPhase(request, host,
            new Boundary(new Revision(91, 1), (permit, input, candidate, trajectory, work) -> {
                var end = trajectory.sample(candidate.duration()).value().orElseThrow();
                var safe = distance(end.velocity(), ZERO) == 0 && withinRoom(end.position());
                return new BoundaryProof(safe ? Status.READY : Status.REFUSED, 1);
            })) : steering.preparePhase(request, host);
        return prepared.phase().orElseThrow(() -> new AssertionError("prepare ring phase " + prepared.diagnostics()));
    }

    private static AvoidanceSnapshot snapshot(List<ExecutionDriver> drivers, Revision population, Revision frame) {
        var time = drivers.getFirst().current.time();
        var actors = drivers.stream().map(driver -> {
            var observed = driver.current;
            var p = observed.state().position();
            double bottom = observed.state().support().isPresent() ? p.y() : p.y() - .125;
            return new Actor(observed, new Bounds(new Vec3(p.x() - .125, bottom, p.z() - .125),
                new Vec3(p.x() + .125, bottom + .25, p.z() + .125)), true);
        }).toList();
        var built = AvoidanceSnapshot.build(new Metadata(WORLD, population, frame, REGION, time, time),
            actors, SEPARATION, PROJECTION, SNAPSHOT_LIMITS);
        return built.snapshot().orElseThrow(() -> new AssertionError("formation population " + built));
    }

    private static ExecutionDriver driver(long body, Vec3 position, boolean ground) {
        return new ExecutionDriver(body, WORLD, new State(position, ZERO,
            ground ? OptionalLong.of(1) : OptionalLong.empty(), 0));
    }

    private static boolean withinRoom(Vec3 value) {
        return Math.abs(value.x()) <= 15 && Math.abs(value.y()) <= 15 && Math.abs(value.z()) <= 15;
    }

    private static double distance(Vec3 a, Vec3 b) {
        return Math.hypot(Math.hypot(a.x() - b.x(), a.y() - b.y()), a.z() - b.z());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
