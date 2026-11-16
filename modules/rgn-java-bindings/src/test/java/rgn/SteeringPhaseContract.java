// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.AbstractList;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Function;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.avoidance.NativePopulation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.avoidance.AvoidanceTrace;
import rgn.motion.avoidance.SeparationProof;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.Facing;
import rgn.motion.steering.Steering.FacingObservation;
import rgn.motion.steering.Steering.FacingSettings;
import rgn.motion.steering.Steering.Frame;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Limits;
import rgn.motion.steering.Steering.PlaneCorrection;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.TimeModel;
import rgn.motion.steering.Steering.Velocity;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase.Coverage;
import rgn.motion.steering.SteeringPhase.Endpoint;
import rgn.motion.steering.SteeringPhase.Host;
import rgn.motion.steering.SteeringPhase.Locomotion;
import rgn.motion.steering.SteeringPhase.NextPhase;
import rgn.motion.steering.SteeringPhase.PhysicalLimits;
import rgn.motion.steering.SteeringPhase.Preparation;
import rgn.motion.steering.SteeringPhase.Proof;
import rgn.motion.steering.SteeringPhase.Request;
import rgn.motion.steering.SteeringPhase.SampledModel;
import rgn.motion.steering.SteeringPhase.Trajectory;
import rgn.motion.steering.SteeringPhase.World;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringTargets.CollectionLimits;
import rgn.motion.steering.SteeringTargets.FormationAssignments;
import rgn.motion.steering.SteeringTargets.FormationFrame;
import rgn.motion.steering.SteeringTargets.FormationMemberAssignment;
import rgn.motion.steering.SteeringTargets.FormationRoster;
import rgn.motion.steering.SteeringTargets.FormationSlot;
import rgn.motion.steering.SteeringTargets;
import rgn.motion.steering.modes.FieldSteering;
import rgn.motion.steering.modes.Flock;
import rgn.motion.steering.modes.QueueSteering;
import rgn.motion.steering.modes.SectionSteering;
import rgn.motion.steering.modes.SideSteering;
import rgn.motion.steering.modes.TrafficSteering;
import rgn.motion.steering.modes.YieldSteering;
import rgn.movement.Contact;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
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

final class SteeringPhaseContract {
    private static final Revision WORLD = new Revision(21, 1);
    private static final Revision FRAME = new Revision(22, 1);
    private static final Revision GRANT = new Revision(23, 1);
    private static final Revision BOUNDARY = new Revision(26, 1);
    private static final Epoch EPOCH = new Epoch(FRAME, 0);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Vec3 FORWARD = new Vec3(0, 0, 1);
    private static final Vec3 VELOCITY = new Vec3(2, 0, 0);

    private SteeringPhaseContract() {}

    static final class Fixture implements Host {
        final State start, middle, terminal;
        final SampledMovement model;
        Trajectory borrow;
        int validations;
        boolean collision;
        boolean checkBorrowThread;
        Coverage coverage = Coverage.WHOLE_MOVEMENT;

        Fixture(boolean ground) { this(ground, 0); }

        Fixture(boolean ground, double lateralSpeed) {
            var support = ground ? OptionalLong.of(1) : OptionalLong.empty();
            start = new State(ZERO, ZERO, support, 101);
            middle = new State(new Vec3(.5, 0, lateralSpeed / 4), new Vec3(1, 0, lateralSpeed / 2),
                               support, 102);
            terminal =
                new State(new Vec3(2, 0, lateralSpeed), new Vec3(2, 0, lateralSpeed), support, 103);
            model = new SampledMovement(
                new Revision(24, 1), start,
                List.of(new SampledMovementStep(middle,
                                                new Bounds(start.position(), middle.position())),
                        new SampledMovementStep(
                            terminal, new Bounds(middle.position(), terminal.position()))),
                ground ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT, 2, 0, 2048);
        }

        Observation initial() { return new Observation(1, WORLD, 1, 0, start, Optional.empty()); }

        Request request(Observation observed, Epoch facingEpoch, long work) {
            return request(observed, facingEpoch, work, 0);
        }

        Request request(Observation observed, Epoch facingEpoch, long work, long conversionBytes) {
            var facing =
                new Facing("rgn.face-target", new FacingObservation(FORWARD, ZERO, facingEpoch, UP),
                           UP, null, null, null);
            var axes =
                new Composition(new Target(new Vec3(4, 0, 0), null), null, null, null, facing);
            var composition = new ExtendedComposition(
                axes, null, null, new Drive("rgn.move-velocity", EPOCH, new Velocity(VELOCITY)),
                OptionalDouble.empty(), null, null, null, null,
                new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
            var settings = new Settings(4, 10, 0, 1, OptionalDouble.empty(), null, null,
                                        OptionalDouble.empty(), new FacingSettings(2, 4, 10));
            return new Request(new World(WORLD, FRAME, ZERO), 1, GRANT, new Revision(25, 1),
                               observed, 2, settings,
                               new Limits(2, 32, 4096, conversionBytes, 0, work),
                               new PhysicalLimits(1e-9, 1e-9, 1e-9, 1, 4096, 4096, 4096),
                               new SampledModel(model), composition);
        }

        @Override
        public Endpoint resolve(Locomotion input, long available) {
            require(input.velocity().orElseThrow().equals(terminal.velocity()) &&
                        input.frame().equals(FRAME) &&
                        Math.abs(input.angularVelocity().orElseThrow().y() - Math.PI / 4) < 1e-11 &&
                        input.facing().orElseThrow().epoch().equals(EPOCH),
                    "host receives both axes");
            return new Endpoint(Status.READY, terminal, 1);
        }

        @Override
        public Proof validate(Locomotion input, MovementPhase phase, Trajectory trajectory,
                              long available) {
            borrow = trajectory;
            ++validations;
            if (checkBorrowThread) {
                checkBorrowThread = false;
                verifyBorrowThread(trajectory);
            }
            var sample = trajectory.sample(1);
            var bounds = trajectory.bounds(0, phase.duration());
            if (sample.status() != Status.READY || bounds.status() != Status.READY)
                return new Proof(sample.status() != Status.READY ? sample.status()
                                                                 : bounds.status(),
                                 input.observed().source(), Coverage.ENDPOINTS, 0);
            require(sample.status() == Status.READY &&
                        sample.value().orElseThrow().hostState() == middle.hostState() &&
                        bounds.value().orElseThrow().equals(
                            new Bounds(start.position(), terminal.position())),
                    "validator queries the middle pose and reference sweep");
            var status = collision && sample.value().orElseThrow().position().x() == .5
                             ? Status.COLLISION
                             : Status.READY;
            return new Proof(status, input.observed().source(), coverage, 1);
        }
    }

    private static void verifyBorrowThread(Trajectory trajectory) {
        var sampleFailure = new AtomicReference<Throwable>();
        var boundsFailure = new AtomicReference<Throwable>();
        var other = new Thread(() -> {
            try {
                trajectory.sample(1);
            } catch (Throwable failure) {
                sampleFailure.set(failure);
            }
            try {
                trajectory.bounds(0, 1);
            } catch (Throwable failure) {
                boundsFailure.set(failure);
            }
        });
        other.start();
        try {
            other.join();
        } catch (InterruptedException failure) {
            Thread.currentThread().interrupt();
            throw new AssertionError(failure);
        }
        require(sampleFailure.get() instanceof IllegalStateException
                && boundsFailure.get() instanceof IllegalStateException,
            "active trajectory refuses sampling and bounds from another thread");
    }

    static void run(Steering steering) {
        formationPlacements(steering);
        formationMembers(steering);
        formationCenters(steering);
        flockContracts(steering);
        queueBindings(steering);
        yieldBindings(steering);
        populationOwnership();
        runGuides(steering);
        overtakeBindings();
        mergeBindings();
        trafficAdmissions(steering);
        runFields(steering);
        course(steering, true);
        course(steering, false);
        course(steering, true, true);
        course(steering, false, true);
        refusals(steering);
        interrupt(steering);
        conditionalRefusals(steering);
        interrupt(steering, true);
        retained(steering, true);
        retained(steering, false);
        continuation(steering, true, Status.READY);
        continuation(steering, false, Status.READY);
        continuation(steering, true, Status.COLLISION);
        continuation(steering, false, Status.WORK_LIMIT);
        continuation(steering, true, Status.READY, true);
        continuation(steering, false, Status.READY, true);
        continuation(steering, true, Status.COLLISION, true);
        continuation(steering, true, Status.READY, true, true);
        continuation(steering, false, Status.READY, true, true);
        continuation(steering, true, Status.COLLISION, true, true);
        System.out.println(
            "Steering Java phase: retained Ground/Volume continuation, refusals and observed release");
    }

    private static AvoidanceSnapshot.Actor formationActor(Observation observed) {
        var half = new Vec3(.125, .125, .125);
        var point = observed.state().position();
        return new AvoidanceSnapshot.Actor(observed,
            new Bounds(new Vec3(point.x() - half.x(), point.y() - half.y(), point.z() - half.z()),
                new Vec3(point.x() + half.x(), point.y() + half.y(), point.z() + half.z())),
            true);
    }

    private static AvoidanceSnapshot.Actor flockActor(
        long body, Vec3 position, Vec3 velocity, boolean hasVelocity) {
        var observed = new Observation(body, WORLD, 1, 0,
            new State(position, velocity, OptionalLong.empty(), 0), Optional.empty());
        var actor = formationActor(observed);
        return new AvoidanceSnapshot.Actor(observed, actor.envelope(), hasVelocity);
    }

    private static AvoidanceSnapshot steeringSnapshot(
        AvoidanceSnapshot.Metadata snapshot, List<AvoidanceSnapshot.Actor> actors, double maximumActorSpeed) {
        var built = AvoidanceSnapshot.build(
            snapshot, actors, new AvoidanceSnapshot.Separation(2, maximumActorSpeed, .5, 0),
            new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0),
            new AvoidanceSnapshot.Limits(4096, 16384, actors.size(), 2, 4096));
        return built.snapshot().orElseThrow(() -> new AssertionError(built));
    }

    private static AvoidanceSnapshot.Metadata steeringSnapshotDescription(Revision population) {
        var coverage = new Bounds(new Vec3(-64, -64, -64), new Vec3(64, 64, 64));
        return new AvoidanceSnapshot.Metadata(WORLD, population, FRAME, coverage, 0, 0);
    }

    static void flockContracts(Steering steering) {
        flockPreferences();
        flockAdmission(steering, false);
        flockAdmission(steering, true);
    }

    private static void flockPreferences() {
        var population = new Revision(40, 1);
        var self = flockActor(1, ZERO, ZERO, true);
        var actors = List.of(self, flockActor(2, new Vec3(1, 0, 0), new Vec3(0, 0, 2), true),
            flockActor(3, UP, new Vec3(9, 9, 9), false),
            flockActor(4, new Vec3(-1, 0, 0), new Vec3(-9, -9, -9), true));
        var settings = new Flock.Settings(
            new Flock.Influence(2, 1), new Flock.Influence(2, 2), new Flock.Influence(2, 1), 2, 4);
        var membership = new Flock.Membership(population, new long[] {1, 1, 1, 2});
        var limits = new Flock.Limits(1024, 32, 24, 3, 4096);
        try (var snapshot = steeringSnapshot(steeringSnapshotDescription(population), actors, 20)) {
            var request = new Flock.Request(0, self.observation(), FRAME, membership, settings);
            var result = Flock.evaluate(snapshot, request, limits);
            var terms = result.preferences().orElseThrow(() -> new AssertionError(result));
            var velocity = terms.velocity().orElseThrow();
            var separation = terms.separation().orElseThrow();
            require(result.status() == Status.READY && result.candidates() == 3
                    && result.scratchPeakBytes() == 24 && separation.x() == -.5
                    && separation.y() == -.5 && separation.z() == 0
                    && terms.cohesion().orElseThrow().equals(new Vec3(1, 1, 0))
                    && terms.alignment().orElseThrow().equals(new Vec3(0, 0, 2))
                    && Math.abs(velocity.x() - .375) < 1e-12
                    && Math.abs(velocity.y() - .375) < 1e-12 && Math.abs(velocity.z() - .5) < 1e-12,
                "flock parity with the native group and position-only corpus");
            var capped = Flock.evaluate(snapshot, request, new Flock.Limits(1024, 32, 24, 2, 4096));
            require(capped.status() == Status.MEMORY_LIMIT && capped.candidates() == 3
                    && capped.preferences().isEmpty(),
                "independent candidate counts against the cap");
            var scratch =
                Flock.evaluate(snapshot, request, new Flock.Limits(1024, 32, 23, 3, 4096));
            var groups = Flock.evaluate(snapshot, request, new Flock.Limits(1024, 31, 24, 3, 4096));
            var wire = Flock.evaluate(
                snapshot, request, new Flock.Limits(1024, 32, 24, 3, result.wireBytes() - 1));
            var work = Flock.evaluate(
                snapshot, request, new Flock.Limits(result.work() - 1, 32, 24, 3, 4096));
            var exact = Flock.evaluate(
                snapshot, request,
                new Flock.Limits(result.work(), 32, 24, result.candidates(), result.wireBytes()));
            require(scratch.status() == Status.MEMORY_LIMIT && scratch.scratchPeakBytes() == 0 &&
                        groups.status() == Status.MEMORY_LIMIT && groups.scratchPeakBytes() == 0 &&
                        groups.work() == 0 && groups.preferences().isEmpty() &&
                        wire.status() == Status.MEMORY_LIMIT && wire.work() == 0 &&
                        work.status() == Status.WORK_LIMIT && work.preferences().isEmpty() &&
                        exact.equals(result),
                    "independent quotas");
            var otherFrame = new Flock.Request(
                0, self.observation(), new Revision(FRAME.identity(), 2), membership, settings);
            var stale = new Flock.Request(0, self.observation(), FRAME,
                new Flock.Membership(new Revision(40, 2), membership.groups()), settings);
            var wrongFrame = Flock.evaluate(snapshot, otherFrame, limits);
            var pastPopulation = Flock.evaluate(snapshot, stale, limits);
            require(wrongFrame.status() == Status.INVALID && wrongFrame.preferences().isEmpty() &&
                        pastPopulation.status() == Status.STALE &&
                        pastPopulation.preferences().isEmpty(),
                    "frame and population must match");
            var unrelated = new Flock.Request(0, self.observation(), FRAME,
                new Flock.Membership(population, new long[] {1, 2, 2, 2}), settings);
            var empty = Flock.evaluate(snapshot, unrelated, limits);
            require(empty.status() == Status.READY
                    && empty.preferences().orElseThrow().velocity().isEmpty(),
                "no group neighbors is a ready evaluation without a preferred velocity");
            System.out.printf(
                "Flock Java: candidates=%d work=%d wireBytes=%d scratchPeakBytes=%d%n",
                result.candidates(), result.work(), result.wireBytes(), result.scratchPeakBytes());
        }
    }

