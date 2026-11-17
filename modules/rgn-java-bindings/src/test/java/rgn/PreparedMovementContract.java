// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.movement.MovementDescription;
import rgn.support.QueryContext;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.movement.NativePreparation;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementMetric;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementValidator;
import rgn.movement.MovementWorld;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.MovementPreparation;
import rgn.movement.preparation.PreparedMovement;
import rgn.movement.preparation.PreparationSettings;
import rgn.motion.following.OrientedFollowing;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Revision;
import rgn.support.Status;

/** Public facade over native candidates. Empty point-body world and uniform host dynamics. */
public final class PreparedMovementContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Revision WORLD = new Revision(7, 1);
    private static final long BYTES = 65536, WORK = 1000000;
    private static final PreparedMovement.Checks CHECKS = new PreparedMovement.Checks(1e-7, 1e-7);
    private static final PreparedMovement.Limits LIMITS =
        new PreparedMovement.Limits(BYTES, BYTES, BYTES, BYTES, WORK);
    private static final PreparedMovement.SamplingLimits SAMPLE =
        new PreparedMovement.SamplingLimits(WORK, BYTES, BYTES);
    private static MovementPreparation preparation;
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static State state(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    private static MovementCatalogue catalogue(HostMovementModel host, boolean pose) {
        var description = new MovementDescription(
            10, 20, 10, 10, 1, 0, 0, MovementMetric.SPATIAL, Contact.ENDPOINT_SUPPORT,
            EndpointSupport.FORBIDDEN, OptionalDouble.empty(), pose, Optional.empty());
        MovementCatalogue.Definition definition =
            host == null ? new MovementCatalogue.Declared(new Revision(3, 1), description)
                         : new MovementCatalogue.Hosted(host.info().model(), host);
        var result = MovementCatalogue.create(
            new Revision(4, 1),
            List.of(new MovementCatalogue.Entry(
                "move", definition, new MovementCatalogue.Generation(10, List.of(1.0)))),
            new MovementCatalogue.Limits(1, 64, 1, BYTES, BYTES, WORK, BYTES));
        require(result.report().status() == Status.READY, "catalogue");
        return result.catalogue().orElseThrow();
    }
    private static MovementModel declared(boolean pose) {
        try (var catalogue = catalogue(null, pose)) {
            return catalogue.model("move", new MovementModel.CaptureLimits(BYTES, 64, BYTES))
                .model()
                .orElseThrow();
        }
    }
    private static MovementModel trace() {
        var move = new SampledMovement(
            new Revision(6, 1), state(0),
            List.of(new SampledMovementStep(state(1), new Bounds(ZERO, new Vec3(1, 0, 0)))),
            Contact.ENDPOINT_SUPPORT, 2, 3, BYTES);
        return MovementModel
            .sampled(WORLD, 42, move, new MovementModel.Limits(BYTES, BYTES, WORK, BYTES))
            .model()
            .orElseThrow();
    }
    private static PreparedMovement.Request request(MovementModel model,
                                                    PreparedMovement.Limits limits) {
        return new PreparedMovement.Request(
            model, new MovementModel.Request(state(0), state(1), 42, 1), CHECKS, limits);
    }
    private enum Mode {
        REGULAR,
        LANDING,
        COVERAGE,
        STALE_CHECK,
        MUTATE,
        METADATA_THROW,
        LATE_METADATA_THROW,
        VALIDATE_THROW,
        METADATA_INVALID,
        OVERSPEND,
        SCRATCH,
        IGNORE_SCRATCH,
        IGNORE_SAMPLE
    }
    private static final class World implements MovementWorld {
        private Revision source = WORLD;
        private Mode mode = Mode.REGULAR;
        private final RuntimeException failure = new IllegalStateException("physical host");
        private MovementTrajectory leaked;
        private MemorySegment scratch;
        private int metadataReads, validations, poses;
        private Runnable during, duringPose;
        private boolean posed, poseFails;
        private RuntimeException selectionFailure;
        @Override
        public Metadata metadata() {
            ++metadataReads;
            if (mode == Mode.METADATA_THROW ||
                mode == Mode.LATE_METADATA_THROW && metadataReads == 2)
                throw failure;
            return new Metadata(source,
                                mode == Mode.METADATA_INVALID ? new Vec3(Double.NaN, 0, 0) : ZERO);
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
            ++validations;
            leaked = trajectory;
            require(candidate.body() == 42 && candidate.source().equals(WORLD) &&
                        trajectory.source().equals(WORLD) && trajectory.body() == 42 &&
                        candidate.phase().duration() == 1 && trajectory.duration() == 1,
                    "copied candidate and coherent trajectory");
            var first = trajectory.sample(0);
            var last = trajectory.sample(1);
            var bounds = trajectory.bounds(0, 1);
            require(first.status() == Status.READY && last.status() == Status.READY &&
                        bounds.status() == Status.READY &&
                        Math.abs(first.value().orElseThrow().state().position().x()) < 1e-7 &&
                        Math.abs(last.value().orElseThrow().state().position().x() - 1) < 1e-7 &&
                        bounds.value().orElseThrow().minimum().x() <= 0 &&
                        bounds.value().orElseThrow().maximum().x() >= 1,
                    "native complete states and reference sweep in empty point-body world");
            if (during != null)
                during.run();
            var check = new Check(MovementStatus.READY, MovementRefusal.NONE,
                                  MovementCoverage.WHOLE_MOVEMENT, source);
            switch (mode) {
            case LANDING -> {
                return new Check(MovementStatus.REFUSED, MovementRefusal.LANDING,
                                 MovementCoverage.WHOLE_MOVEMENT, source);
            }
            case COVERAGE -> {
                return new Check(MovementStatus.READY, MovementRefusal.NONE,
                                 MovementCoverage.ENDPOINTS, source);
            }
            case STALE_CHECK -> {
                return new Check(MovementStatus.READY, MovementRefusal.NONE,
                                 MovementCoverage.WHOLE_MOVEMENT, new Revision(7, 2));
            }
            case MUTATE -> source = new Revision(7, 2);
            case VALIDATE_THROW -> throw failure;
            case OVERSPEND -> {
                require(!trajectory.consume(trajectory.remainingWork() + 1),
                        "native credits refused");
                return null;
            }
            case SCRATCH -> {
                scratch = trajectory.allocate(16, 16);
                scratch.set(ValueLayout.JAVA_BYTE, 0, (byte)9);
            }
            case IGNORE_SCRATCH -> {
                try {
                    trajectory.allocate(Long.MAX_VALUE, 16);
                    throw new AssertionError("missing scratch refusal");
                } catch (SearchException expected) {
                    require(expected.status() == Status.MEMORY_LIMIT, "native scratch failure");
                }
                return null;
            }
            case IGNORE_SAMPLE ->
                require(trajectory.sample(2).status() == Status.INVALID, "invalid sample refused");
            default -> {
            }
            }
            return check;
        }
        @Override
        public OrientedFollowing.PoseSampler poseSampler() {
            if (selectionFailure != null)
                throw selectionFailure;
            if (!posed)
                return null;
            return (data, time, available) -> {
                ++poses;
                if (duringPose != null)
                    duringPose.run();
                if (poseFails)
                    throw failure;
                return new OrientedFollowing.PoseSample(Status.READY,
                                                        time == 0 ? data.initial().hostState()
                                                        : time == data.duration()
                                                            ? data.terminal().hostState()
                                                            : 77,
                                                        1);
            };
        }
    }
    private enum Failure { NONE, PREDICT, SAMPLE, BOUNDS }
    private static final class Hosted implements HostMovementModel.Callbacks {
        private Failure fail = Failure.NONE;
        private final RuntimeException failure = new IllegalStateException("movement callback");
        private Runnable during, duringProbe;
        private Failure probeStage = Failure.NONE;
        private QueryContext leaked;
        private MemorySegment modelScratch;
        private MovementWorld.View leakedWorld;
        private boolean observeWorld, usePose, badPose, spendTooMuch, failScratch;
        private Status lastPose = Status.UNSUPPORTED;
        private int worldSamples;
        private boolean probe(Failure stage, QueryContext context) {
            if (probeStage != stage)
                return false;
            leaked = context;
            long before = context.remainingWork();
            require(context.consume(2) && context.remainingWork() == before - 2,
                    "real native context spends exactly once");
            if (duringProbe != null)
                duringProbe.run();
            if (spendTooMuch) {
                require(!context.consume(context.remainingWork() + 1), "model overspend refused");
                return true;
            }
            if (failScratch) {
                try {
                    context.allocate(Long.MAX_VALUE, 16);
                    throw new AssertionError("model scratch accepted");
                } catch (SearchException expected) {
                    require(expected.status() == Status.MEMORY_LIMIT, "model scratch limit");
                }
            } else {
                modelScratch = context.allocate(16, 16);
                modelScratch.set(ValueLayout.JAVA_BYTE, 0, (byte)5);
            }
            return failScratch;
        }
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext available) {
            boolean refused = probe(Failure.PREDICT, available);
            if (fail == Failure.PREDICT)
                throw failure;
            if (refused)
                return null;
            return new HostMovementModel.Result<>(
                Status.READY,
                new HostMovementModel.Program(ZERO, ZERO, 3, 2, Contact.ENDPOINT_SUPPORT, 88));
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double time, QueryContext available) {
            boolean refused = probe(Failure.SAMPLE, available);
            if (during != null)
                during.run();
            if (fail == Failure.SAMPLE)
                throw failure;
            if (refused)
                return null;
            return new HostMovementModel.Result<>(
                Status.READY,
                new MovementModel.Sample(state(candidate.phase().initial().position().x() + time),
                                         ZERO, true));
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sampleInWorld(MovementModel.Candidate candidate, double time, MovementWorld.View world,
                      QueryContext context) {
            ++worldSamples;
            leakedWorld = world;
            if (observeWorld)
                require(world.metadata().equals(new MovementWorld.Metadata(WORLD, ZERO)),
                        "model observes coherent native world");
            var result = sample(candidate, time, context);
            if (usePose && result != null) {
                var pose = world.samplePose(badPose ? Double.NaN : time);
                lastPose = pose.status();
                if (pose.status() == Status.READY) {
                    var sample = result.value();
                    var state = sample.state();
                    return new HostMovementModel.Result<>(
                        result.status(),
                        new MovementModel.Sample(new State(state.position(), state.velocity(),
                                                           state.support(),
                                                           pose.hostState().orElseThrow()),
                                                 sample.acceleration(), sample.hasContact()));
                }
            }
            return result;
        }
        @Override
        public HostMovementModel.Result<Bounds> bounds(MovementModel.Candidate candidate,
                                                       double begin, double end,
                                                       QueryContext available) {
            boolean refused = probe(Failure.BOUNDS, available);
            if (fail == Failure.BOUNDS)
                throw failure;
            if (refused)
                return null;
            return new HostMovementModel.Result<>(
                Status.READY,
                new Bounds(new Vec3(candidate.phase().initial().position().x() + begin, 0, 0),
                           new Vec3(candidate.phase().initial().position().x() + end, 0, 0)));
        }
    }
    private static void modelValues() {
        var callbacks = new Hosted();
        callbacks.observeWorld = callbacks.usePose = true;
        try (var model = HostMovementModel.create(new Revision(5, 1), false, BYTES, callbacks)) {
            var world = new World();
            world.posed = true;
            var result = preparation.prepare(request(model, LIMITS), world);
            require(result.report().status() == Status.READY, "world-aware model preparation");
            try (var prepared = result.prepared().orElseThrow()) {
                var sample = prepared.sample(.5, SAMPLE);
                require(sample.status() == Status.READY &&
                            sample.sample().orElseThrow().state().hostState() == 77 &&
                            callbacks.worldSamples > 0 && callbacks.lastPose == Status.READY,
                        "sampleInWorld replays native pose rather than plain model sample");
            }
            world = new World();
            result = preparation.prepare(request(model, LIMITS), world);
            require(result.report().status() == Status.READY &&
                        callbacks.lastPose == Status.UNSUPPORTED,
                    "absent world pose is explicit decline, model may use its self-contained pose");
            result.prepared().orElseThrow().close();
        }
    }
    private static void modelContracts() {
        var callbacks = new Hosted();
        callbacks.observeWorld = callbacks.usePose = true;
        var world = new World();
        world.posed = true;
        try (var model = HostMovementModel.create(new Revision(5, 1), false, BYTES, callbacks)) {
            var result = preparation.prepare(request(model, LIMITS), world);
            try (var prepared = result.prepared().orElseThrow()) {
                callbacks.badPose = true;
                require(prepared.sample(.5, SAMPLE).status() == Status.INVALID,
                        "ignored invalid pose query cannot publish a ready sample");
                callbacks.badPose = false;
                world.duringPose = () -> world.source = new Revision(7, 2);
                require(prepared.sample(.5, SAMPLE).status() == Status.STALE,
                        "world revision changes during query refuse before publication");
            }
        }
    }
    private static void modelResources() {
        for (var stage : List.of(Failure.PREDICT, Failure.SAMPLE, Failure.BOUNDS)) {
            var callbacks = new Hosted();
            callbacks.probeStage = stage;
            try (var model =
                     HostMovementModel.create(new Revision(5, 1), false, BYTES, callbacks)) {
                var baseline = preparation.prepare(request(model, LIMITS), new World());
                require(baseline.report().status() == Status.READY, "callback scratch " + stage);
                var facts = baseline.report();
                baseline.prepared().orElseThrow().close();
                expired(() -> callbacks.modelScratch.get(ValueLayout.JAVA_BYTE, 0));
                var exact = new PreparedMovement.Limits(
                    BYTES, BYTES, BYTES, facts.statistics().peakBytes(), facts.statistics().work());
                var result = preparation.prepare(request(model, exact), new World());
                require(result.report().status() == Status.READY,
                        "exact model work/scratch " + stage);
                result.prepared().orElseThrow().close();
                callbacks.failScratch = true;
                var memory = preparation.prepare(request(model, LIMITS), new World());
                require(memory.report().status() == Status.MEMORY_LIMIT &&
                            memory.prepared().isEmpty() && memory.cause().isEmpty(),
                        "ignored model allocation failure " + stage + ": " + memory);
                callbacks.failScratch = false;
                callbacks.spendTooMuch = true;
                var work = preparation.prepare(request(model, LIMITS), new World());
                require(work.report().status() == Status.WORK_LIMIT && work.prepared().isEmpty() &&
                            work.cause().isEmpty(),
                        "ignored model overspend " + stage + ": " + work);
                if (stage == Failure.PREDICT) {
                    callbacks.fail = stage;
                    var thrown = preparation.prepare(request(model, LIMITS), new World());
                    require(thrown.report().status() == Status.WORK_LIMIT &&
                                thrown.prepared().isEmpty() &&
                                thrown.cause().orElse(null) == callbacks.failure,
                            "host cause remains attached after refusing the grant: " + thrown);
                }
            }
        }
    }
    private static void modelOwnership() throws Exception {
        var callbacks = new Hosted();
        callbacks.observeWorld = true;
        callbacks.probeStage = Failure.SAMPLE;
        var wrong = new AtomicReference<Throwable>();
        callbacks.duringProbe = () -> {
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    callbacks.leaked.remainingWork();
                } catch (Throwable error) {
                    wrong.set(error);
                }
            });
            try {
                thread.join();
            } catch (InterruptedException error) {
                throw new AssertionError(error);
            }
        };
        try (var model = HostMovementModel.create(new Revision(5, 1), false, BYTES, callbacks)) {
            var result = preparation.prepare(request(model, LIMITS), new World());
            require(result.report().status() == Status.READY && wrong.get() instanceof
                                                                    WrongThreadException,
                    "model context confined without corrupting owner-thread operation");
            expired(callbacks.leaked::remainingWork);
            expired(() -> callbacks.modelScratch.get(ValueLayout.JAVA_BYTE, 0));
            expired(callbacks.leakedWorld::metadata);
            result.prepared().orElseThrow().close();
        }
    }
    private static void expired(Runnable action) {
        try {
            action.run();
            throw new AssertionError("borrow escaped");
        } catch (IllegalStateException expected) {
        }
    }
    private static void refuses(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("expected " + status);
        } catch (PreparedMovement.PreparedException expected) {
            require(expected.status() == status, "candidate owner status");
        } catch (PlanningException expected) {
            require(expected.report().status() == status, "model owner status");
        } catch (SearchException expected) {
            require(expected.status() == status, "active callback reset refused");
        }
    }
    private static void values() {
        try (var model = declared(false)) {
            var world = new World();
            var result = preparation.prepare(request(model, LIMITS), world);
            require(result.report().status() == Status.READY && result.cause().isEmpty(),
                    "native preparation");
            var facts = result.report();
            require(
                facts.detail() == MovementStatus.READY && facts.refusal() == MovementRefusal.NONE &&
                    facts.statistics().work() > 0 && facts.handleBytes() > 0 &&
                    facts.wireBytes() > 0 &&
                    facts.candidate().orElseThrow().source().equals(WORLD) &&
                    facts.candidate().orElseThrow().phase().model().equals(new Revision(3, 1)) &&
                    facts.bodyCheck().orElseThrow().coverage() == MovementCoverage.WHOLE_MOVEMENT,
                "full facts");
            try (var prepared = result.prepared().orElseThrow()) {
                var inspected = prepared.inspect(BYTES);
                require(inspected.statistics().equals(facts.statistics()) &&
                            inspected.candidate().equals(facts.candidate()) &&
                            inspected.bodyCheck().equals(facts.bodyCheck()),
                        "native immutable inspection");
                int validations = world.validations;
                var sampled = prepared.sample(0.5, SAMPLE);
                require(sampled.status() == Status.READY &&
                            sampled.detail() == MovementStatus.READY &&
                            sampled.statistics().work() > 0 &&
                            !sampled.sample().orElseThrow().hasContact() &&
                            sampled.sample().orElseThrow().state().support().isEmpty() &&
                            Math.abs(sampled.sample().orElseThrow().state().position().x() - 0.5) <
                                1e-7 &&
                            world.validations == validations,
                        "native sampling without new body check");
            }
            require(facts.candidate().isPresent(), "copied facts survive close");
            expired(() -> world.leaked.body());
            require(world.metadataReads > 1, "live metadata");
        }
    }
    private static void contracts() {
        try (var model = declared(false)) {
            var selection = new World();
            for (var failure : List.of(
                     selection.failure,
                     new PlanningException(new NavigationPlan.Report(Status.WORK_LIMIT, 0, 0, 0, 0),
                                           selection.failure))) {
                selection.selectionFailure = failure;
                var refused = preparation.prepare(request(model, LIMITS), selection);
                require(
                    refused.report().status() == Status.CALLBACK_FAILURE &&
                        refused.report().detail() == MovementStatus.CALLBACK_FAILURE &&
                        refused.report().statistics().work() == 0 && refused.prepared().isEmpty() &&
                        refused.cause().orElseThrow() == failure && selection.metadataReads == 0,
                    "pose selection failure is not a native quota refusal");
            }
            for (var mode :
                 List.of(Mode.LANDING, Mode.COVERAGE, Mode.STALE_CHECK, Mode.MUTATE,
                         Mode.METADATA_THROW, Mode.LATE_METADATA_THROW, Mode.VALIDATE_THROW,
                         Mode.METADATA_INVALID, Mode.IGNORE_SAMPLE)) {
                var world = new World();
                world.mode = mode;
                var result = preparation.prepare(request(model, LIMITS), world);
                var expected = switch (mode) {
                    case LANDING -> Status.REFUSED;
                    case COVERAGE -> Status.UNSUPPORTED;
                    case STALE_CHECK, MUTATE -> Status.STALE;
                    case METADATA_THROW, LATE_METADATA_THROW, VALIDATE_THROW ->
                        Status.CALLBACK_FAILURE;
                    default -> Status.INVALID;
                };
                require(result.report().status() == expected && result.prepared().isEmpty() &&
                            result.report().candidate().isEmpty(),
                        "refused " + mode + " " + result);
                if (mode == Mode.LANDING)
                    require(result.report().refusal() == MovementRefusal.LANDING &&
                                result.report().bodyCheck().orElseThrow().refusal() ==
                                    MovementRefusal.LANDING,
                            "exact landing refusal");
                if (mode == Mode.COVERAGE)
                    require(result.report().refusal() == MovementRefusal.COVERAGE &&
                                result.report().bodyCheck().orElseThrow().detail() ==
                                    MovementStatus.READY &&
                                result.report().bodyCheck().orElseThrow().coverage() ==
                                    MovementCoverage.ENDPOINTS,
                            "actual check separate from native refusal");
                if (mode == Mode.METADATA_THROW || mode == Mode.LATE_METADATA_THROW ||
                    mode == Mode.VALIDATE_THROW)
                    require(result.cause().orElseThrow() == world.failure, "original host cause");
                if (mode == Mode.METADATA_THROW || mode == Mode.LATE_METADATA_THROW ||
                    mode == Mode.METADATA_INVALID)
                    require(world.validations == 0,
                            "invalid metadata never reaches physical validation");
            }
            var world = new World();
            var result = preparation.prepare(request(model, LIMITS), world);
            try (var prepared = result.prepared().orElseThrow()) {
                world.source = new Revision(7, 2);
                var sample = prepared.sample(0.5, SAMPLE);
                require(sample.status() == Status.STALE &&
                            sample.detail() == MovementStatus.STALE && sample.sample().isEmpty(),
                        "changed world refuses sample");
                require(prepared.inspect(BYTES).candidate().orElseThrow().source().equals(WORLD),
                        "inspection does not rewrite history");
            }
            var invalid = new PreparedMovement.Request(model, request(model, LIMITS).movement(),
                                                       new PreparedMovement.Checks(-1, 0), LIMITS);
            require(preparation.prepare(invalid, new World()).report().detail() ==
                        MovementStatus.INVALID_SETTINGS,
                    "native settings diagnostic");
        }
        for (var failure : List.of(Failure.PREDICT, Failure.SAMPLE, Failure.BOUNDS)) {
            var callbacks = new Hosted();
            callbacks.fail = failure;
            try (var model =
                     HostMovementModel.create(new Revision(5, 1), false, BYTES, callbacks)) {
                var result = preparation.prepare(request(model, LIMITS), new World());
                require(result.prepared().isEmpty() &&
                            result.report().detail() == MovementStatus.CALLBACK_FAILURE &&
                            result.cause().orElseThrow() == callbacks.failure,
                        "model cause " + failure);
            }
        }
        try (var model = declared(true)) {
            var movement = new MovementModel.Request(
                state(0), new State(new Vec3(1, 0, 0), VELOCITY, OptionalLong.empty(), 11), 42, 1);
            var input = new PreparedMovement.Request(model, movement, CHECKS, LIMITS);
            var world = new World();
            require(preparation.prepare(input, world).report().status() == Status.UNSUPPORTED,
                    "pose explicitly absent");
            world.posed = true;
            var result = preparation.prepare(input, world);
            try (var prepared = result.prepared().orElseThrow()) {
                require(prepared.sample(0.5, SAMPLE).sample().orElseThrow().state().hostState() ==
                                77 &&
                            world.poses > 0,
                        "native world pose replay");
                world.poseFails = true;
                var failed = prepared.sample(0.5, SAMPLE);
                require(failed.status() == Status.CALLBACK_FAILURE &&
                            failed.cause().orElseThrow() == world.failure,
                        "pose cause preserved");
                world.poseFails = false;
                require(prepared.sample(0.5, SAMPLE).cause().isEmpty(),
                        "new explicit sample clears old cause");
            }
        }
    }
    private static long minimumCallbackWire(MovementModel model) {
        long low = 0, high = BYTES;
        while (low < high) {
            long cap = (low + high) / 2;
            var limits = new PreparedMovement.Limits(BYTES, BYTES, cap, BYTES, WORK);
            var result = preparation.prepare(request(model, limits), new World());
            if (result.prepared().isPresent()) {
                result.prepared().orElseThrow().close();
                high = cap;
            } else {
                require(result.report().status() == Status.MEMORY_LIMIT,
                        "only callback cap varies");
                low = cap + 1;
            }
        }
        return low;
    }
    private static void resources() {
        try (var model = declared(false)) {
            var world = new World();
            world.mode = Mode.SCRATCH;
            var baseline = preparation.prepare(request(model, LIMITS), world);
            var facts = baseline.report();
            baseline.prepared().orElseThrow().close();
            var expiredScratch = world.scratch;
            expired(() -> expiredScratch.get(ValueLayout.JAVA_BYTE, 0));
            long callback = minimumCallbackWire(model);
            var exact = new PreparedMovement.Limits(facts.handleBytes(), facts.wireBytes(),
                                                    callback, facts.statistics().peakBytes(),
                                                    facts.statistics().work());
            world = new World();
            world.mode = Mode.SCRATCH;
            var result = preparation.prepare(request(model, exact), world);
            require(result.report().status() == Status.READY, "all exact grants");
            try (var prepared = result.prepared().orElseThrow()) {
                var sample = prepared.sample(0.5, SAMPLE);
                var sampleExact = new PreparedMovement.SamplingLimits(
                    sample.statistics().work(), sample.statistics().peakBytes(),
                    sample.wireBytes());
                require(prepared.sample(0.5, sampleExact).status() == Status.READY,
                        "exact sample grants");
                var shortWork = new PreparedMovement.SamplingLimits(sampleExact.work() - 1,
                                                                    sampleExact.scratchBytes(),
                                                                    sampleExact.maximumWireBytes());
                require(prepared.sample(0.5, shortWork).status() == Status.WORK_LIMIT,
                        "sample work cap");
                var shortWire = new PreparedMovement.SamplingLimits(
                    sampleExact.work(), sampleExact.scratchBytes(),
                    sampleExact.maximumWireBytes() - 1);
                var denied = prepared.sample(0.5, shortWire);
                require(denied.status() == Status.MEMORY_LIMIT &&
                            denied.detail() == MovementStatus.UNAVAILABLE &&
                            denied.statistics().work() == 0 && denied.sample().isEmpty(),
                        "wire refusal before native sample");
                long inspect = prepared.inspect(BYTES).wireBytes();
                require(prepared.inspect(inspect).candidate().isPresent(), "exact inspection wire");
                refuses(Status.MEMORY_LIMIT, () -> prepared.inspect(inspect - 1));
            }
            for (var reduced :
                 List.of(new PreparedMovement.Limits(exact.maximumHandleBytes() - 1,
                                                     exact.maximumWireBytes(), callback,
                                                     exact.scratchBytes(), exact.work()),
                         new PreparedMovement.Limits(exact.maximumHandleBytes(),
                                                     exact.maximumWireBytes() - 1, callback,
                                                     exact.scratchBytes(), exact.work()),
                         new PreparedMovement.Limits(exact.maximumHandleBytes(),
                                                     exact.maximumWireBytes(), callback - 1,
                                                     exact.scratchBytes(), exact.work()),
                         new PreparedMovement.Limits(exact.maximumHandleBytes(),
                                                     exact.maximumWireBytes(), callback,
                                                     exact.scratchBytes() - 1, exact.work()),
                         new PreparedMovement.Limits(exact.maximumHandleBytes(),
                                                     exact.maximumWireBytes(), callback,
                                                     exact.scratchBytes(), exact.work() - 1))) {
                var limited = new World();
                limited.mode = Mode.SCRATCH;
                var denied = preparation.prepare(request(model, reduced), limited);
                require(denied.prepared().isEmpty() &&
                            (denied.report().status() == Status.MEMORY_LIMIT ||
                             denied.report().status() == Status.WORK_LIMIT),
                        "separate cap refusal");
            }
            for (var mode : List.of(Mode.OVERSPEND, Mode.IGNORE_SCRATCH)) {
                var ignored = new World();
                ignored.mode = mode;
                var denied = preparation.prepare(request(model, LIMITS), ignored);
                var expected = mode == Mode.OVERSPEND ? Status.WORK_LIMIT : Status.MEMORY_LIMIT;
                require(denied.prepared().isEmpty() && denied.report().status() == expected &&
                            denied.report().bodyCheck().orElseThrow().detail() ==
                                (mode == Mode.OVERSPEND ? MovementStatus.WORK_LIMIT
                                                        : MovementStatus.MEMORY_LIMIT) &&
                            denied.cause().isEmpty(),
                        "ignored failure latched: " + denied);
                expired(ignored.leaked::remainingWork);
            }
        }
    }
    private static void ownership() throws Exception {
        var model = declared(false);
        var world = new World();
        world.during = () -> refuses(Status.REENTRANT, model::close);
        var result = preparation.prepare(request(model, LIMITS), world);
        var prepared = result.prepared().orElseThrow();
        model.close();
        require(prepared.sample(0.5, SAMPLE).status() == Status.READY,
                "copied model survives input close");
        var other = new AtomicReference<Throwable>();
        var thread = new Thread(() -> {
            try {
                prepared.sample(0.5, SAMPLE);
            } catch (Throwable error) {
                other.set(error);
            }
        });
        thread.start();
        thread.join();
        require(other.get() instanceof WrongThreadException, "owner thread");
        prepared.close();
        prepared.close();
        expired(() -> prepared.sample(0.5, SAMPLE));
        var callbacks = new Hosted();
        var host = HostMovementModel.create(new Revision(5, 1), false, BYTES, callbacks);
        MovementModel captured;
        try (var catalogue = catalogue(host, false)) {
            captured = catalogue.model("move", new MovementModel.CaptureLimits(BYTES, 64, BYTES))
                           .model()
                           .orElseThrow();
        }
        world = new World();
        result = preparation.prepare(request(captured, LIMITS), world);
        var owned = result.prepared().orElseThrow();
        captured.close();
        refuses(Status.AUTHORITY_UNRESOLVED, host::close);
        callbacks.during = () -> {
            refuses(Status.REENTRANT, owned::close);
            refuses(Status.REENTRANT, () -> owned.sample(0.5, SAMPLE));
            var nested = preparation.prepare(request(host, LIMITS), new World());
            require(nested.report().status() == Status.REENTRANT && nested.prepared().isEmpty(),
                    "reentrant preparation refused before publishing a candidate");
        };
        require(owned.sample(0.5, SAMPLE).status() == Status.READY,
                "original stubs retained and reentrance refused");
        callbacks.during = null;
        callbacks.fail = Failure.SAMPLE;
        var failed = owned.sample(0.5, SAMPLE);
        require(failed.cause().orElseThrow() == callbacks.failure &&
                    failed.status() == Status.CALLBACK_FAILURE,
                "retained model error cause");
        callbacks.fail = Failure.NONE;
        require(owned.sample(0.5, SAMPLE).cause().isEmpty(),
                "model diagnostic reset only at next operation");
        world.mode = Mode.METADATA_THROW;
        failed = owned.sample(0.5, SAMPLE);
        require(failed.cause().orElseThrow() == world.failure,
                "live metadata cause after capture close");
        world.mode = Mode.REGULAR;
        require(owned.sample(0.5, SAMPLE).status() == Status.READY,
                "world recovers under same coherent revision");
        owned.close();
        host.close();
        var failedHost = HostMovementModel.create(new Revision(9, 1), false, BYTES, new Hosted());
        var badWorld = new World();
        badWorld.mode = Mode.VALIDATE_THROW;
        require(preparation.prepare(request(failedHost, LIMITS), badWorld).prepared().isEmpty(),
                "failure publishes no owner");
        failedHost.close();
    }
    private static void journey(MovementModel model) {
        var result = preparation.prepare(request(model, LIMITS), new World());
        require(result.report().status() == Status.READY, "preview");
        try (var preview = result.prepared().orElseThrow()) {
            var candidate = result.report().candidate().orElseThrow();
            var phase = candidate.phase();
            var input = new MovementPreparation.Request(
                candidate.source(), new Revision(22, 1), candidate.body(), ZERO, phase.initial(),
                phase.terminal(),
                List.of(new MovementPreparation.Phase(model, MovementPreparation.Goal.INSTANCE,
                                                      phase.duration())),
                null, null, new PreparationSettings(1e-7, 1e-7, 1e-7, 1),
                new MovementPreparation.Limits(1, BYTES,
                                               NativePreparation.controls().callbackBytes(), BYTES,
                                               BYTES, BYTES, BYTES, BYTES, BYTES, WORK));
            MovementValidator.WithTrajectory validator =
                (body, movement, bounds, trajectory,
                 available) -> new MovementValidator.Validation(Status.READY, 0);
            var planned = preparation.prepare(input, validator);
            try (var plan =
                     planned.plan().orElseThrow(() -> new AssertionError(planned.report()))) {
                var execution = plan.admit(new Revision(40, 1));
                var driver = new ExecutionDriver(42, WORLD, state(0));
                for (int i = 0;
                     i < 4 && execution.report().phase() != MovementExecution.Phase.COMPLETED;
                     ++i) {
                    var command = execution.propose(driver.current, 1).command().orElseThrow();
                    execution.acknowledge(
                        driver.apply(command, ExecutionDriver.references(execution, command)));
                }
                require(execution.report().phase() == MovementExecution.Phase.COMPLETED &&
                            execution.report().authority() == MovementExecution.Authority.FREE &&
                            Math.abs(driver.current.state().position().x() - 1) < 1e-7 &&
                            driver.current.owner().isEmpty() && driver.effects == 2,
                        "native commands and actual uniform effects/receipts");
            }
            require(preview.sample(1, SAMPLE).status() == Status.READY,
                    "preview independent of closed plan");
        }
    }
    private static void consumers() {
        try (var model = declared(false)) {
            journey(model);
        }
        try (var model = trace()) {
            journey(model);
            var result = preparation.prepare(request(model, LIMITS), new World());
            try (var prepared = result.prepared().orElseThrow()) {
                require(prepared.sample(0.5, SAMPLE).status() == Status.UNSUPPORTED,
                        "no invented trace interpolation");
                require(prepared.sample(1, SAMPLE).sample().orElseThrow().hasContact(),
                        "real trace contact");
            }
        }
        var callbacks = new Hosted();
        callbacks.observeWorld = true;
        try (var model = HostMovementModel.create(new Revision(5, 1), false, BYTES, callbacks)) {
            journey(model);
            require(callbacks.worldSamples > 0,
                    "world-aware model survives plan/execution capture");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        preparation = MovementPreparation.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "values" -> {
            values();
            modelValues();
        }
        case "contracts" -> {
            contracts();
            modelContracts();
        }
        case "resources" -> {
            resources();
            modelResources();
        }
        case "ownership" -> {
            ownership();
            modelOwnership();
        }
        case "consumers" -> consumers();
        default -> throw new AssertionError("category");
        }
        System.out.println("PASS prepared movement Java " + category);
    }
}
