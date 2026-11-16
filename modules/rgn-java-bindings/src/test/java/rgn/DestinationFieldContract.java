// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Velocity;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase.Coverage;
import rgn.motion.steering.SteeringPhase.CubicModel;
import rgn.motion.steering.SteeringPhase.Endpoint;
import rgn.motion.steering.SteeringPhase.Locomotion;
import rgn.motion.steering.SteeringPhase.PhysicalLimits;
import rgn.motion.steering.SteeringPhase.Proof;
import rgn.motion.steering.SteeringPhase.Request;
import rgn.motion.steering.SteeringPhase.Trajectory;
import rgn.motion.steering.SteeringPhase.World;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringTargets.FixedLimits;
import rgn.motion.steering.modes.FieldSteering;
import rgn.motion.steering.modes.FieldSteering.Observed;
import rgn.motion.steering.modes.FieldSteering.VectorSample;
import rgn.motion.steering.modes.SideSteering.GuideEpoch;
import rgn.movement.CubicMovement;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.field.DestinationTable.ReadLimits;
import rgn.navigation.field.DestinationField.Revisions;
import rgn.navigation.field.DestinationField;
import rgn.navigation.ground.GroundHost.Sample;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Public Java consumer of zero-cost physical destination fields. */
public final class DestinationFieldContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revisions REVISIONS =
        new Revisions(new Revision(801, 1), new Revision(802, 1));
    private static final Revision FRAME = new Revision(803, 1);
    private static final ReadLimits READ = new ReadLimits(4096, 1 << 20, 100000);
    private static final long BUILD_WIRE = 4096;

    private DestinationFieldContract() {}

    private static void require(boolean condition, String reason) {
        if (!condition) {
            throw new AssertionError(reason);
        }
    }

    private static final class Host implements GroundHost, VolumeHost {
        int samples, validations, classifications;
        Status validation = Status.READY;
        Status sampling = Status.READY;
        Runnable hook = () -> {};
        Runnable classificationHook = () -> {};
        long classificationWork = 1;

        @Override
        public Sample sample(int polygon, Vec3 point, long available) {
            ++samples;
            if (available == 0)
                return new Sample(Status.WORK_LIMIT, null, 0);
            return new Sample(
                sampling,
                new State(new Vec3(point.x(), .5, point.z()), ZERO, OptionalLong.of(1), 0), 1);
        }

        @Override
        public Classification classify(Bounds bounds, long available) {
            ++classifications;
            classificationHook.run();
            if (available == 0)
                return new Classification(Status.WORK_LIMIT, null, 0);
            var region = bounds.maximum().y() <= 8   ? Region.FREE
                         : bounds.minimum().y() >= 8 ? Region.BLOCKED
                                                     : Region.MIXED;
            return new Classification(Status.READY, region, classificationWork);
        }

        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long available) {
            ++validations;
            hook.run();
            require(body == 42, "field construction uses the reference body");
            if (available == 0)
                return new Validation(Status.WORK_LIMIT, 0);
            if (validation != Status.READY)
                return new Validation(validation, 1);
            return new Validation(phase.terminal().position().x() < phase.initial().position().x()
                                      ? Status.COLLISION
                                      : Status.READY,
                                  1);
        }
    }

    private static CubicMovement zeroCost(CubicMovement move, double distance) {
        return new CubicMovement(move.model(), move.speed(), move.acceleration(), move.range(),
                                 move.maximumDuration(), distance, move.duration(), 0, 0,
                                 move.priority(), move.metric(), move.contact(), move.endpoints());
    }

    private static GroundRequest ground(long work) {
        var base = GroundContract.request(12, 1024, work);
        return new GroundRequest(
            base.world(), base.request(), base.body(), base.mesh(), base.gravity(), base.start(),
            base.goal(), new ArrayList<>(List.of(zeroCost(base.moves().getFirst(), 3))),
            new GroundRequest.Settings(base.settings().strategy(), 3, 1, 1e-6, 1e-6, 1e-6, .125),
            base.limits());
    }

    private static VolumeRequest volume() {
        var base = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var move = base.moves().getFirst();
        return new VolumeRequest(
            base.world(), base.request(), base.body(), base.domain(), base.gravity(), base.start(),
            base.goal(), new ArrayList<>(base.variants()),
            new ArrayList<>(List.of(new VolumeRequest.Move(zeroCost(move.movement(), 9),
                                                           move.maximumControlAcceleration()))),
            base.settings(), base.limits());
    }

    private static DestinationField.Build build(boolean volume, Host host) {
        return volume ? DestinationField.volume(volume(), REVISIONS, host, BUILD_WIRE)
                      : DestinationField.ground(ground(4_000_000), REVISIONS, host, BUILD_WIRE);
    }

    private static Observed observed(State state, long body) {
        return new Observed(
            new Observation(body, new Revision(1, 1), 1, 2, state, Optional.empty()),
            new GuideEpoch(new Epoch(FRAME, 2), REVISIONS.graph()));
    }

    private static Vec3 velocity(Drive drive) {
        require(drive.target() instanceof Velocity, "a typed velocity drive crosses FFM");
        return ((Velocity)drive.target()).velocity();
    }

    private static void route(boolean volume) {
        var host = new Host();
        var built = build(volume, host);
        require(built.status() == Status.READY && built.callbackFailure().isEmpty() &&
                    built.wireBytes() <= BUILD_WIRE,
                "complete physical field built through Java");
        try (var field = built.field().orElseThrow()) {
            var report = field.report();
            require(report.revisions().equals(REVISIONS) && report.states() == (volume ? 6 : 39) &&
                        report.table().residentBytes() > 0 && report.source().residentBytes() > 0 &&
                        report.table().peakBytes() >= report.table().residentBytes(),
                    "separate owners and dated field revisions");
            long state = report.initial();
            int steps = 0;
            // These IDs belong only to the declared source/version/fixtures;
            // no remesh mapping or nearest-state inference is performed.
            long[] expected = volume ? new long[] {3, 4, 1} : new long[] {22, 1};
            int validations = host.validations;
            while (state != report.destination()) {
                var decision = field.lookup(state, REVISIONS.graph(), READ);
                require(decision.status() == Status.READY && decision.work() > 0,
                        "dated original decision found");
                var step = decision.step().orElseThrow();
                require(steps < expected.length && step.target() == expected[steps++],
                        "directed zero-cost decisions match the reference route");
                var from = field.state(state, READ).state().orElseThrow();
                var to = field.state(step.target(), READ).state().orElseThrow();
                double x = to.position().x() - from.position().x(),
                       y = to.position().y() - from.position().y(),
                       z = to.position().z() - from.position().z();
                double length = Math.sqrt(x * x + y * y + z * z);
                for (long body : new long[] {42, 44}) {
                    var current = observed(from, body);
                    var preference = field.follow(state, current, current, .75, READ);
                    require(preference.status() == Status.READY &&
                                preference.issue() == Issue.NONE && preference.work() > 0 &&
                                preference.wireBytes() <= READ.maximumWireBytes(),
                            "independent compatible readers obtain native preferences");
                    var value = velocity(preference.target().orElseThrow());
                    require(length > 0 && Math.abs(value.x() - .75 * x / length) < 1e-10 &&
                                Math.abs(value.y() - .75 * y / length) < 1e-10 &&
                                Math.abs(value.z() - .75 * z / length) < 1e-10,
                            "preference follows original action displacement");
                }
                state = step.target();
            }
            require(steps == expected.length && host.validations == validations,
                    "readers preserve the shared build without validating or actuating a body");
            require(field.lookup(state, REVISIONS.graph(), READ).step().isEmpty(),
                    "root has no outgoing decision");
            var root = observed(field.state(state, READ).state().orElseThrow(), 42);
            require(velocity(field.follow(state, root, root, .75, READ).target().orElseThrow())
                        .equals(ZERO),
                    "root returns zero velocity without claiming arrival");
            System.out.println("PASS Java field " + (volume ? "Volume" : "Ground") + " states=" +
                               report.states() + " table=" + report.table().residentBytes());
        }
    }

    private static void ownership() throws Exception {
        for (boolean volume : new boolean[] {false, true}) {
            var host = new Host();
            var first = build(volume, host).field().orElseThrow();
            var report = first.report();
            try (var shared = first.share()) {
                first.close();
                first.close();
                try {
                    first.lookup(report.initial(), REVISIONS.graph(), READ);
                    throw new AssertionError("closed handle read succeeded");
                } catch (IllegalStateException expected) {
                    require(shared.report().equals(report), "one close preserves shared metadata");
                }
                int validations = host.validations;
                int classifications = host.classifications;
                var current =
                    observed(shared.state(report.initial(), READ).state().orElseThrow(), 42);
                require(shared.follow(report.initial(), current, current, 1, READ).status() ==
                                Status.READY &&
                            host.validations == validations &&
                            host.classifications == classifications,
                        "source survives construction handle");
                var wrongThread = new AtomicReference<Throwable>();
                var thread = new Thread(() -> {
                    try {
                        shared.close();
                    } catch (Throwable error) {
                        wrongThread.set(error);
                    }
                });
                thread.start();
                thread.join();
                require(wrongThread.get() instanceof WrongThreadException,
                        "shared lifetime stays owner-thread");
                var other = new Host();
                other.hook = () -> {
                    var sampled = FieldSteering.vector(
                        new VectorSample(current, Optional.of(new Vec3(1, 0, 0))),
                        current, new FixedLimits(4096, 1));
                    require(sampled.status() == Status.READY && sampled.work() == 1,
                            "pure field resolution remains callable inside a host callback");
                    try {
                        shared.close();
                        throw new AssertionError("close during a native callback succeeded");
                    } catch (IllegalStateException expected) {
                        require(shared.report().equals(report),
                                "reentrant close preserves the shared handle");
                    }
                };
                try (var nested = build(volume, other).field().orElseThrow()) {
                    require(nested.report().states() > 1, "outer build survives refused reentry");
                }
                require(shared.lookup(report.initial(), REVISIONS.graph(), READ).status() ==
                            Status.READY,
                        "reentry and thread refusals preserve the live field");
            } finally {
                first.close();
            }
        }
        System.out.println("PASS Java field shared ownership, callbacks and thread refusal");
    }

    private static void validity() {
        stationaryAction();
        volumeClassification();
        for (boolean volume : new boolean[] {false, true}) {
            var host = new Host();
            try (var field = build(volume, host).field().orElseThrow()) {
                var report = field.report();
                require(field.lookup(report.initial(), new Revision(802, 2), READ).status() ==
                            Status.STALE,
                        "different graph revision refused");
                var absent = field.lookup(-1, REVISIONS.graph(), READ);
                require(absent.status() == Status.NO_PATH && absent.step().isEmpty(),
                        "missing route differs from root");
                var current =
                    observed(field.state(report.initial(), READ).state().orElseThrow(), 42);
                var old = new Observed(new Observation(42, current.body().source(), 2, 2,
                                                       current.body().state(), Optional.empty()),
                                       current.epoch());
                require(field.follow(report.initial(), old, current, 1, READ).status() ==
                            Status.STALE,
                        "location from another observation refused");
                var changed =
                    new Observed(new Observation(42, new Revision(1, 2), 1, 2,
                                                 current.body().state(), Optional.empty()),
                                 current.epoch());
                require(field.follow(report.initial(), changed, changed, 1, READ).status() ==
                            Status.STALE,
                        "new world refuses an old physical field");
                var missing = field.follow(-1, current, current, 1, READ);
                require(missing.status() == Status.MISSING_DATA &&
                            missing.issue() == Issue.MISSING_FIELD_SAMPLE &&
                            missing.target().isEmpty(),
                        "typed missing coverage reaches Java");
                var noWork = new ReadLimits(READ.maximumWireBytes(), READ.scratchBytes(), 0);
                require(field.lookup(report.initial(), REVISIONS.graph(), noWork).status() ==
                                Status.WORK_LIMIT &&
                            field.follow(report.initial(), current, current, 1, noWork).status() ==
                                Status.WORK_LIMIT,
                        "each reader uses its own work grant");
                var noWire = new ReadLimits(0, READ.scratchBytes(), READ.work());
                require(field.lookup(report.initial(), REVISIONS.graph(), noWire).status() ==
                                Status.MEMORY_LIMIT &&
                            field.state(report.initial(), noWire).status() == Status.MEMORY_LIMIT &&
                            field.follow(report.initial(), current, current, 1, noWire).status() ==
                                Status.MEMORY_LIMIT,
                        "readers bound logical input before native work");
                exactReadGrants(field, report.initial(), current);
                require(field.follow(report.initial(), current, current, 1, READ).status() ==
                            Status.READY,
                        "one reader's refusal preserves shared storage");
            }
            host.validation = Status.MISSING_DATA;
            var missing = build(volume, host);
            require(missing.status() == Status.MISSING_DATA && missing.field().isEmpty(),
                    "incomplete source publishes no field");
            host.validation = Status.COLLISION;
            var disconnected = build(volume, host);
            require(disconnected.status() == Status.READY,
                    "complete disconnected graph retains its root");
            try (var field = disconnected.field().orElseThrow()) {
                require(field.lookup(field.report().initial(), REVISIONS.graph(), READ).status() ==
                            Status.NO_PATH,
                        "physical arc refusal remains disconnected");
            }
            var marker = new IllegalStateException("field host query failed");
            host.validation = Status.READY;
            host.hook = () -> { throw marker; };
            var failed = build(volume, host);
            require(failed.status() == Status.CALLBACK_FAILURE && failed.field().isEmpty() &&
                        failed.callbackFailure().orElseThrow() == marker,
                    "callback cause crosses a failed build");
        }
        var host = new Host();
        var noWire = DestinationField.ground(ground(4_000_000), REVISIONS, host, 0);
        require(noWire.status() == Status.MEMORY_LIMIT && noWire.report().isEmpty() &&
                    host.samples == 0 && host.validations == 0,
                "build wire preflight before callbacks");
        var noWork = DestinationField.ground(ground(0), REVISIONS, host, BUILD_WIRE);
        require(noWork.status() == Status.WORK_LIMIT && noWork.report().isEmpty(),
                "known work deficit before conversion");
        var base = ground(4_000_000);
        var probe = DestinationField.ground(base, REVISIONS, host, BUILD_WIRE);
        long work;
        try (var field = probe.field().orElseThrow()) {
            work = field.report().work();
        }
        var exact = DestinationField.ground(ground(work), REVISIONS, host, probe.wireBytes());
        try (var field = exact.field().orElseThrow()) {
            require(field.report().work() == work, "Ground uses the exact cumulative build grant");
        }
        var untouched = new Host();
        var shortWire = DestinationField.ground(base, REVISIONS, untouched, probe.wireBytes() - 1);
        require(shortWire.status() == Status.MEMORY_LIMIT && shortWire.report().isEmpty() &&
                    untouched.samples == 0 && untouched.validations == 0,
                "Ground build rejects one missing wire byte before host calls");
        erasedGroundMoves(base);
        var limits = new GroundRequest.Limits(4_000_000, 1024, 1 << 24, 1 << 22, 1 << 20, 1024,
                                              1 << 22, 1024, 2048, 1, 1 << 20, 1 << 18, 64, 1 << 20,
                                              1 << 20, 1 << 18, 4);
        var bounded = new GroundRequest(base.world(), base.request(), base.body(), base.mesh(),
                                        base.gravity(), base.start(), base.goal(), base.moves(),
                                        base.settings(), limits);
        var refused = DestinationField.ground(bounded, REVISIONS, host, BUILD_WIRE);
        require(refused.status() == Status.MEMORY_LIMIT && refused.field().isEmpty() &&
                    refused.report().orElseThrow().work() > 0,
                "native search quota is transported independently");
        System.out.println("PASS Java field revisions, missing data, failure causes and quotas");
    }

    private static ReadLimits readWire(long bytes) {
        return new ReadLimits(bytes, READ.scratchBytes(), READ.work());
    }

    private static void exactReadGrants(DestinationField field, long id, Observed current) {
        var decision = field.lookup(id, REVISIONS.graph(), READ);
        var state = field.state(id, READ);
        var preference = field.follow(id, current, current, 1, READ);
        require(field.lookup(id, REVISIONS.graph(), readWire(decision.wireBytes())).equals(decision) &&
                    field.state(id, readWire(state.wireBytes())).equals(state) &&
                    field.follow(id, current, current, 1, readWire(preference.wireBytes())).equals(preference),
                "exact wire caps preserve decisions, states and preferences");
        var shortDecision = field.lookup(id, REVISIONS.graph(), readWire(decision.wireBytes() - 1));
        var shortState = field.state(id, readWire(state.wireBytes() - 1));
        var shortPreference = field.follow(id, current, current, 1, readWire(preference.wireBytes() - 1));
        require(shortDecision.status() == Status.MEMORY_LIMIT && shortDecision.step().isEmpty() &&
                    shortDecision.work() == 0 && shortState.status() == Status.MEMORY_LIMIT &&
                    shortState.state().isEmpty() && shortState.work() == 0 &&
                    shortPreference.status() == Status.MEMORY_LIMIT && shortPreference.target().isEmpty() &&
                    shortPreference.work() == 0,
                "read grants one byte short refuse before native work");
    }

    private static void volumeClassification() {
        var request = volume();
        var host = new Host();
        var original = DestinationField.volume(request, REVISIONS, host, BUILD_WIRE);
        long work;
        try (var field = original.field().orElseThrow()) {
            work = field.report().work();
        }
        var missing = new Host();
        var shortWire =
            DestinationField.volume(request, REVISIONS, missing, original.wireBytes() - 1);
        require(shortWire.status() == Status.MEMORY_LIMIT && shortWire.report().isEmpty() &&
                    missing.classifications == 0,
                "Volume refuses one missing wire byte before classification");

        var mutable = volume();
        var mutating = new Host();
        mutating.classificationHook = () -> {
            mutable.variants().clear();
            mutable.moves().clear();
        };
        var exact = DestinationField.volume(mutable, REVISIONS, mutating, original.wireBytes());
        try (var field = exact.field().orElseThrow()) {
            require(field.report().work() == work && field.report().states() == 6 &&
                        mutable.variants().isEmpty() && mutable.moves().isEmpty(),
                    "Classifier cannot alter the captured variants or movements");
        }

        for (long refused : new long[] {-1, Long.MAX_VALUE}) {
            var over = new Host();
            over.classificationWork = refused;
            var limited = DestinationField.volume(request, REVISIONS, over, original.wireBytes());
            require(limited.status() == Status.WORK_LIMIT && limited.field().isEmpty() &&
                        limited.callbackFailure().isEmpty() && over.classifications == 1 &&
                        over.validations == 0,
                    "Malformed or excessive classifier debit stops before physical validation");
        }
        var failing = new Host();
        var cause = new IllegalStateException("Volume classifier failed");
        failing.classificationHook = () -> { throw cause; };
        var result = DestinationField.volume(request, REVISIONS, failing, original.wireBytes());
        require(result.status() == Status.CALLBACK_FAILURE && result.field().isEmpty() &&
                    result.callbackFailure().orElseThrow() == cause && failing.validations == 0,
                "Borrowed classifier preserves the first thrown cause");
    }

    @SuppressWarnings("unchecked")
    private static void erasedGroundMoves(GroundRequest base) {
        var host = new Host();
        List<CubicMovement> malformed = (List<CubicMovement>)(List<?>)List.of(base.start());
        var request = new GroundRequest(base.world(), base.request(), base.body(), base.mesh(),
                                        base.gravity(), base.start(), base.goal(), malformed,
                                        base.settings(), base.limits());
        try {
            DestinationField.ground(request, REVISIONS, host, BUILD_WIRE)
                .field()
                .ifPresent(DestinationField::close);
            throw new AssertionError("Erased Ground movement type was accepted");
        } catch (ClassCastException expected) {
            require(host.samples == 0 && host.validations == 0,
                    "Erased type is rejected before dispatching to the host");
        }
    }

    private static void stationaryAction() {
        var base = volume();
        var goal = new State(base.start().position(), ZERO, base.start().support(),
                             base.start().hostState());
        var request = new VolumeRequest(base.world(), base.request(), base.body(), base.domain(),
                                        base.gravity(), base.start(), goal, base.variants(),
                                        base.moves(), base.settings(), base.limits());
        var versions = new Revisions(new Revision(801, 2), new Revision(802, 2));
        var built = DestinationField.volume(request, versions, new Host(), BUILD_WIRE);
        require(built.status() == Status.READY,
                "same-position different-velocity anchors build a field");
        try (var field = built.field().orElseThrow()) {
            var report = field.report();
            require(report.initial() != report.destination() &&
                        field.lookup(report.initial(), versions.graph(), READ).step().isPresent(),
                    "distinct full-state anchors retain an original action");
            var sampled = observed(field.state(report.initial(), READ).state().orElseThrow(), 42);
            var current = new Observed(
                sampled.body(), new GuideEpoch(sampled.epoch().steering(), versions.graph()));
            var preference = field.follow(report.initial(), current, current, 1, READ);
            require(preference.status() == Status.REFUSED &&
                        preference.issue() == Issue.UNDEFINED_DIRECTION &&
                        preference.target().isEmpty(),
                    "stationary action never becomes a fake zero arrival");
        }
    }

    private static final class CurrentBody implements SteeringPhase.Host {
        int checks;
        final double top;
        final double obstacleX, obstacleY;
        CurrentBody(double top, Vec3 departure) {
            this.top = top;
            obstacleX = departure.x() + .5;
            obstacleY = departure.y() + .75;
        }

        @Override
        public Endpoint resolve(Locomotion input, long available) {
            if (available == 0)
                return new Endpoint(Status.WORK_LIMIT, null, 0);
            var state = input.observed().state();
            var velocity = input.velocity().orElseThrow();
            var p = state.position();
            var end = new Vec3(p.x() + velocity.x() * input.duration(),
                               p.y() + velocity.y() * input.duration(),
                               p.z() + velocity.z() * input.duration());
            return new Endpoint(Status.READY,
                                new State(end, velocity, state.support(), state.hostState()), 1);
        }

        @Override
        public Proof validate(Locomotion input, MovementPhase phase, Trajectory trajectory,
                              long available) {
            ++checks;
            if (available == 0)
                return new Proof(Status.WORK_LIMIT, input.observed().source(),
                                 Coverage.WHOLE_MOVEMENT, 0);
            var queried = trajectory.bounds(0, phase.duration());
            require(queried.status() == Status.READY,
                    "current body can inspect the whole physical sweep");
            var bounds = queried.value().orElseThrow();
            boolean collision = bounds.minimum().x() - .125 <= obstacleX &&
                                bounds.maximum().x() + .125 >= obstacleX &&
                                bounds.maximum().y() + top >= obstacleY;
            return new Proof(collision ? Status.COLLISION : Status.READY, input.observed().source(),
                             Coverage.WHOLE_MOVEMENT, 1);
        }
    }

    private static void physical(Steering steering) {
        for (boolean volume : new boolean[] {false, true}) {
            try (var field = build(volume, new Host()).field().orElseThrow()) {
                var report = field.report();
                var initial = field.state(report.initial(), READ).state().orElseThrow();
                for (long body : new long[] {42, 43}) {
                    var current = observed(initial, body);
                    var drive = field.follow(report.initial(), current, current, .75, READ)
                                    .target()
                                    .orElseThrow();
                    var composition = new ExtendedComposition(
                        new Composition(new Steering.Target(ZERO, null), null, null, null, null),
                        null, null, drive, OptionalDouble.empty(), null, null, null, null,
                        new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
                    var settings = new Steering.Settings(12, 100, 0, 1, OptionalDouble.empty(),
                                                         null, null, OptionalDouble.empty(), null);
                    var model = volume ? volume().moves().getFirst().movement()
                                       : ground(4_000_000).moves().getFirst();
                    var request = new Request(
                        new World(current.body().source(), FRAME, new Vec3(0, -10, 0)), body,
                        new Revision(806, 1), new Revision(805, 1), current.body(), 2, settings,
                        new Steering.Limits(2, 64, 16384, 4096, 0, 100000),
                        new PhysicalLimits(1e-6, 1e-6, 1e-6, .125, 1 << 18, 1 << 18, 1 << 18),
                        new CubicModel(model,
                                       volume ? OptionalDouble.of(100) : OptionalDouble.empty()),
                        composition);
                    var physics = new CurrentBody(body == 42 ? .5 : 1, initial.position());
                    var prepared = steering.preparePhase(request, physics);
                    require(physics.checks == 1, "each body receives its own physical validation");
                    if (body == 42) {
                        require(prepared.diagnostics().status() == Status.READY &&
                                    prepared.phase().isPresent(),
                                "compatible short body is admitted by existing execution");
                        prepared.phase().orElseThrow().close();
                    } else {
                        require(prepared.diagnostics().status() == Status.COLLISION &&
                                    prepared.phase().isEmpty(),
                                "field preference never admits the taller body's collision");
                    }
                }
            }
        }
        System.out.println("PASS Java field preferences through current-body physical admission");
    }

    public static void main(String[] args) throws Exception {
        if (args.length > 1)
            BindingPackageContract.verifyPackage(args);
        var steering = Steering.load(Path.of(args[0]));
        route(false);
        route(true);
        ownership();
        validity();
        physical(steering);
    }
}