    private static void flockAdmission(Steering steering, boolean blocked) {
        var fixture = new Fixture(false);
        var observed = fixture.initial();
        var population = new Revision(41, blocked ? 2 : 1);
        var description = steeringSnapshotDescription(population);
        var disabled = new Flock.Influence(0, 0);
        var request = new Flock.Request(0, observed, FRAME,
            new Flock.Membership(population, new long[] {1, 1, 2}),
            new Flock.Settings(disabled, disabled, new Flock.Influence(8, 1), 0, 0));
        // The clear peers start six units away and can travel at most four
        // during the proof. The blocked outsider begins on the actual sweep.
        var outsider = blocked ? new Vec3(.5, 0, 0) : new Vec3(0, 0, -6);
        var actors = List.of(formationActor(observed),
            flockActor(2, new Vec3(0, 0, 6), VELOCITY, true), flockActor(3, outsider, ZERO, true));
        try (var snapshot = steeringSnapshot(description, actors, 2)) {
            var preference =
                Flock.evaluate(snapshot, request, new Flock.Limits(4096, 24, 16, 2, 4096));
            var velocity = preference.preferences()
                               .orElseThrow(() -> new AssertionError(preference))
                               .velocity()
                               .orElseThrow();
            require(velocity.equals(VELOCITY), "only the group mate contributes to alignment");
            var base = fixture.request(observed, EPOCH, 256);
            var previous = base.composition();
            var composition = new ExtendedComposition(previous.axes(), null, null,
                new Drive("rgn.move-velocity", EPOCH, new Velocity(velocity)),
                OptionalDouble.empty(), null, null, null, null, previous.settings());
            var physical = new Request(base.world(), base.body(), base.execution(),
                base.configuration(), observed, base.duration(), base.steering(), base.limits(),
                base.physical(), base.model(), composition);
            try (var phase = ready(steering.preparePhase(physical, fixture))) {
                // The fixture's motion stays inside these bounds throughout
                // each interval, so the peer proof can reuse the whole sweep.
                var bounds = new Bounds(fixture.start.position(), fixture.terminal.position());
                var trace = new AvoidanceTrace.Trace(observed, FRAME, fixture.terminal, 0,
                    base.duration(), 0,
                    (begin, end, work) -> new SeparationProof.BoundsResult(Status.READY, bounds, 1));
                var proof = AvoidanceTrace.verify(snapshot,
                    new SeparationProof.ProofEpoch(WORLD, population, FRAME), trace,
                    new SeparationProof.ProofLimits(8192, 8192, 1, 2, 10));
                require(proof.status() == (blocked ? Status.UNSUPPORTED : Status.READY)
                        && phase.execution().report().authority() == Authority.FREE,
                    "peer proof guards publication even when the independent body contributes no steering "
                        + proof);
            }
        }
    }

    static void queueBindings(Steering steering) {
        var fixture = new Fixture(false);
        var observed = fixture.initial();
        var forward = new Vec3(1, 0, 0);
        var order = new Revision(46, 1);
        var settings = new QueueSteering.Settings(1, 0, 1, 2, 1);
        var limits = new SteeringTargets.FixedLimits(4096, 2);
        long expectedWire = 0;
        for (int count : new int[] {2, 16, 128}) {
            var actors = new ArrayList<AvoidanceSnapshot.Actor>(count);
            actors.add(formationActor(observed));
            actors.add(flockActor(2, new Vec3(4.25, 0, 0), ZERO, true));
            for (int index = 2; index < count; ++index) {
                actors.add(flockActor(index + 1, new Vec3(index + 5, 0, 0), ZERO, false));
            }
            var population = new Revision(47, count);
            var region = new Bounds(new Vec3(-8, -8, -8), new Vec3(count + 8, 8, 8));
            var built = AvoidanceSnapshot.build(
                new AvoidanceSnapshot.Metadata(WORLD, population, FRAME, region, 0, 0), actors,
                new AvoidanceSnapshot.Separation(2, 2, .5, 0),
                new AvoidanceSnapshot.Projection(forward, 0, 0, 0),
                new AvoidanceSnapshot.Limits(65536, 1 << 18, count, 4, 1 << 18));
            var link = new QueueSteering.Link(order, population, count, 0, 1);
            var request =
                new QueueSteering.Request(observed, count - 1, order, EPOCH, forward, settings);
            try (var snapshot = built.snapshot().orElseThrow(() -> new AssertionError(built))) {
                var result = QueueSteering.evaluate(snapshot, link, request, limits);
                var preference = result.preference().orElseThrow(() -> new AssertionError(result));
                require(result.status() == Status.READY && result.work() == 2
                        && preference.predecessor() == 2 && Math.abs(preference.gap() - 4) < 1e-12
                        && preference.velocity().equals(VELOCITY)
                        && preference.terminalSpeedLimit() == 2 && preference.epoch().equals(EPOCH),
                    "published pair yields its capped native velocity");
                if (expectedWire == 0) {
                    expectedWire = result.wireBytes();
                }
                require(result.wireBytes() == expectedWire,
                    "queue wire bytes independent of order size");
                if (count == 16) {
                    queueRefusals(snapshot, link, request, result.wireBytes());
                    prepareQueuePreference(steering, fixture, preference);
                }
                int headIndex = count == 2 ? 1 : 2;
                var head = new QueueSteering.Link(order, population, count, headIndex, -1);
                var guidance = new QueueSteering.Request(
                    actors.get(headIndex).observation(), 0, order, EPOCH, forward, settings);
                var first = QueueSteering.evaluate(snapshot, head, guidance, limits);
                require(first.status() == Status.READY && first.work() == 1
                        && first.preference().isEmpty(),
                    "head leaves host guidance intact without reading a predecessor");
            }
        }
        queueBraking(observed, order, limits);
        System.out.printf("Queue Java: sizes 2/16/128, followerWork=2 wireBytes=%d%n",
                          expectedWire);
    }

    private static void queueBraking(Observation observed, Revision order,
                                     SteeringTargets.FixedLimits limits) {
        var population = new Revision(47, 1);
        var forward = new Vec3(1, 0, 0);
        var actors =
            List.of(formationActor(observed), flockActor(2, new Vec3(.5, 0, 0), forward, true));
        try (var snapshot = steeringSnapshot(steeringSnapshotDescription(population), actors, 2)) {
            var link = new QueueSteering.Link(order, population, actors.size(), 0, 1);
            var settings = new QueueSteering.Settings(.125, 0, 1, 2, .5);
            var request = new QueueSteering.Request(observed, 1, order, EPOCH, forward, settings);
            var result = QueueSteering.evaluate(snapshot, link, request, limits);
            var preference = result.preference().orElseThrow(() -> new AssertionError(result));
            require(
                result.status() == Status.READY && result.work() == 2 &&
                    preference.predecessor() == 2 && Math.abs(preference.gap() - .25) < 1e-12 &&
                    Math.abs(preference.terminalSpeedLimit() - Math.sqrt(.125)) < 1e-12 &&
                    preference.velocity().equals(new Vec3(preference.terminalSpeedLimit(), 0, 0)) &&
                    preference.epoch().equals(EPOCH),
                "the near predecessor limits both the output velocity and terminal speed");
        }
    }

    private static void queueRefusals(AvoidanceSnapshot snapshot, QueueSteering.Link link,
        QueueSteering.Request request, long wireBytes) {
        var limits = new SteeringTargets.FixedLimits(4096, 2);
        var stale = new QueueSteering.Request(request.observed(), request.rank(),
            new Revision(46, 2), request.epoch(), request.forward(), request.settings());
        var invalid = new QueueSteering.Link(link.order(), link.population(), link.count(), 0, 0);
        var unknown = new QueueSteering.Link(link.order(), link.population(), link.count(), 0, 2);
        var outOfRange = new QueueSteering.Link(link.order(), link.population(), link.count(),
                                                link.selfIndex(), link.count());
        var pastOrder = QueueSteering.evaluate(snapshot, link, stale, limits);
        var sameActor = QueueSteering.evaluate(snapshot, invalid, request, limits);
        var outside = QueueSteering.evaluate(snapshot, outOfRange, request, limits);
        require(pastOrder.status() == Status.STALE && pastOrder.preference().isEmpty() &&
                    sameActor.status() == Status.INVALID && sameActor.preference().isEmpty() &&
                    outside.status() == Status.INVALID && outside.preference().isEmpty(),
                "the link requires a current order and distinct bodies");
        var missing = QueueSteering.evaluate(snapshot, unknown, request, limits);
        require(missing.status() == Status.MISSING_DATA
                && missing.issue() == Steering.Issue.MISSING_TARGET_MOTION
                && missing.preference().isEmpty(),
            "a predecessor without observed velocity cannot guide the follower");
        var work = QueueSteering.evaluate(
            snapshot, link, request, new SteeringTargets.FixedLimits(4096, 1));
        var wire = QueueSteering.evaluate(
            snapshot, link, request, new SteeringTargets.FixedLimits(wireBytes - 1, 2));
        var exact = QueueSteering.evaluate(snapshot, link, request,
                                           new SteeringTargets.FixedLimits(wireBytes, 2));
        require(work.status() == Status.WORK_LIMIT && work.work() == 1 &&
                    work.issue() == Steering.Issue.NONE && work.preference().isEmpty() &&
                    wire.status() == Status.MEMORY_LIMIT && wire.issue() == Steering.Issue.NONE &&
                    wire.work() == 0 && exact.status() == Status.READY && exact.work() == 2,
                "queue work and wire budgets");
    }

    private static void prepareQueuePreference(
        Steering steering, Fixture fixture, QueueSteering.Preference preference) {
        var base = fixture.request(fixture.initial(), EPOCH, 256, 4096);
        var previous = base.composition();
        var composition = new ExtendedComposition(previous.axes(), null, null,
            new Drive("rgn.move-velocity", preference.epoch(), new Velocity(preference.velocity())),
            OptionalDouble.of(preference.terminalSpeedLimit()), null, null, null, null,
            previous.settings());
        var physical = new Request(base.world(), base.body(), base.execution(),
            base.configuration(), base.observed(), base.duration(), base.steering(), base.limits(),
            base.physical(), base.model(), composition);
        var host = new Host() {
            @Override
            public Endpoint resolve(Locomotion input, long work) {
                require(input.terminalSpeedLimit().orElseThrow() == preference.terminalSpeedLimit(),
                    "locomotion receives the native terminal cap");
                return fixture.resolve(input, work);
            }

            @Override
            public Proof validate(
                Locomotion input, MovementPhase phase, Trajectory trajectory, long work) {
                return fixture.validate(input, phase, trajectory, work);
            }
        };
        try (var phase = ready(steering.preparePhase(physical, host))) {
            require(phase.execution().report().authority() == Authority.FREE
                    && fixture.validations == 1,
                "queue guidance follows normal physical preparation before publication");
        }
        fixture.collision = true;
        var blocked = steering.preparePhase(physical, host);
        require(blocked.diagnostics().status() == Status.COLLISION && blocked.phase().isEmpty(),
            "queue terminal speed cap does not replace continuous body proof");
    }

    static void yieldBindings(Steering steering) {
        var fixture = new Fixture(false);
        var observed = fixture.initial();
        var interaction = new Revision(48, 1);
        var population = new Revision(49, 1);
        var clearPopulation = new Revision(49, 2);
        var narrowPopulation = new Revision(49, 3);
        var self = formationActor(observed);
        var priority = flockActor(2, new Vec3(6, 0, 0), ZERO, true);
        var outsider = flockActor(3, new Vec3(1.25, 0, 0), ZERO, true);
        var limits = new SteeringTargets.FixedLimits(4096, 128);
        var settings = new YieldSteering.Settings(.125, .5);
        var request = new YieldSteering.Request(observed, 0, interaction, EPOCH, settings);
        var conflict = new Bounds(new Vec3(4, -.25, -.25), new Vec3(5, .25, .25));
        var crossing = new Bounds(new Vec3(-.25, -.25, -.25), new Vec3(.25, .25, .25));
        var narrowCoverage = new Bounds(new Vec3(-1, -1, -1), new Vec3(1, 1, 1));
        try (var blocked = steeringSnapshot(steeringSnapshotDescription(population),
                                            List.of(self, priority, outsider), 2);
             var clear = steeringSnapshot(steeringSnapshotDescription(clearPopulation),
                                          List.of(self, priority), 2);
             var narrow =
                 steeringSnapshot(new AvoidanceSnapshot.Metadata(WORLD, narrowPopulation, FRAME,
                                                                 narrowCoverage, 0, 0),
                                  List.of(self, priority), 2)) {
            var point = new Vec3(2, 0, 0);
            var approach = new YieldSteering.Directive(interaction, population, 1, 2, conflict,
                YieldSteering.Mode.APPROACH, false, Optional.of(point));
            var result = YieldSteering.evaluate(blocked, approach, request, limits);
            var preference = result.preference().orElseThrow(() -> new AssertionError(result));
            var guidance = preference.guidance().orElseThrow();
            require(result.status() == Status.READY && result.work() == 1
                    && preference.epoch().equals(EPOCH)
                    && preference.action() == YieldSteering.Action.APPROACH
                    && guidance.target().orElseThrow().equals(point)
                    && guidance.terminalSpeedLimit().isEmpty(),
                "approach carries the native arrival target and epoch");
            prepareYieldPreference(steering, fixture, preference);

            var refuge = new YieldSteering.Directive(interaction, population, 1, 2, conflict,
                YieldSteering.Mode.GIVE_WAY, false, Optional.of(FORWARD));
            var giveWay =
                YieldSteering.evaluate(blocked, refuge, request, limits).preference().orElseThrow();
            require(giveWay.action() == YieldSteering.Action.GIVE_WAY
                    && giveWay.guidance().orElseThrow().target().orElseThrow().equals(FORWARD),
                "refuge target by value");
            var invalid = new YieldSteering.Directive(interaction, population, 1, 2, conflict,
                YieldSteering.Mode.GIVE_WAY, false, Optional.of(new Vec3(3.75, 0, 0)));
            var rejectedRefuge = YieldSteering.evaluate(blocked, invalid, request, limits);
            require(rejectedRefuge.status() == Status.INVALID &&
                        rejectedRefuge.preference().isEmpty(),
                    "refuse refuge that overlaps the conflict");

            var waiting = new YieldSteering.Directive(interaction, population, 1, 2, crossing,
                YieldSteering.Mode.UNTIL_CLEAR, false, Optional.empty());
            var released = new YieldSteering.Directive(interaction, population, 1, 2, crossing,
                YieldSteering.Mode.UNTIL_CLEAR, true, Optional.empty());
            var held = YieldSteering.evaluate(blocked, waiting, request, limits)
                           .preference()
                           .orElseThrow();
            var blockedResult = YieldSteering.evaluate(blocked, released, request, limits);
            var blockedPreference = blockedResult.preference().orElseThrow();
            require(held.action() == YieldSteering.Action.HOLD && held.possibleBlockers() == 0
                    && held.guidance().orElseThrow().terminalSpeedLimit().orElseThrow() == 0
                    && blockedPreference.action() == YieldSteering.Action.HOLD
                    && blockedPreference.possibleBlockers() == 1,
                "owner claim and independent observed actor both cause a hold");
            var resume = new YieldSteering.Directive(interaction, clearPopulation, 1, 2, crossing,
                YieldSteering.Mode.UNTIL_CLEAR, true, Optional.empty());
            var clearResult = YieldSteering.evaluate(clear, resume, request, limits);
            var clearPreference = clearResult.preference().orElseThrow();
            require(clearPreference.action() == YieldSteering.Action.RESUME
                    && clearPreference.possibleBlockers() == 0
                    && clearPreference.guidance().isEmpty(),
                "covered empty zone allows resuming without issuing guidance");
            var uncovered = new YieldSteering.Directive(interaction, narrowPopulation, 1, 2,
                crossing, YieldSteering.Mode.UNTIL_CLEAR, true, Optional.empty());
            var stale =
                new YieldSteering.Request(observed, 0, new Revision(48, 2), EPOCH, settings);
            var moved = new Observation(observed.body(), observed.source(), observed.version() + 1,
                                        observed.time(), observed.state(), observed.owner());
            var newerBody = new YieldSteering.Request(moved, 0, interaction, EPOCH, settings);
            var oldInteraction = YieldSteering.evaluate(clear, resume, stale, limits);
            var oldBody = YieldSteering.evaluate(clear, resume, newerBody, limits);
            var outsideCoverage = YieldSteering.evaluate(narrow, uncovered, request, limits);
            require(outsideCoverage.status() == Status.MISSING_DATA &&
                        outsideCoverage.preference().isEmpty() &&
                        oldInteraction.status() == Status.STALE &&
                        oldInteraction.preference().isEmpty() && oldBody.status() == Status.STALE &&
                        oldBody.preference().isEmpty(),
                    "coverage and freshness are required on release");
            var work = YieldSteering.evaluate(
                clear, resume, request, new SteeringTargets.FixedLimits(4096, 1));
            var wire = YieldSteering.evaluate(clear, resume, request,
                new SteeringTargets.FixedLimits(result.wireBytes() - 1, 128));
            var exact = YieldSteering.evaluate(
                clear, resume, request,
                new SteeringTargets.FixedLimits(result.wireBytes(), clearResult.work()));
            require(work.status() == Status.WORK_LIMIT && work.work() == 1 &&
                        work.preference().isEmpty() && wire.status() == Status.MEMORY_LIMIT &&
                        wire.work() == 0 && wire.preference().isEmpty() &&
                        blockedResult.wireBytes() == result.wireBytes() &&
                        clearResult.wireBytes() == result.wireBytes() && exact.equals(clearResult),
                    "wire size is independent of the population and both budgets are enforced");
            System.out.printf(
                "Yield Java: approachWork=%d blockedWork=%d resumeWork=%d wireBytes=%d%n",
                result.work(), blockedResult.work(), clearResult.work(), result.wireBytes());
        }
    }

    static void populationOwnership() {
        var observation = new Fixture(false).initial();
        var revision = new Revision(46, 1);
        var limits = new SteeringTargets.FixedLimits(4096, 128);
        var link = new QueueSteering.Link(revision, revision, 1, 0, -1);
        var request = new QueueSteering.Request(observation, 0, revision, EPOCH, FORWARD,
                                                new QueueSteering.Settings(1, 0, 1, 2, 1));
        var conflict = new Bounds(new Vec3(4, -.25, -.25), new Vec3(5, .25, .25));
        var directive = new YieldSteering.Directive(revision, revision, observation.body(), -1,
                                                    conflict, YieldSteering.Mode.APPROACH, false,
                                                    Optional.of(new Vec3(2, 0, 0)));
        var yielding = new YieldSteering.Request(observation, 0, revision, EPOCH,
                                                 new YieldSteering.Settings(.125, .5));
        AvoidanceSnapshot foreign = () -> {
            throw new AssertionError("A rejected snapshot remains host-owned");
        };
        for (var snapshot : new AvoidanceSnapshot[] {foreign, null}) {
            for (var evaluate : List.<Runnable>of(
                     ()
                         -> QueueSteering.evaluate(snapshot, link, request, limits),
                     () -> YieldSteering.evaluate(snapshot, directive, yielding, limits))) {
                try {
                    evaluate.run();
                    throw new AssertionError("A host snapshot is not a native population");
                } catch (IllegalArgumentException expected) {
                    require(expected.getMessage().contains("RGN-built avoidance snapshot"),
                            "reject a snapshot without an RGN capability");
                }
            }
        }
        try (var snapshot = steeringSnapshot(steeringSnapshotDescription(revision),
                                             List.of(formationActor(observation)), 2);
             var alias =
                 NativePopulation.nativeValue(snapshot).share(4096).snapshot().orElseThrow()) {
            var queue = (Runnable)() -> QueueSteering.evaluate(snapshot, link, request, limits);
            var priority =
                (Runnable)() -> YieldSteering.evaluate(snapshot, directive, yielding, limits);
            for (var evaluate : List.of(queue, priority)) {
                var failure = new AtomicReference<Throwable>();
                try {
                    Thread.ofVirtual()
                        .start(() -> {
                            try {
                                evaluate.run();
                            } catch (Throwable error) {
                                failure.set(error);
                            }
                        })
                        .join();
                } catch (InterruptedException error) {
                    Thread.currentThread().interrupt();
                    throw new AssertionError(error);
                }
                require(failure.get() instanceof WrongThreadException,
                        "both terminals check the Java owner thread");
            }
            snapshot.close();
            for (var evaluate : List.of(queue, priority)) {
                try {
                    evaluate.run();
                    throw new AssertionError("A closed JNI snapshot cannot be borrowed");
                } catch (IllegalStateException expected) {
                    require(expected.getMessage().contains("closed"), "closed peer diagnostic");
                }
            }
            require(QueueSteering.evaluate(alias, link, request, limits).status() == Status.READY &&
                        YieldSteering.evaluate(alias, directive, yielding, limits).status() ==
                            Status.READY,
                    "the same native population remains available under a live alias");
        }
    }

    private static void prepareYieldPreference(
        Steering steering, Fixture fixture, YieldSteering.Preference preference) {
        var base = fixture.request(fixture.initial(), preference.epoch(), 256, 4096);
        var previous = base.composition();
        var guidance = preference.guidance().orElseThrow();
        var axes = new Composition(new Target(guidance.target().orElseThrow(), null), null, null,
            null, previous.axes().facing());
        var composition = new ExtendedComposition(axes, guidance.linearAlgorithm(), null, null,
            guidance.terminalSpeedLimit(), null, null, null, null, previous.settings());
        var settings = new Settings(4, 10, 0, 4, OptionalDouble.empty(), null, null,
            OptionalDouble.empty(), base.steering().facing());
        var physical = new Request(base.world(), base.body(), base.execution(),
            base.configuration(), base.observed(), base.duration(), settings, base.limits(),
            base.physical(), base.model(), composition);
        try (var phase = ready(steering.preparePhase(physical, fixture))) {
            require(phase.execution().report().authority() == Authority.FREE
                    && fixture.validations == 1,
                "yield guidance uses physical preparation without taking authority");
        }
        fixture.collision = true;
        var blocked = steering.preparePhase(physical, fixture);
        require(blocked.diagnostics().status() == Status.COLLISION && blocked.phase().isEmpty(),
            "a valid refuge still requires a valid swept body");
    }

    static void runGuides(Steering steering) {
        sideBinding(steering);
        sectionBinding(steering);
    }

    private static void sideBinding(Steering steering) {
        var revision = new Revision(50, 1);
        var frame = new Frame(ZERO, new Vec3(1, 0, 0), UP, ZERO, ZERO, EPOCH, revision);
        var guide = new SideSteering.Guide(frame, -2, 2);
        var expected = new SideSteering.GuideEpoch(EPOCH, revision);
        var left = SideSteering.Side.LEFT;
        var right = SideSteering.Side.RIGHT;
        var observed = new Fixture(false).initial();
        var hull = new Bounds(new Vec3(-.2, -.2, -.3), new Vec3(.2, .2, .2));
        var obstacle = new Bounds(new Vec3(1, -.3, -.4), new Vec3(2, .3, .7));
        var passing =
            new SideSteering.PassingRequest(observed, observed, hull, obstacle, EPOCH, .5, .1);
        var limits = new SteeringTargets.FixedLimits(4096, 2);
        var keep = SideSteering.keep(guide, expected, right, .5, limits);
        var keepPlane = keep.normal().orElseThrow(() -> new AssertionError(keep));
        var passLeft = SideSteering.pass(guide, expected, left, passing, limits);
        var passRight = SideSteering.pass(guide, expected, right, passing, limits);
        var leftPlane = passLeft.normal().orElseThrow(() -> new AssertionError(passLeft));
        var rightPlane = passRight.normal().orElseThrow(() -> new AssertionError(passRight));
        var leftNormal = new Vec3(0, 0, -1);
        require(keep.status() == Status.READY && keep.work() == 1 &&
                    keepPlane.signedDistance() == -.5 && keepPlane.normal().equals(leftNormal) &&
                    keepPlane.epoch().equals(EPOCH) && passLeft.work() == 2 &&
                    passRight.work() == 2 && keep.wireBytes() == 336 &&
                    passLeft.wireBytes() == 744 && passLeft.wireBytes() == passRight.wireBytes() &&
                    leftPlane.strategy().equals("rgn.maintain-plane") &&
                    leftPlane.epoch().equals(EPOCH) && leftPlane.normal().equals(leftNormal) &&
                    rightPlane.normal().equals(leftNormal) && leftPlane.signedDistance() >= .7 &&
                    leftPlane.signedDistance() < .7 + 1e-12 &&
                    rightPlane.signedDistance() <= -1.1 &&
                    rightPlane.signedDistance() > -1.1 - 1e-12,
                "both passing sides match the asymmetric native envelope corpus");
        var reversedFrame = new Frame(ZERO, new Vec3(-1, 0, 0), UP, ZERO, ZERO, EPOCH, revision);
        var reversed = SideSteering.keep(
            new SideSteering.Guide(reversedFrame, -2, 2), expected, left, .5, limits);
        var reversedNormal = reversed.normal().orElseThrow().normal();
        require(reversedNormal.x() == 0 && reversedNormal.y() == 0 && reversedNormal.z() == 1,
            "inverting the guide inverts the normal");
        var impossible = SideSteering.pass(
            new SideSteering.Guide(frame, -1, 2), expected, right, passing, limits);
        require(impossible.status() == Status.INVALID && impossible.normal().isEmpty()
                && impossible.issue() == Steering.Issue.INCOMPATIBLE_AXIS,
            "guide cannot fit the requested pass");
        var next = new Observation(observed.body(), observed.source(), observed.version() + 1,
            observed.time(), observed.state(), observed.owner());
        var staleSample =
            new SideSteering.PassingRequest(next, observed, hull, obstacle, EPOCH, .5, .1);
        var staleGuide = new SideSteering.GuideEpoch(EPOCH, new Revision(50, 2));
        var stalePass = SideSteering.pass(guide, expected, right, staleSample, limits);
        var staleKeep = SideSteering.keep(guide, staleGuide, right, .5, limits);
        require(stalePass.status() == Status.STALE && stalePass.normal().isEmpty() &&
                    stalePass.issue() == Steering.Issue.STALE_TARGET &&
                    staleKeep.status() == Status.STALE && staleKeep.normal().isEmpty(),
                "stale body and guide are rejected");
        sideGrants(keep, grant -> SideSteering.keep(guide, expected, right, .5, grant));
        sideGrants(passLeft, grant -> SideSteering.pass(guide, expected, left, passing, grant));
        sideGrants(passRight, grant -> SideSteering.pass(guide, expected, right, passing, grant));
        prepareSidePreference(steering, rightPlane);
        System.out.printf("Side Java: keepWork=%d passWork=%d keepWireBytes=%d passWireBytes=%d%n",
            keep.work(), passRight.work(), keep.wireBytes(), passRight.wireBytes());
    }

    private static void
    sideGrants(SideSteering.Outcome expected,
               Function<SteeringTargets.FixedLimits, SideSteering.Outcome> evaluate) {
        long bytes = expected.wireBytes(), work = expected.work();
        require(expected.status() == Status.READY &&
                    evaluate.apply(new SteeringTargets.FixedLimits(bytes, work)).equals(expected),
                "exact side wire and work preserve the plane");
        var shortWork = evaluate.apply(new SteeringTargets.FixedLimits(bytes, work - 1));
        var shortWire = evaluate.apply(new SteeringTargets.FixedLimits(bytes - 1, work));
        require(shortWork.status() == Status.WORK_LIMIT && shortWork.work() == work - 1 &&
                    shortWork.normal().isEmpty() && shortWire.status() == Status.MEMORY_LIMIT &&
                    shortWire.work() == 0 && shortWire.normal().isEmpty(),
                "one missing side credit or wire byte leaves no plane");
    }

    private static void prepareSidePreference(Steering steering, PlaneCorrection normal) {
        double response = 2;
        var fixture = new Fixture(false, -normal.signedDistance() / response);
        var base = fixture.request(fixture.initial(), normal.epoch(), 256);
        var previous = base.composition();
        var composition = new ExtendedComposition(previous.axes(), null, normal, previous.drive(),
            OptionalDouble.empty(), null, null, null, null,
            new CompositionSettings(OptionalDouble.of(response), OptionalDouble.empty()));
        var existing = base.limits();
        var limits = new Limits(3, existing.maximumKeyBytes(), existing.maximumWireBytes(),
            existing.maximumConversionBytes(), existing.maximumScratchBytes(), existing.work());
        var physical = new Request(base.world(), base.body(), base.execution(),
            base.configuration(), base.observed(), base.duration(), base.steering(), limits,
            base.physical(), base.model(), composition);
        try (var phase = ready(steering.preparePhase(physical, fixture))) {
            require(phase.execution().report().authority() == Authority.FREE
                    && fixture.validations == 1,
                "right correction composes with longitudinal motion before taking authority");
        }
        fixture.collision = true;
        var blocked = steering.preparePhase(physical, fixture);
        require(blocked.diagnostics().status() == Status.COLLISION && blocked.phase().isEmpty(),
            "the host can refuse the obstructed side after checking its swept body");
    }

    private static void sectionBinding(Steering steering) {
        var revision = new Revision(51, 1);
        var expected = new SideSteering.GuideEpoch(EPOCH, revision);
        var frame =
            new Frame(new Vec3(10, 0, 0), new Vec3(1, 0, 0), UP, ZERO, ZERO, EPOCH, revision);
        var lane = new SectionSteering.Lane(new SideSteering.Guide(frame, -1, 1), 4);
        var at = new SectionSteering.Request(expected, new Vec3(10.5, 0, .5), 1);
        var limits = new SteeringTargets.FixedLimits(4096, 1);
        var followed = SectionSteering.follow(lane, at, limits);
        var centered = SectionSteering.center(lane, at, limits);
        var follow = followed.target().orElseThrow(() -> new AssertionError(followed));
        var center = centered.target().orElseThrow(() -> new AssertionError(centered));
        var normal = center.normal().orElseThrow();
        require(follow.target().position().equals(new Vec3(11.5, 0, .5)) &&
                    follow.normal().isEmpty() && center.target().equals(follow.target()) &&
                    normal.normal().z() == -1 && normal.signedDistance() == 0 &&
                    normal.epoch().equals(EPOCH) && followed.work() == 1 && centered.work() == 1 &&
                    followed.wireBytes() == 520 && followed.wireBytes() == centered.wireBytes(),
                "lane aim preserves lateral offset and centering adds the native center plane");
        var end = SectionSteering.follow(
            lane, new SectionSteering.Request(expected, new Vec3(13.75, 0, .5), 4), limits);
        require(end.target().orElseThrow().target().position().equals(new Vec3(14, 0, .5)),
            "lane aim clamps at the end of the section");

        var corner = new Vec3(2, 2, 1);
        var bounds = new Bounds(new Vec3(-1, -1, -1), new Vec3(4, 3, 2));
        var first = new SectionSteering.Corridor(bounds, corner, EPOCH, revision);
        var start = new SectionSteering.Request(expected, ZERO, 1.5);
        var approach = SectionSteering.follow(first, start, limits);
        var approaching = approach.target().orElseThrow();
        require(approaching.target().position().equals(new Vec3(1, 1, .5)) &&
                    approaching.normal().isEmpty(),
                "corridor aim respects look-ahead toward the overlap");
        var newRevision = new Revision(51, 2);
        var nextTarget = new Vec3(3, 2, 1);
        var second = new SectionSteering.Corridor(
            new Bounds(new Vec3(1, 1, 0), new Vec3(6, 4, 3)), nextTarget, EPOCH, newRevision);
        var next = new SideSteering.GuideEpoch(EPOCH, newRevision);
        var handoff = new SectionSteering.Request(next, corner, 1.5);
        var continued = SectionSteering.follow(second, handoff, limits);
        var stale = SectionSteering.follow(
            second, new SectionSteering.Request(expected, corner, 1.5), limits);
        require(continued.target().orElseThrow().target().position().equals(nextTarget) &&
                    continued.target().orElseThrow().target().motion().observation().equals(
                        newRevision) &&
                    stale.status() == Status.STALE && stale.target().isEmpty(),
                "handoff from the overlap requires the new section revision");
        var later = new SideSteering.GuideEpoch(new Epoch(FRAME, 1), newRevision);
        var expired =
            SectionSteering.follow(second, new SectionSteering.Request(later, corner, 1.5), limits);
        require(expired.status() == Status.STALE && expired.target().isEmpty(),
                "an expired section is refused");
        var outside =
            SectionSteering.follow(second, new SectionSteering.Request(next, ZERO, 1.5), limits);
        require(outside.status() == Status.INVALID
                && outside.issue() == Steering.Issue.INCOMPATIBLE_AXIS
                && outside.target().isEmpty(),
            "the position must be inside the declared corridor");
        require(continued.wireBytes() == 448 && continued.work() == 1 &&
                    followed.conversionPeakBytes() == 0 && continued.conversionPeakBytes() == 0,
                "fixed section preferences preserve quota accounting");
        fixedGrants(followed, grant -> SectionSteering.follow(lane, at, grant));
        fixedGrants(centered, grant -> SectionSteering.center(lane, at, grant));
        fixedGrants(continued, grant -> SectionSteering.follow(second, handoff, grant));
        var motion = follow.target().motion();
        require(follow.target().position().equals(new Vec3(11.5, 0, .5))
                && motion.observation().equals(revision) && motion.frame().equals(FRAME)
                && motion.sampledAt() == 0 && motion.validUntil() == 0
                && motion.timeModel() == TimeModel.INSTANTANEOUS
                && follow.linearAlgorithm().equals("rgn.arrive"),
            "retained target and strategy are values after the call arena and later requests");

        var physical = new SectionSteering.Corridor(bounds, new Vec3(2, 0, 0), EPOCH, revision);
        var guidance = SectionSteering.follow(
            physical, new SectionSteering.Request(expected, ZERO, 2), limits);
        prepareSectionPreference(steering, guidance.target().orElseThrow());
        System.out.printf(
            "Section Java: laneWork=%d corridorWork=%d laneWireBytes=%d corridorWireBytes=%d%n",
            followed.work(), continued.work(), followed.wireBytes(), continued.wireBytes());
    }

    private static void prepareSectionPreference(
        Steering steering, SectionSteering.Preference preference) {
        var fixture = new Fixture(false);
        var base = fixture.request(fixture.initial(), EPOCH, 256);
        var facing = base.composition().axes().facing();
        var axes = new Composition(preference.target(), null, null, null, facing);
        var composition = new ExtendedComposition(axes, preference.linearAlgorithm(),
            preference.normal().orElse(null), null, OptionalDouble.empty(), null, null, null, null,
            base.composition().settings());
        var settings = new Settings(4, 10, 0, 4, OptionalDouble.empty(), null, null,
            OptionalDouble.empty(), base.steering().facing());
        var physical = new Request(base.world(), base.body(), base.execution(),
            base.configuration(), base.observed(), base.duration(), settings, base.limits(),
            base.physical(), base.model(), composition);
        try (var phase = ready(steering.preparePhase(physical, fixture))) {
            require(phase.execution().report().authority() == Authority.FREE
                    && fixture.validations == 1,
                "corridor preference can prepare a physically checked phase");
        }
        fixture.collision = true;
        var refused = steering.preparePhase(physical, fixture);
        require(refused.diagnostics().status() == Status.COLLISION && refused.phase().isEmpty(),
            "a reference point inside the section does not exempt the body from validation");
        var later = new Input(base.observed().state(), base.configuration(), new Epoch(FRAME, 1),
            base.duration(), settings, base.limits());
        var translation =
            new ExtendedComposition(new Composition(preference.target(), null, null, null, null),
                preference.linearAlgorithm(), null, null, OptionalDouble.empty(), null, null, null,
                null, base.composition().settings());
        var stale = steering.composeExtended(later, translation).preference();
        require(stale.status() == Status.STALE && stale.issue() == Steering.Issue.STALE_TARGET,
            "the decoded target is still bound to its original phase time");
    }

    private static TrafficSteering.Request trafficRequest(
        Revision population, Observation observed) {
        var revision = new Revision(52, 1);
        var frame = new Frame(ZERO, new Vec3(1, 0, 0), UP, ZERO, ZERO, EPOCH, revision);
        return new TrafficSteering.Request(observed, 0, new SideSteering.Guide(frame, -1.5, 1.5),
            new SideSteering.GuideEpoch(EPOCH, revision), population);
    }

    static void overtakeBindings() {
        var limits = new SteeringTargets.FixedLimits(4096, 4);
        var maneuver =
            new TrafficSteering.Overtake(1, SideSteering.Side.LEFT, 1.25, .25, .25, .75, .125);
        var positions = List.of(
            ZERO, new Vec3(.25, 0, -.75), new Vec3(1.125, 0, -.75), new Vec3(1.625, 0, -.75), ZERO);
        var stages = List.of(TrafficSteering.Stage.SHIFT_TO_PASS, TrafficSteering.Stage.PASS,
            TrafficSteering.Stage.PASS, TrafficSteering.Stage.RETURN_TO_LANE);
        long overtakeWire = 0;
        for (int index = 0; index < positions.size(); ++index) {
            var population = new Revision(53, index + 1);
            var self = flockActor(1, positions.get(index), ZERO, true);
            var peer =
                flockActor(2, new Vec3(1, 0, 0), new Vec3(index == 4 ? 1.125 : .25, 0, 0), true);
            try (var snapshot = steeringSnapshot(steeringSnapshotDescription(population),
                                                 List.of(self, peer), 2)) {
                var request = trafficRequest(population, self.observation());
                var result = TrafficSteering.overtake(snapshot, request, maneuver, limits);
                if (index == 4) {
                    require(result.status() == Status.READY && result.preference().isEmpty()
                            && result.work() == 2,
                        "a marginal speed advantage leaves overtake guidance absent");
                    continue;
                }
                var preference = result.preference().orElseThrow(() -> new AssertionError(result));
                var velocity = ((Velocity) preference.drive().target()).velocity();
                require(result.status() == Status.READY &&
                            preference.stage() == stages.get(index) &&
                            preference.normal().isPresent() &&
                            velocity.x() == (index == 0 ? .25 : 1.25) &&
                            preference.drive().epoch().equals(EPOCH) &&
                            result.work() == (index == 3 ? 2 : 4),
                        "native shift, pass and whole-body return stages survive the binding");
                if (overtakeWire == 0)
                    overtakeWire = result.wireBytes();
                var exact = TrafficSteering.overtake(
                    snapshot, request, maneuver,
                    new SteeringTargets.FixedLimits(overtakeWire, result.work()));
                var shortWire = TrafficSteering.overtake(
                    snapshot, request, maneuver,
                    new SteeringTargets.FixedLimits(overtakeWire - 1, result.work()));
                require(result.equals(exact) && shortWire.status() == Status.MEMORY_LIMIT &&
                            shortWire.work() == 0 && shortWire.preference().isEmpty(),
                        "overtake accepts exactly its projection budget");
                var work = TrafficSteering.overtake(
                    snapshot, request, maneuver, new SteeringTargets.FixedLimits(4096, 1));
                require(work.status() == Status.WORK_LIMIT && work.issue() == Steering.Issue.NONE &&
                            work.work() == 1 && work.preference().isEmpty(),
                        "overtake never grows the work grant");
            }
        }
        System.out.printf("Overtake Java: wireBytes=%d%n", overtakeWire);
    }

    static void mergeBindings() {
        var limits = new SteeringTargets.FixedLimits(4096, 4);
        var opening = new TrafficSteering.Merge(1, 2, 1, 1.5, .125, 1);
        long mergeWire = 0;
        for (int index = 0; index < 4; ++index) {
            var population = new Revision(54, index + 1);
            var self =
                flockActor(1, new Vec3(0, 0, .5), new Vec3(index == 0 ? .25 : .75, 0, 0), true);
            var front = flockActor(2, new Vec3(index >= 2 ? 1.375 : 2, 0, 0),
                new Vec3(index >= 2 ? .125 : .5, 0, 0), true);
            var rear = flockActor(3, new Vec3(index >= 2 ? -1.375 : -2, 0, 0),
                new Vec3(index >= 2 ? 1.75 : 1, 0, 0), index != 3);
            try (var snapshot = steeringSnapshot(steeringSnapshotDescription(population),
                                                 List.of(self, front, rear), 2)) {
                var request = trafficRequest(population, self.observation());
                var result = TrafficSteering.merge(snapshot, request, opening, limits);
                mergeWire = result.wireBytes();
                mergeRefusals(snapshot, request, opening, limits);
                if (index == 3) {
                    require(result.status() == Status.MISSING_DATA &&
                                result.preference().isEmpty() &&
                                result.issue() == Steering.Issue.MISSING_TARGET_MOTION,
                            "the rear velocity is required even if the front is known");
                    continue;
                }
                if (index == 2) {
                    require(result.status() == Status.READY && result.preference().isEmpty(),
                        "closing opening yields no maneuver");
                    continue;
                }
                var preference = result.preference().orElseThrow(() -> new AssertionError(result));
                require(preference.stage()
                            == (index == 0 ? TrafficSteering.Stage.MATCH_FLOW
                                           : TrafficSteering.Stage.JOIN_FLOW)
                        && preference.normal().isPresent() == (index != 0)
                        && ((Velocity) preference.drive().target()).velocity().x() == .75
                        && result.work() == 3,
                    "merge matches the opening speed before joining the lane");
                var work = TrafficSteering.merge(
                    snapshot, request, opening, new SteeringTargets.FixedLimits(4096, 2));
                var wire = TrafficSteering.merge(snapshot, request, opening,
                    new SteeringTargets.FixedLimits(result.wireBytes() - 1, 4));
                var exact = TrafficSteering.merge(
                    snapshot, request, opening,
                    new SteeringTargets.FixedLimits(result.wireBytes(), result.work()));
                require(result.equals(exact) && work.status() == Status.WORK_LIMIT &&
                            work.work() == 2 && work.preference().isEmpty() &&
                            wire.status() == Status.MEMORY_LIMIT && wire.work() == 0 &&
                            wire.preference().isEmpty(),
                        "merge respects the exact work and wire budgets");
            }
        }
        System.out.printf("Merge Java: wireBytes=%d%n", mergeWire);
    }

    private static void mergeRefusals(AvoidanceSnapshot snapshot, TrafficSteering.Request request,
                                      TrafficSteering.Merge opening,
                                      SteeringTargets.FixedLimits limits) {
        var observation = request.observed();
        var population = request.population();
        var guide = request.guide();
        var expected = request.expected();
        var pastPopulation = new TrafficSteering.Request(
            observation, request.selfIndex(), guide, expected,
            new Revision(population.identity(), population.revision() + 1));
        var moved =
            new Observation(observation.body(), observation.source(), observation.version() + 1,
                            observation.time(), observation.state(), observation.owner());
        var pastBody =
            new TrafficSteering.Request(moved, request.selfIndex(), guide, expected, population);
        var later = new SideSteering.GuideEpoch(new Epoch(FRAME, .5), expected.guide());
        var pastGuide =
            new TrafficSteering.Request(observation, request.selfIndex(), guide, later, population);
        for (var stale : List.of(pastPopulation, pastBody, pastGuide)) {
            var rejected = TrafficSteering.merge(snapshot, stale, opening, limits);
            require(rejected.status() == Status.STALE && rejected.preference().isEmpty(),
                    "merge requires the exact population, observation and guide time");
        }
        for (int rear : new int[] {opening.front(), 99}) {
            var invalid = TrafficSteering.merge(
                snapshot, request,
                new TrafficSteering.Merge(opening.front(), rear, opening.minimumGap(),
                                          opening.maximumSpeed(), opening.speedTolerance(),
                                          opening.horizon()),
                limits);
            require(invalid.status() == Status.INVALID && invalid.preference().isEmpty(),
                    "merge requires two distinct valid ends of the opening");
        }
    }

    static void trafficAdmissions(Steering steering) {
        trafficAdmission(steering, false);
        trafficAdmission(steering, true);
    }

    private static void trafficAdmission(Steering steering, boolean blocked) {
        var fixture = new Fixture(false);
        var observed = fixture.initial();
        var population = new Revision(55, blocked ? 2 : 1);
        var outsider = blocked ? new Vec3(.5, 0, 0) : new Vec3(0, 0, -8);
        var actors = List.of(formationActor(observed),
            flockActor(2, new Vec3(8, 0, 0), VELOCITY, true),
            flockActor(3, new Vec3(-8, 0, 0), VELOCITY, true), flockActor(4, outsider, ZERO, true));
        var metadata = steeringSnapshotDescription(population);
        try (var snapshot = steeringSnapshot(metadata, actors, 2)) {
            var suggestion = TrafficSteering.merge(snapshot, trafficRequest(population, observed),
                new TrafficSteering.Merge(1, 2, 1, 2, .125, 2),
                new SteeringTargets.FixedLimits(4096, 3));
            var preference =
                suggestion.preference().orElseThrow(() -> new AssertionError(suggestion));
            require(preference.stage() == TrafficSteering.Stage.MATCH_FLOW
                    && ((Velocity) preference.drive().target()).velocity().equals(VELOCITY),
                "independent actor leaves the longitudinal opening preference unchanged");
            var base = fixture.request(observed, EPOCH, 256, 4096);
            var previous = base.composition();
            var composition = new ExtendedComposition(previous.axes(), null,
                preference.normal().orElse(null), preference.drive(), OptionalDouble.empty(), null,
                null, null, null, previous.settings());
            var physical = new Request(base.world(), base.body(), base.execution(),
                base.configuration(), observed, base.duration(), base.steering(), base.limits(),
                base.physical(), base.model(), composition);
            try (var phase = ready(steering.preparePhase(physical, fixture))) {
                var bounds = new Bounds(fixture.start.position(), fixture.terminal.position());
                var trace = new AvoidanceTrace.Trace(observed, FRAME, fixture.terminal, 0,
                    base.duration(), 0,
                    (begin, end, work) -> new SeparationProof.BoundsResult(Status.READY, bounds, 1));
                var stamp = new SeparationProof.ProofEpoch(WORLD, population, FRAME);
                var limits = new SeparationProof.ProofLimits(8192, 8192, 1, 3, 10);
                var proof = AvoidanceTrace.verify(snapshot, stamp, trace, limits);
                require(proof.status() == (blocked ? Status.UNSUPPORTED : Status.READY)
                        && phase.execution().report().authority() == Authority.FREE,
                    "full population proof refuses an independent body on the chosen merge trajectory "
                        + proof);
                if (!blocked) {
                    var narrow = new AvoidanceSnapshot.Metadata(
                        WORLD, population, FRAME,
                        new Bounds(new Vec3(-2, -2, -2), new Vec3(2, 2, 2)), 0, 0);
                    try (var narrowSnapshot = steeringSnapshot(narrow, actors, 2)) {
                        require(
                            AvoidanceTrace.verify(narrowSnapshot, stamp, trace, limits).status() ==
                                Status.UNSUPPORTED,
                            "admission still requires coverage of the whole avoidance query");
                    }
                }
            }
            fixture.collision = true;
            var collision = steering.preparePhase(physical, fixture);
            require(collision.diagnostics().status() == Status.COLLISION &&
                        collision.phase().isEmpty(),
                    "traffic preference still requires a continuous body check");
        }
    }

    static void runFields(Steering steering) {
        fieldBinding();
        fieldPhysical(steering, true);
        fieldPhysical(steering, false);
    }

    private static <T> void
    fixedGrants(SteeringTargets.Outcome<T> expected,
                Function<SteeringTargets.FixedLimits, SteeringTargets.Outcome<T>> evaluate) {
        long bytes = expected.wireBytes(), work = expected.work();
        require(expected.status() == Status.READY &&
                    evaluate.apply(new SteeringTargets.FixedLimits(bytes, work)).equals(expected),
                "exact wire and work preserve the fixed preference");
        var shortWork = evaluate.apply(new SteeringTargets.FixedLimits(bytes, work - 1));
        require(shortWork.status() == Status.WORK_LIMIT && shortWork.work() == work - 1 &&
                    shortWork.target().isEmpty(),
                "one missing credit publishes no preference");
        var shortWire = evaluate.apply(new SteeringTargets.FixedLimits(bytes - 1, work));
        require(shortWire.status() == Status.MEMORY_LIMIT && shortWire.work() == 0 &&
                    shortWire.target().isEmpty(),
                "one missing wire byte precedes native work");
    }

    private static void fieldBinding() {
        var fixture = new Fixture(true);
        var body = fixture.initial();
        var guide = new SideSteering.GuideEpoch(EPOCH, new Revision(56, 1));
        var current = new FieldSteering.Observed(body, guide);
        var vector = new FieldSteering.VectorSample(current, Optional.of(new Vec3(1, 1, 2)));
        var slope = new FieldSteering.SurfaceSample(current, 1, new Vec3(0, 1, 1));
        var limits = new SteeringTargets.FixedLimits(8192, 3);
        var spatial = FieldSteering.vector(vector, current, limits);
        var tangent = FieldSteering.surfaceFlow(vector, slope, current, limits);
        var projected = ((Velocity) tangent.target().orElseThrow().target()).velocity();
        require(spatial.status() == Status.READY && spatial.work() == 1
                && ((Velocity) spatial.target().orElseThrow().target())
                    .velocity()
                    .equals(new Vec3(1, 1, 2))
                && tangent.work() == 2 && projected.x() == 1 && Math.abs(projected.y() + .5) < 1e-12
                && Math.abs(projected.z() - .5) < 1e-12,
            "native field and tangent preferences survive transport");
        var zero = FieldSteering.vector(
            new FieldSteering.VectorSample(current, Optional.of(ZERO)), current, limits);
        var absent = FieldSteering.vector(
            new FieldSteering.VectorSample(current, Optional.empty()), current, limits);
        var nonfinite = FieldSteering.vector(
            new FieldSteering.VectorSample(current, Optional.of(new Vec3(Double.NaN, 0, 0))),
            current, limits);
        require(zero.status() == Status.READY && zero.target().isPresent()
                && ((Velocity) zero.target().orElseThrow().target()).velocity().equals(ZERO)
                && absent.status() == Status.MISSING_DATA
                && absent.issue() == Steering.Issue.MISSING_FIELD_SAMPLE
                && absent.target().isEmpty(),
            "zero velocity and missing field coverage are distinct");
        require(nonfinite.status() == Status.NUMERIC_RANGE && nonfinite.work() == 1 &&
                    nonfinite.target().isEmpty(), "nonfinite vector cannot publish a preference");
        var moved = new Observation(body.body(), body.source(), body.version() + 1, body.time(),
            body.state(), body.owner());
        var newer = new FieldSteering.Observed(moved, guide);
        var nextField = new FieldSteering.Observed(
            body, new SideSteering.GuideEpoch(EPOCH, new Revision(56, 2)));
        var otherFrame = new FieldSteering.Observed(
            body, new SideSteering.GuideEpoch(new Epoch(new Revision(57, 1), 0), guide.guide()));
        require(FieldSteering.vector(vector, newer, limits).status() == Status.STALE
                && FieldSteering.vector(vector, nextField, limits).status() == Status.STALE
                && FieldSteering.vector(vector, otherFrame, limits).status() == Status.INVALID,
            "exact body, field revision and frame are required");
        var detached = FieldSteering.surfaceFlow(
            vector, new FieldSteering.SurfaceSample(current, 2, UP), current, limits);
        require(detached.status() == Status.INVALID
                && detached.issue() == Steering.Issue.INCOMPATIBLE_AXIS
                && detached.target().isEmpty(), "surface flow requires the observed support");

        var plane = new FieldSteering.SurfaceReference(
            current, Optional.of(new FieldSteering.Plane(ZERO, new Vec3(-1, 1, 0))));
        var following = FieldSteering.surface(plane, current, -.25, limits);
        var terrainSettings = new FieldSteering.TerrainSettings(new Vec3(0, 2, 0), 1, .5);
        var terrain = FieldSteering.terrain(plane, current, terrainSettings, limits);
        var missingPlane = FieldSteering.surface(
            new FieldSteering.SurfaceReference(current, Optional.empty()), current, 0, limits);
        var reversed = FieldSteering.terrain(
            plane, current, new FieldSteering.TerrainSettings(new Vec3(0, -1, 0), 1, .5), limits);
        var retained = following.target().orElseThrow();
        require(retained.signedDistance() == -.25 && retained.epoch().equals(EPOCH)
                && following.work() == 1
                && Math.abs(terrain.target().orElseThrow().signedDistance() - Math.sqrt(.5)) < 1e-12
                && terrain.work() == 1 && missingPlane.status() == Status.MISSING_DATA
                && missingPlane.issue() == Steering.Issue.MISSING_FIELD_SAMPLE
                && missingPlane.target().isEmpty() && reversed.status() == Status.INVALID
                && reversed.target().isEmpty(),
            "signed plane distance differs from axial clearance and both require coverage");
        var model = new Revision(58, 1);
        var climbing =
            new FieldSteering.VectorSample(current, Optional.of(new Vec3(.25, .75, -.125)));
        var wall = new FieldSteering.SurfaceSample(current, 1, new Vec3(2, 0, 0));
        var authorized = new FieldSteering.ClimbSupport(wall, Optional.of(model));
        var climbed = FieldSteering.climb(climbing, authorized, current, model, limits);
        var noPermission = FieldSteering.climb(climbing,
            new FieldSteering.ClimbSupport(wall, Optional.empty()), current, model, limits);
        var staleModel =
            FieldSteering.climb(climbing, authorized, current, new Revision(58, 2), limits);
        require(climbed.status() == Status.READY && climbed.work() == 3
                && ((Velocity) climbed.target().orElseThrow().target())
                    .velocity()
                    .equals(new Vec3(0, .75, -.125))
                && noPermission.status() == Status.INVALID && noPermission.target().isEmpty()
                && staleModel.status() == Status.STALE && staleModel.target().isEmpty()
                && retained.signedDistance() == -.25
                && retained.strategy().equals("rgn.maintain-plane"),
            "climbing requires the exact model authorization and decoded values remain owned");
        fixedGrants(spatial, grant -> FieldSteering.vector(vector, current, grant));
        fixedGrants(tangent, grant -> FieldSteering.surfaceFlow(vector, slope, current, grant));
        fixedGrants(following, grant -> FieldSteering.surface(plane, current, -.25, grant));
        fixedGrants(terrain,
                    grant -> FieldSteering.terrain(plane, current, terrainSettings, grant));
        fixedGrants(climbed,
                    grant -> FieldSteering.climb(climbing, authorized, current, model, grant));
        System.out.printf(
            "Field Java: vector=%d surfaceFlow=%d plane=%d terrain=%d climb=%d wireBytes%n",
            spatial.wireBytes(), tangent.wireBytes(), following.wireBytes(), terrain.wireBytes(),
            climbed.wireBytes());
    }

    private static void fieldPhysical(Steering steering, boolean ground) {
        var fixture = new Fixture(ground);
        var observed = fixture.initial();
        var epoch = new SideSteering.GuideEpoch(EPOCH, new Revision(59, 1));
        var current = new FieldSteering.Observed(observed, epoch);
        var sample = new FieldSteering.VectorSample(current, Optional.of(VELOCITY));
        var limits = new SteeringTargets.FixedLimits(8192, 2);
        var evaluated = ground
            ? FieldSteering.surfaceFlow(
                  sample, new FieldSteering.SurfaceSample(current, 1, UP), current, limits)
            : FieldSteering.vector(sample, current, limits);
        var drive = evaluated.target().orElseThrow(() -> new AssertionError(evaluated));
        var base = fixture.request(observed, EPOCH, 256);
        var previous = base.composition();
        var composition = new ExtendedComposition(previous.axes(), null, null, drive,
            OptionalDouble.empty(), null, null, null, null, previous.settings());
        var physical = new Request(base.world(), base.body(), base.execution(),
            base.configuration(), observed, base.duration(), base.steering(), base.limits(),
            base.physical(), base.model(), composition);
        try (var phase = ready(steering.preparePhase(physical, fixture))) {
            require(phase.execution().report().authority() == Authority.FREE
                    && fixture.validations == 1,
                "field preference reaches the existing Ground or Volume physical preparation");
        }
        fixture.collision = true;
        var blocked = steering.preparePhase(physical, fixture);
        require(blocked.diagnostics().status() == Status.COLLISION && blocked.phase().isEmpty(),
            "field projection does not bypass the host body sweep");
    }

    static void formationPlacements(Steering steering) {
        var fixture = new Fixture(false);
        var self = fixture.initial();
        var peer = new Observation(2, WORLD, 1, 0,
            new State(new Vec3(.5, 0, 0), ZERO, OptionalLong.empty(), 0), Optional.empty());
        var other = new Observation(3, WORLD, 1, 0,
            new State(new Vec3(-2, 0, 0), ZERO, OptionalLong.empty(), 0), Optional.empty());
        var population = new Revision(34, 1);
        var formation = new Revision(35, 1);
        var coverage = new Bounds(new Vec3(-8, -8, -8), new Vec3(8, 8, 8));
        var built = AvoidanceSnapshot.build(
            new AvoidanceSnapshot.Metadata(WORLD, population, FRAME, coverage, 0, 0),
            List.of(formationActor(self), formationActor(peer), formationActor(other)),
            new AvoidanceSnapshot.Separation(1, 2, .5, 0),
            new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0),
            new AvoidanceSnapshot.Limits(4096, 16_384, 3, 2, 4096));
        var targets = steering.targets();
        var empty = new FormationSlot(0, ZERO);
        var touching = new FormationSlot(11, new Vec3(.25, 0, 0));
        var claimed = new FormationSlot(12, new Vec3(1, 0, 0));
        var free = new FormationSlot(13, new Vec3(2, 0, 0));
        var candidates = List.of(touching, claimed, free);
        var assignments =
            new FormationAssignments(formation, population, List.of(empty, empty, claimed));
        var frame = formationFrame(formation);
        var limits = new CollectionLimits(6, 4096, 1024, 1024);
        require(built.status() == Status.READY, "formation neighbor snapshot " + built);
        try (var snapshot = built.snapshot().orElseThrow()) {
            var result = targets.selectFormationSlot(
                snapshot, frame, assignments, 0, self, candidates, 0, limits);
            var placement = result.target().orElseThrow(
                () -> new AssertionError("formation selection " + result));
            require(result.status() == Status.READY && placement.slot() == free.identity() &&
                        placement.observation().position().equals(free.offset()) &&
                        placement.observation().motion().velocity().equals(new Vec3(1, 0, 0)) &&
                        placement.matches(EPOCH, formation, population, self) &&
                        placement.matches(new Epoch(FRAME, -0.0), formation, population, self),
                    "sampled placement stamp and free target");
            var exact = targets.selectFormationSlot(
                snapshot, frame, assignments, 0, self, candidates, 0,
                new CollectionLimits(6, result.wireBytes(), result.conversionPeakBytes(),
                                     result.work()));
            var shortWire = targets.selectFormationSlot(
                snapshot, frame, assignments, 0, self, candidates, 0,
                new CollectionLimits(6, result.wireBytes() - 1, 1024, 1024));
            require(exact.equals(result) && shortWire.status() == Status.MEMORY_LIMIT &&
                        shortWire.work() == 0 && shortWire.target().isEmpty(),
                    "placement charges the combined exact conversion grant");

            var updated = new Observation(self.body(), self.source(), self.version() + 1,
                                          self.time(), self.state(), self.owner());
            var pastBody = targets.selectFormationSlot(snapshot, frame, assignments, 0, updated,
                                                       candidates, 0, limits);
            var outside = targets.selectFormationSlot(
                snapshot, frame, assignments, 0, self,
                List.of(new FormationSlot(14, new Vec3(9, 0, 0))), 0, limits);
            require(pastBody.status() == Status.STALE && pastBody.target().isEmpty() &&
                        outside.status() == Status.MISSING_DATA && outside.target().isEmpty(),
                    "a placement needs the sampled body and full coverage of its candidate");
            var unassigned =
                targets.assignedFormationSlot(snapshot, frame, assignments, 0, self.body(), limits);
            require(unassigned.status() == Status.ABSENT && unassigned.target().isEmpty(),
                    "unassigned table entry has no target");

            var next = new Revision(35, 2);
            var nextFrame = formationFrame(next);
            require(!placement.matches(EPOCH, next, population, self)
                    && targets
                            .selectFormationSlot(
                                snapshot, nextFrame, assignments, 0, self, candidates, 0, limits)
                            .status()
                        == Status.STALE,
                "stale selection cannot overwrite the current formation");
            var contested =
                new FormationAssignments(next, population, List.of(empty, free, claimed));
            var saturated = targets.selectFormationSlot(
                snapshot, nextFrame, contested, 0, self, candidates, 0, limits);
            require(saturated.status() == Status.ABSENT && saturated.target().isEmpty(),
                "contested formation saturates");
            var insufficient = targets.selectFormationSlot(snapshot, frame, assignments, 0, self,
                candidates, 0, new CollectionLimits(6, 4096, 1, 1024));
            require(insufficient.status() == Status.MEMORY_LIMIT
                    && insufficient.conversionPeakBytes() == 0 && insufficient.target().isEmpty(),
                "combined native conversion quota");
            var shortWork =
                targets.selectFormationSlot(snapshot, frame, assignments, 0, self, candidates, 0,
                                            new CollectionLimits(6, 4096, 1024, 6));
            require(shortWork.status() == Status.WORK_LIMIT && shortWork.work() == 6 &&
                        shortWork.target().isEmpty(),
                    "selection spends the remaining shared grant after copying both arrays");
            require(
                targets.selectFormationSlot(snapshot, frame, assignments, 0, self, candidates, 0,
                           new CollectionLimits(5, 4096, 1024, 1024))
                        .wireBytes()
                    == 0,
                "combined Java entry preflight");

            var published =
                new FormationAssignments(next, population, List.of(free, empty, claimed));
            var resolved = targets.assignedFormationSlot(
                snapshot, nextFrame, published, 0, self.body(), limits);
            require(resolved.status() == Status.READY
                    && resolved.target().orElseThrow().position().equals(free.offset()),
                "published assignment resolves the selected offset");
            prepareFormationTarget(steering, fixture, resolved.target().orElseThrow());
        }
    }

    private static void prepareFormationTarget(Steering steering, Fixture fixture, Target target) {
        var request = fixture.request(fixture.initial(), EPOCH, 256, 4096);
        var axes = new Composition(target, null, null, null, request.composition().axes().facing());
        var composition = new ExtendedComposition(axes, "rgn.rendezvous", null, null,
            OptionalDouble.empty(), null, null, null, null,
            new CompositionSettings(OptionalDouble.empty(), OptionalDouble.of(2)));
        var physical = new Request(request.world(), request.body(), request.execution(),
            request.configuration(), request.observed(), request.duration(), request.steering(),
            request.limits(), request.physical(), request.model(), composition);
        fixture.collision = true;
        var refused = steering.preparePhase(physical, fixture);
        require(refused.diagnostics().status() == Status.COLLISION && refused.phase().isEmpty(),
            "formation target cannot bypass physical sweep rejection " + refused.diagnostics());
        fixture.collision = false;
        try (var phase = ready(steering.preparePhase(physical, fixture))) {
            require(fixture.validations == 2
                    && phase.execution().report().authority() == Authority.FREE,
                "resolved formation target uses normal physical preparation and grants no authority yet");
        }
    }

    static void formationCenters(Steering steering) {
        var outsider = formationActor(new Fixture(false).initial());
        var first = new Observation(2, WORLD, 1, 0,
            new State(new Vec3(1, 0, 0), new Vec3(.5, 0, 0), OptionalLong.empty(), 0),
            Optional.empty());
        var second = new Observation(3, WORLD, 1, 0,
            new State(new Vec3(3, 0, 0), new Vec3(1.5, 0, 0), OptionalLong.empty(), 0),
            Optional.empty());
        var formation = new Revision(38, 2);
        var population = new Revision(39, 1);
        var coverage = new Bounds(new Vec3(-8, -8, -8), new Vec3(8, 8, 8));
        var built = AvoidanceSnapshot.build(
            new AvoidanceSnapshot.Metadata(WORLD, population, FRAME, coverage, 0, 0),
            List.of(new AvoidanceSnapshot.Actor(outsider.observation(), outsider.envelope(), false),
                    formationActor(first), formationActor(second)),
            new AvoidanceSnapshot.Separation(1, 2, .5, 0),
            new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0),
            new AvoidanceSnapshot.Limits(4096, 16384, 3, 2, 4096));
        var targets = steering.targets();
        var members = new AbstractList<Integer>() {
            @Override
            public int size() {
                return 2;
            }
            @Override
            public Integer get(int index) {
                throw new AssertionError("Visit the roster through its iterator");
            }
            @Override
            public Iterator<Integer> iterator() {
                return List.of(1, 2).iterator();
            }
        };
        var roster = new FormationRoster(formation, population, members);
        var limits = new CollectionLimits(3, 4096, 16, 5);
        Target target;
        try (var snapshot = built.snapshot().orElseThrow(() -> new AssertionError(built))) {
            var result = targets.formationCenter(snapshot, roster, EPOCH, formation, limits);
            target = result.target().orElseThrow(() -> new AssertionError(result));
            require(result.status() == Status.READY && result.work() == 5
                    && result.conversionPeakBytes() == 16
                    && target.equals(new Target(VELOCITY,
                        new TargetMotion(
                            new Vec3(1, 0, 0), FRAME, formation, 0, 0, TimeModel.INSTANTANEOUS))),
                "sampled center and mean velocity use only declared members");
            require(
                result.equals(
                    targets.formationCenter(snapshot, roster, EPOCH, formation,
                                            new CollectionLimits(2, result.wireBytes(), 16, 5))) &&
                    targets.formationCenter(snapshot, roster, EPOCH, formation,
                                            new CollectionLimits(2, result.wireBytes() - 1, 16, 5))
                            .status() == Status.MEMORY_LIMIT,
                "center accepts exactly its projection budget");
            var empty = targets.formationCenter(snapshot,
                new FormationRoster(formation, population, List.of()), EPOCH, formation, limits);
            require(empty.status() == Status.ABSENT && empty.target().isEmpty(),
                "empty roster has no target");
            for (var indices : List.of(List.of(-1), List.of(3), List.of(2, 1), List.of(1, 1))) {
                var invalid = targets.formationCenter(snapshot,
                    new FormationRoster(formation, population, indices), EPOCH, formation, limits);
                require(invalid.status() == Status.INVALID && invalid.target().isEmpty(),
                    "invalid roster " + indices);
            }
            var unknown = targets.formationCenter(snapshot,
                new FormationRoster(formation, population, List.of(0, 1)), EPOCH, formation,
                limits);
            require(unknown.status() == Status.MISSING_DATA
                    && unknown.issue() == Steering.Issue.MISSING_TARGET_MOTION
                    && unknown.target().isEmpty(),
                "a member without known velocity prevents a kinematic center");
            var stale =
                targets.formationCenter(snapshot, roster, EPOCH, new Revision(38, 3), limits);
            require(stale.status() == Status.STALE && stale.target().isEmpty(),
                "formation revisions bind the center");
            var limited = targets.formationCenter(
                snapshot, roster, EPOCH, formation, new CollectionLimits(3, 4096, 15, 5));
            require(limited.status() == Status.MEMORY_LIMIT && limited.target().isEmpty()
                    && limited.conversionPeakBytes() == 0,
                "center respects conversion quota");
            var shortWork = targets.formationCenter(
                snapshot, roster, EPOCH, formation, new CollectionLimits(3, 4096, 16, 4));
            require(shortWork.status() == Status.WORK_LIMIT && shortWork.work() == 4
                    && shortWork.target().isEmpty(),
                "center spends the remaining shared work grant");
        }
        prepareFormationTarget(steering, new Fixture(true), target);
        prepareFormationTarget(steering, new Fixture(false), target);
    }

    private static FormationFrame formationFrame(Revision formation) {
        var forward = new Vec3(1, 0, 0);
        return new FormationFrame(
            new Steering.Frame(ZERO, forward, UP, forward, ZERO, EPOCH, formation), EPOCH,
            formation);
    }

    static void formationMembers(Steering steering) {
        var targets = steering.targets();
        var formation = new Revision(36, 1);
        var frame = formationFrame(formation);
        var slot = new FormationSlot(5, VELOCITY);
        long expectedWireBytes = 0;
        for (int count : new int[] {1, 3, 16, 128}) {
            int selected = count - 1;
            var population = new Revision(37, count);
            var actors = new ArrayList<AvoidanceSnapshot.Actor>(count);
            for (int index = 0; index < count; ++index) {
                var state = new State(new Vec3(index, 0, 0), ZERO, OptionalLong.empty(), 0);
                actors.add(formationActor(
                    new Observation(index + 1, WORLD, 1, 0, state, Optional.empty())));
            }
            var area = new Bounds(new Vec3(-2, -2, -2), new Vec3(count + 2, 2, 2));
            var built = AvoidanceSnapshot.build(
                new AvoidanceSnapshot.Metadata(WORLD, population, FRAME, area, 0, 0), actors,
                new AvoidanceSnapshot.Separation(1, 2, .5, 0),
                new AvoidanceSnapshot.Projection(new Vec3(1, 0, 0), 0, 0, 0),
                new AvoidanceSnapshot.Limits(65536, 1 << 18, count, 4, 1 << 18));
            var reads = new AtomicInteger();
            var entries = new AbstractList<FormationSlot>() {
                @Override
                public int size() {
                    return count;
                }

                @Override
                public FormationSlot get(int index) {
                    require(index == selected, "lookup reads only its indexed entry");
                    reads.incrementAndGet();
                    return slot;
                }
            };
            var table = new FormationAssignments(formation, population, entries);
            var assignment = new FormationMemberAssignment(formation, population, count, slot);
            var limits = new CollectionLimits(count, 4096, 32, 4);
            try (var snapshot = built.snapshot().orElseThrow(() -> new AssertionError(built))) {
                var fromTable =
                    targets.assignedFormationSlot(snapshot, frame, table, selected, count, limits);
                var direct = targets.assignedFormationMember(
                    snapshot, frame, assignment, selected, count, limits);
                require(fromTable.equals(direct) && direct.status() == Status.READY &&
                            reads.get() == 1 && direct.work() == 4 &&
                            direct.conversionPeakBytes() == 32 &&
                            direct.target().orElseThrow().position().equals(VELOCITY),
                        "scalar and table results share a bounded conversion " + direct);
                if (expectedWireBytes == 0) {
                    expectedWireBytes = direct.wireBytes();
                }
                require(
                    direct.wireBytes() == expectedWireBytes, "wire size independent of the roster");
                var empty = new FormationMemberAssignment(
                    formation, population, count, new FormationSlot(0, ZERO));
                var absent = targets.assignedFormationMember(
                    snapshot, frame, empty, selected, count, limits);
                require(absent.status() == Status.ABSENT && absent.target().isEmpty(),
                    "unassigned body stays absent");
                var mismatched =
                    new FormationMemberAssignment(formation, population, count + 1, slot);
                var invalid = targets.assignedFormationMember(snapshot, frame, mismatched, selected,
                    count, new CollectionLimits(count + 1, 4096, 32, 4));
                require(invalid.status() == Status.INVALID && invalid.conversionPeakBytes() == 0,
                    "snapshot size mismatch refuses before conversion");
                var limited = targets.assignedFormationMember(snapshot, frame, assignment, selected,
                    count, new CollectionLimits(count, 4096, 31, 4));
                require(limited.status() == Status.MEMORY_LIMIT
                        && limited.conversionPeakBytes() == 0 && limited.target().isEmpty(),
                    "single entry conversion respects the byte limit");
                var noConversion =
                    targets.assignedFormationSlot(snapshot, frame, table, selected, count,
                                                  new CollectionLimits(count, 4096, 31, 4));
                require(noConversion.status() == Status.MEMORY_LIMIT &&
                            noConversion.target().isEmpty() && reads.get() == 1,
                        "JNI refuses an undersized cap before fetching the indexed element");
                var shortWork = targets.assignedFormationMember(snapshot, frame, assignment,
                    selected, count, new CollectionLimits(count, 4096, 32, 3));
                require(shortWork.status() == Status.WORK_LIMIT && shortWork.target().isEmpty(),
                    "native resolution spends the balance of the same work grant");
                var future = new FormationMemberAssignment(
                    new Revision(formation.identity(), formation.revision() + 1), population, count,
                    slot);
                var pastAssignment = targets.assignedFormationMember(snapshot, frame, future,
                                                                     selected, count, limits);
                var wrongBody = targets.assignedFormationMember(snapshot, frame, assignment,
                                                                selected, count + 1, limits);
                require(
                    pastAssignment.status() == Status.STALE && pastAssignment.target().isEmpty() &&
                        wrongBody.status() == Status.STALE && wrongBody.target().isEmpty(),
                    "indexed and scalar lookups require the observed body and assignment revision");
            }
        }
        System.out.printf(
            "Formation lookup: sizes 1/3/16/128, work=4 wireBytes=%d conversionBytes=32%n",
            expectedWireBytes);
    }

    private static void course(Steering steering, boolean ground) {
        course(steering, ground, false);
    }

    private static Request selected(Request request, boolean ground) {
        var composition = request.composition();
        var unused = new ExtendedComposition(composition.axes(), "test.unselected", null, null,
            OptionalDouble.empty(), null, null, null, null, composition.settings());
        var supported =
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.of(0));
        return request.withSelection(Steering.selection(1)
                .when(supported, ground ? composition : unused)
                .otherwise(ground ? unused : composition));
    }

    private static void course(Steering steering, boolean ground, boolean conditional) {
        var fixture = new Fixture(ground);
        fixture.checkBorrowThread = true;
        var initial = fixture.initial();
        var request = fixture.request(initial, EPOCH, 256, conditional ? 512 : 0);
        var prepared =
            steering.preparePhase(conditional ? selected(request, ground) : request, fixture);
        require(prepared.diagnostics().branch().equals(
                    conditional ? OptionalLong.of(ground ? 0 : 1) : OptionalLong.empty()),
            "reported physical branch");
        try (var phase = ready(prepared)) {
            try {
                fixture.borrow.sample(1);
                throw new AssertionError("escaped trajectory borrow accepted");
            } catch (IllegalStateException expected) {
                require(expected.getMessage().contains("borrow"), "explicit borrow expiry");
            }
            try {
                fixture.borrow.bounds(0, 1);
                throw new AssertionError("escaped trajectory bounds accepted");
            } catch (IllegalStateException expected) {
                require(expected.getMessage().contains("borrow"), "bounds borrow expiry");
            }
            var execution = phase.execution();
            var current = begin(execution, initial);
            for (var next : List.of(fixture.middle, fixture.terminal)) {
                var command = execution.propose(current, 1).command().orElseThrow();
                var sample = execution.samplePending(command.sequence(), WORLD, 32);
                require(command.kind() == CommandKind.ADVANCE && sample.status() == Status.READY
                        && sample.references().orElseThrow().end().hostState() == next.hostState(),
                    "retained trace");
                current = new Observation(1, WORLD, current.version() + 1, command.end(), next,
                    command.finalAdvance() ? Optional.empty() : Optional.of(GRANT));
                applied(execution, command, current);
            }
            var report = execution.report();
            require(report.phase() == Phase.COMPLETED && report.authority() == Authority.FREE
                    && report.arrival().orElseThrow().state().equals(fixture.terminal)
                    && fixture.validations == 1,
                "observed phase completes without reusing the preparation callback");
        }
    }

    private static void refusals(Steering steering) {
        var fixture = new Fixture(true);
        var initial = fixture.initial();
        fixture.collision = true;
        refused(
            steering.preparePhase(fixture.request(initial, EPOCH, 256), fixture), Status.COLLISION);
        fixture.collision = false;
        fixture.coverage = Coverage.ENDPOINTS;
        var partial = steering.preparePhase(fixture.request(initial, EPOCH, 256), fixture);
        require(partial.phase().isEmpty() && partial.diagnostics().status() != Status.READY,
            "partial proof refused");
        fixture.coverage = Coverage.WHOLE_MOVEMENT;
        refused(
            steering.preparePhase(fixture.request(initial, EPOCH, 0), fixture), Status.WORK_LIMIT);
        var otherFrame = new Epoch(new Revision(99, 1), 0);
        refused(steering.preparePhase(fixture.request(initial, otherFrame, 256), fixture),
            Status.INVALID);
        try (var phase =
                 ready(steering.preparePhase(fixture.request(initial, EPOCH, 256), fixture))) {
            require(phase.publishWorld(new Revision(WORLD.identity(), 2), FRAME) == Status.READY,
                "new physical revision published");
            var stale = phase.execution().propose(initial, 1);
            require(stale.command().isEmpty() && stale.report().movement() == Status.STALE
                    && stale.report().authority() == Authority.FREE,
                "stale source issues no effect");
        }
    }

    private static void interrupt(Steering steering) {
        interrupt(steering, false);
    }

    private static void conditionalRefusals(Steering steering) {
        var fixture = new Fixture(true);
        var initial = fixture.initial();
        var noWork =
            steering.preparePhase(selected(fixture.request(initial, EPOCH, 2, 512), true), fixture);
        refused(noWork, Status.WORK_LIMIT);
        require(noWork.diagnostics().branch().orElseThrow() == 0 && noWork.diagnostics().work() == 2
                && fixture.validations == 0,
            "selection and transport share the phase grant " + noWork.diagnostics());
        var noBytes =
            steering.preparePhase(selected(fixture.request(initial, EPOCH, 256), true), fixture);
        refused(noBytes, Status.MEMORY_LIMIT);
        require(noBytes.diagnostics().branch().isEmpty() && fixture.validations == 0,
            "no conversion before quota");
        fixture.collision = true;
        var collision = steering.preparePhase(
            selected(fixture.request(initial, EPOCH, 256, 512), true), fixture);
        refused(collision, Status.COLLISION);
        require(collision.diagnostics().branch().orElseThrow() == 0 && fixture.validations == 1,
            "obstacle refuses the chosen phase without fallback");
    }

    private static void interrupt(Steering steering, boolean conditional) {
        var fixture = new Fixture(false);
        var initial = fixture.initial();
        var request = fixture.request(initial, EPOCH, 256, conditional ? 512 : 0);
        try (var phase = ready(steering.preparePhase(
                 conditional ? selected(request, false) : request, fixture))) {
            var execution = phase.execution();
            var current = begin(execution, initial);
            if (conditional) {
                var advance = execution.propose(current, 1).command().orElseThrow();
                require(advance.kind() == CommandKind.ADVANCE, "selected phase starts moving");
                current = new Observation(1, WORLD, current.version() + 1, advance.end(),
                    fixture.middle, Optional.of(GRANT));
                applied(execution, advance, current);
                require(execution.report().authority() == Authority.OWNED,
                    "motion receipt retains authority");
            }
            execution.requestInterruption();
            var command = execution.propose(current, 1).command().orElseThrow();
            require(
                command.kind() == CommandKind.INTERRUPT, "existing authority issues stop command");
            var braking = new ExecutionDriver.Braking(current.state());
            applied(execution, command,
                new Observation(1, WORLD, current.version() + 1,
                    current.time() + braking.duration(), braking.terminal(), Optional.empty()));
            require(execution.report().phase() == Phase.INTERRUPTED
                    && execution.report().authority() == Authority.FREE,
                "stop settles only after its observed receipt");
        }
    }

    private static Observation begin(MovementExecution execution, Observation initial) {
        var command = execution.propose(initial, 1).command().orElseThrow();
        require(command.kind() == CommandKind.BEGIN, "begin under existing execution owner");
        var acquired = new Observation(initial.body(), initial.source(), initial.version() + 1,
            initial.time(), initial.state(), Optional.of(GRANT));
        applied(execution, command, acquired);
        return acquired;
    }

    private static void retained(Steering steering, boolean ground) {
        var fixture = new Fixture(ground);
        var initial = fixture.initial();
        var request = selected(fixture.request(initial, EPOCH, 256, 512), ground);
        var braking = new ExecutionDriver.Braking(fixture.terminal);
        var denied = new SteeringPhase.Boundary(BOUNDARY,
            (permit, input, phase, trajectory,
                available) -> new SteeringPhase.BoundaryProof(Status.REFUSED, 1));
        refused(steering.prepareRetainedPhase(request, fixture, denied), Status.REFUSED);
        var boundary =
            new SteeringPhase.Boundary(BOUNDARY, (permit, input, phase, trajectory, available) -> {
                require(permit.equals(BOUNDARY) && input.observed().equals(initial)
                        && trajectory.sample(phase.duration()).value().orElseThrow().hostState()
                            == fixture.terminal.hostState()
                        && braking.bounds(0, braking.duration()).maximum().x() < 3,
                    "host certifies the observed candidate and its bounded braking");
                return new SteeringPhase.BoundaryProof(Status.READY, 1);
            });
        try (var phase = ready(steering.prepareRetainedPhase(request, fixture, boundary))) {
            var execution = phase.execution();
            var begin = execution.propose(initial, 1).command().orElseThrow();
            require(begin.steeringBoundary().orElseThrow().equals(BOUNDARY),
                "command carries the local permit");
            var current = new Observation(1, WORLD, 2, 0, fixture.start, Optional.of(GRANT));
            var unknown = execution.acknowledge(new Receipt(begin.execution(), begin.sequence(),
                Disposition.UNKNOWN, Issue.NONE, Status.READY, Optional.empty()));
            require(unknown.pendingSequence() == begin.sequence()
                    && unknown.authority() == Authority.UNKNOWN
                    && execution.propose(initial, 1).command().isEmpty(),
                "unknown outcome cannot issue another command");
            var wrong = execution.acknowledge(
                new Receipt(begin.execution(), begin.sequence(), Disposition.APPLIED, Issue.NONE,
                    Status.READY, Optional.of(current), Optional.empty(), Optional.empty(),
                    Optional.empty(), Optional.of(new Revision(BOUNDARY.identity(), 2))));
            require(wrong.pendingSequence() == begin.sequence()
                    && wrong.authority() == Authority.UNKNOWN,
                "wrong permit leaves the effect unresolved");
            applied(execution, begin, current);
            for (var next : List.of(fixture.middle, fixture.terminal)) {
                var command = execution.propose(current, 1).command().orElseThrow();
                require(command.kind() == CommandKind.ADVANCE && !command.finalAdvance()
                        && command.steeringBoundary().orElseThrow().equals(BOUNDARY),
                    "retained phase does not release");
                current = new Observation(
                    1, WORLD, current.version() + 1, command.end(), next, Optional.of(GRANT));
                applied(execution, command, current);
            }
            require(execution.report().authority() == Authority.OWNED
                    && execution.propose(current, 1).command().isEmpty(),
                "confirmed boundary waits under the original authority");
            execution.requestInterruption();
            var stop = execution.propose(current, 1).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT
                    && stop.steeringBoundary().orElseThrow().equals(BOUNDARY),
                "stop settles the same permit");
            applied(execution, stop,
                new Observation(1, WORLD, current.version() + 1,
                    current.time() + braking.duration(), braking.terminal(), Optional.empty()));
            require(execution.report().authority() == Authority.FREE
                    && execution.report().phase() == Phase.INTERRUPTED,
                "receipt releases the retained authority");
        }
    }

    private static void continuation(Steering steering, boolean ground, Status outcome) {
        continuation(steering, ground, outcome, false);
    }

    private static void continuation(
        Steering steering, boolean ground, Status outcome, boolean guarded) {
        continuation(steering, ground, outcome, guarded, false);
    }

    private static void continuation(
        Steering steering, boolean ground, Status outcome, boolean guarded, boolean spring) {
        var fixture = new Fixture(ground);
        var initial = fixture.initial();
        var request = fixture.request(initial, EPOCH, 256, 512);
        if (spring) {
            request = request.withSpring(new SpringSettings(4, 4, 2, OptionalDouble.empty()));
        }
        var support = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty()));
        var atRest = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(0)));
        var quotas = new SteeringGuard.Limits(1, 4, 3);
        var initialUnused =
            new ExtendedComposition(request.composition().axes(), "test.unselected", null, null,
                OptionalDouble.empty(), null, null, null, null, request.composition().settings());
        var opening = guarded ? request.withGuards(SteeringGuard.selection(quotas)
                                        .when(SteeringGuard.all(support, atRest),
                                            ground ? request.composition() : initialUnused)
                                        .otherwise(ground ? initialUnused : request.composition()))
                              : request;
        var boundary = new SteeringPhase.Boundary(BOUNDARY,
            (permit, input, phase, trajectory,
                available) -> new SteeringPhase.BoundaryProof(Status.READY, 1));
        var prepared = steering.prepareRetainedPhase(opening, fixture, boundary);
        if (guarded) {
            require(prepared.diagnostics().branch().orElseThrow() == (ground ? 0 : 1),
                "retained phase selects on its initial observation");
        }
        try (var phase = ready(prepared)) {
            var execution = phase.execution();
            var current = begin(execution, initial);
            for (var state : List.of(fixture.middle, fixture.terminal)) {
                var command = execution.propose(current, 1).command().orElseThrow();
                require(phase.frontier().status() == Status.ABSENT,
                    "pending advance hides the frontier");
                current = new Observation(
                    1, WORLD, current.version() + 1, command.end(), state, Optional.of(GRANT));
                applied(execution, command, current);
            }
            var frontier = phase.frontier().value().orElseThrow();
            require(frontier.observation().equals(current) && frontier.frame().equals(FRAME)
                    && frontier.remainingWork() == 256 - execution.report().work(),
                "observed frontier and remaining grant");
            var atFrontier = current;
            var end = new State(new Vec3(4, 0, 0), VELOCITY, current.state().support(), 104);
            var contact = ground ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT;
            var model = new SampledModel(new SampledMovement(new Revision(24, 2), current.state(),
                List.of(new SampledMovementStep(
                    end, new Bounds(current.state().position(), end.position()))),
                contact, 1, 0, 2048));
            var target = spring ? new Target(current.state().position(),
                                      new TargetMotion(VELOCITY, FRAME, new Revision(27, 1),
                                          current.time(), current.time(), TimeModel.INSTANTANEOUS))
                                : new Target(end.position(), null);
            var composition = new ExtendedComposition(
                new Composition(target, null, null, null, null), spring ? "rgn.spring" : null, null,
                spring ? null
                       : new Drive("rgn.move-velocity", new Epoch(FRAME, current.time()),
                             new Velocity(VELOCITY)),
                OptionalDouble.empty(), null, null, null, null, request.composition().settings());
            var unused = new ExtendedComposition(composition.axes(), "test.unselected", null, null,
                OptionalDouble.empty(), null, null, null, null, composition.settings());
            var supported =
                new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty());
            var selection = Steering.selection(1)
                                .when(supported, ground ? composition : unused)
                                .otherwise(ground ? unused : composition);
            var next = guarded
                ? NextPhase.guarded(1, model,
                      SteeringGuard.selection(quotas)
                          .when(SteeringGuard.all(support, SteeringGuard.not(atRest)),
                              ground ? composition : unused)
                          .otherwise(ground ? unused : composition))
                : new NextPhase(1, model, selection);
            int[] callbacks = {0};
            Host host = new Host() {
                @Override
                public Endpoint resolve(Locomotion input, long available) {
                    ++callbacks[0];
                    require(input.observed().equals(atFrontier)
                            && input.velocity().orElseThrow().equals(VELOCITY)
                            && available < frontier.remainingWork(),
                        "next phase uses the observed state and shared grant");
                    return new Endpoint(
                        Status.READY, end, outcome == Status.WORK_LIMIT ? available : 1);
                }

                @Override
                public Proof validate(
                    Locomotion input, MovementPhase candidate, Trajectory path, long available) {
                    ++callbacks[0];
                    require(path.sample(candidate.duration()).value().orElseThrow().hostState()
                            == end.hostState(),
                        "continuation validates the exact next phase");
                    return new Proof(outcome, WORLD, Coverage.WHOLE_MOVEMENT, 1);
                }
            };
            var nextPermit = new Revision(BOUNDARY.identity(), 2);
            var renewed = !ground && outcome == Status.READY
                ? new SteeringPhase.Boundary(nextPermit,
                      (permit, input, candidate, path, available) -> {
                          require(permit.equals(nextPermit) && input.observed().equals(atFrontier)
                                  && path.sample(candidate.duration())
                                          .value()
                                          .orElseThrow()
                                          .hostState()
                                      == end.hostState(),
                              "new permit binds the next candidate and current observation");
                          return new SteeringPhase.BoundaryProof(Status.READY, 1);
                      })
                : null;
            var stale = new SteeringPhase.Frontier(initial, FRAME, frontier.remainingWork());
            require(phase.continuePhase(stale, next, host).diagnostics().status() == Status.STALE
                    && callbacks[0] == 0,
                "stale frontier refuses before host calls");
            var continued = phase.continuePhase(frontier, next, host, renewed);
            require(continued.diagnostics().status() == outcome
                    && continued.diagnostics().branch().orElseThrow() == (ground ? 0 : 1)
                    && continued.diagnostics().work() > 256 - frontier.remainingWork(),
                continued.toString());
            if (outcome == Status.READY) {
                var transition = continued.proposal().command().orElseThrow();
                require(transition.kind() == CommandKind.TRANSITION && transition.sequence() == 4
                        && transition.execution().equals(GRANT)
                        && transition.steeringBoundary().equals(
                            Optional.ofNullable(renewed).map(SteeringPhase.Boundary::permit)),
                    "one transition under the original owner");
                var unknown = execution.acknowledge(new Receipt(GRANT, transition.sequence(),
                    Disposition.UNKNOWN, Issue.NONE, Status.READY, Optional.empty()));
                require(unknown.pendingSequence() == transition.sequence()
                        && phase.continuePhase(frontier, next, host).diagnostics().status()
                            == Status.ABSENT
                        && callbacks[0] == 2,
                    "unknown transition cannot be replayed or prepared again");
                current = new Observation(1, WORLD, current.version() + 1, current.time(),
                    current.state(), Optional.of(GRANT));
                applied(execution, transition, current);
                var advance = execution.propose(current, 1).command().orElseThrow();
                require(advance.kind() == CommandKind.ADVANCE && advance.finalAdvance() == ground,
                    "next phase releases only without renewed boundary");
                current =
                    new Observation(1, WORLD, current.version() + 1, current.time() + advance.end(),
                        end, ground ? Optional.empty() : Optional.of(GRANT));
                applied(execution, advance, current);
                require(
                    execution.report().movementIndex() == 1, "observed phase index advances once");
                if (ground) {
                    require(execution.report().arrival().orElseThrow().equals(current),
                        "final phase observed at arrival");
                    return;
                }
            } else {
                require(continued.proposal().command().isEmpty()
                        && execution.report().authority() == Authority.OWNED
                        && execution.report().movementIndex() == 0,
                    "refusal preserves original authority and phase");
            }
            execution.requestInterruption();
            var stop = execution.propose(current, 1).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT
                    && stop.steeringBoundary().orElseThrow().equals(
                        renewed == null ? BOUNDARY : nextPermit),
                "stop after renewal or refusal uses the current certified fallback");
            var braking = new ExecutionDriver.Braking(current.state());
            applied(execution, stop,
                new Observation(1, WORLD, current.version() + 1,
                    current.time() + braking.duration(), braking.terminal(), Optional.empty()));
            require(execution.report().phase() == Phase.INTERRUPTED
                    && execution.report().authority() == Authority.FREE,
                "stop settles under the same execution");
        }
    }

    private static void applied(
        MovementExecution execution, Command command, Observation observed) {
        execution.acknowledge(new Receipt(command.execution(), command.sequence(),
            Disposition.APPLIED, Issue.NONE, Status.READY, Optional.of(observed), Optional.empty(),
            Optional.empty(), Optional.empty(), command.steeringBoundary()));
    }

    private static SteeringPhase ready(Preparation prepared) {
        require(prepared.diagnostics().status() == Status.READY
                && prepared.diagnostics().preference().orElseThrow().preference().status()
                    == Status.READY,
            prepared.diagnostics().toString());
        return prepared.phase().orElseThrow();
    }

    private static void refused(Preparation prepared, Status status) {
        require(prepared.diagnostics().status() == status && prepared.phase().isEmpty(),
            prepared.diagnostics().toString());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }
}
