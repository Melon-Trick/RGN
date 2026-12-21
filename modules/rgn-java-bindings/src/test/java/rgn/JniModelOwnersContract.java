// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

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
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.NativePrepared;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.Contact;
import rgn.movement.EndpointSupport;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementDescription;
import rgn.movement.MovementMetric;
import rgn.movement.MovementModel;
import rgn.movement.MovementPoseSampler;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.SampledMovement;
import rgn.movement.SampledMovementStep;
import rgn.movement.State;
import rgn.movement.preparation.PreparedMovement;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.navigation.NavigationPlan.PlanningException;

/** Real JNI owners, without a test native factory or C transport. Not the migrated public DSL. */
public final class JniModelOwnersContract {
    private static final long BYTES = 65536, WORK = 10000;
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Revision MODEL = new Revision(Long.MIN_VALUE + 3, 9),
                                  SOURCE = new Revision(7, 2);
    private static final NativeModel.CreationLimits CREATE =
        new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK);
    private static final NativePrepared.Limits PREPARE =
        new NativePrepared.Limits(BYTES, BYTES, WORK);
    private static final PreparedMovement.Checks CHECKS = new PreparedMovement.Checks(1e-8, 1e-8);
    private static final PreparedMovement.SamplingLimits SAMPLE =
        new PreparedMovement.SamplingLimits(WORK, BYTES, 0);
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static State state(double x, long pose) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), pose);
    }
    static MovementModel.Request request() {
        return new MovementModel.Request(state(0, 8), state(2, 8), Long.MIN_VALUE + 42, 2);
    }
    static MovementDescription description(boolean worldPose) {
        return new MovementDescription(20, 100, 100, 10, 2, 1, 3, MovementMetric.SPATIAL,
                                       Contact.ENDPOINT_SUPPORT, EndpointSupport.FORBIDDEN,
                                       OptionalDouble.empty(), worldPose, Optional.empty());
    }
    private static NativeModel declared() { return declared(null); }
    private static NativeModel declared(MovementPoseSampler sampler) {
        var build = NativeModel.declared(MODEL, description(false), sampler, CREATE);
        require(build.status() == Status.READY, "declared " + build);
        return (NativeModel)build.model().orElseThrow();
    }
    static class World implements MovementWorld {
        Revision source = SOURCE;
        Vec3 gravity = ZERO;
        RuntimeException metadataFailure;
        MovementCoverage coverage = MovementCoverage.WHOLE_MOVEMENT;
        MovementRefusal refusal = MovementRefusal.NONE;
        MovementTrajectory retained;
        MemorySegment scratch;
        boolean query = true, allocate;
        int validates;
        @Override
        public Metadata metadata() {
            if (metadataFailure != null)
                throw metadataFailure;
            return new Metadata(source, gravity);
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
            validates++;
            retained = trajectory;
            require(trajectory.source().equals(source) && trajectory.model().equals(MODEL),
                    "trajectory revisions");
            require(trajectory.body() == request().body() && trajectory.duration() == 2,
                    "trajectory body/time");
            if (query) {
                var sample = trajectory.sample(1);
                require(sample.status() == Status.READY &&
                            sample.value().orElseThrow().state().position().x() == 1,
                        "real sample");
                var bounds = trajectory.bounds(0, 2);
                require(bounds.status() == Status.READY &&
                            bounds.value().orElseThrow().minimum().x() <= 0 &&
                            bounds.value().orElseThrow().maximum().x() >= 2,
                        "whole interval bounds");
                var boundary = trajectory.checkAnchorBoundary(
                    new MovementTrajectory.AnchorBoundary(new Vec3(1, 0, 0), 4, 8, source));
                require(boundary.status() == Status.READY &&
                            boundary.value().orElseThrow().coverage() ==
                                MovementCoverage.WHOLE_MOVEMENT,
                        "native boundary");
            }
            if (allocate)
                scratch = trajectory.allocate(32, 8);
            return new Check(refusal == MovementRefusal.NONE ? MovementStatus.READY
                                                             : MovementStatus.REFUSED,
                             refusal, coverage, source);
        }
    }
    static PreparedMovement prepare(MovementModel model, World world) {
        return prepare(model, world, request());
    }
    private static PreparedMovement prepare(MovementModel model, World world,
                                            MovementModel.Request request) {
        var result = NativePrepared.prepare(model, request, CHECKS, PREPARE, world);
        require(result.report().status() == Status.READY, "prepare " + result);
        return result.prepared().orElseThrow();
    }
    static class Host implements HostMovementModel.Callbacks {
        RuntimeException error;
        boolean ignoreWork, ignoreMemory;
        int samples;
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext context) {
            if (error != null)
                throw error;
            if (ignoreWork)
                context.consume(Long.MAX_VALUE);
            if (ignoreMemory) {
                try {
                    context.allocate(BYTES * 2, 8);
                } catch (IllegalStateException ignored) {
                }
            }
            return new HostMovementModel.Result<>(
                Status.READY, new HostMovementModel.Program(
                                  ZERO, ZERO, 5, 3, Contact.ENDPOINT_SUPPORT, Long.MIN_VALUE + 5));
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double elapsed, QueryContext context) {
            samples++;
            if (error != null)
                throw error;
            return new HostMovementModel.Result<>(
                Status.READY, new MovementModel.Sample(state(elapsed, 8), ZERO, false));
        }
        @Override
        public HostMovementModel.Result<Bounds>
        bounds(MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
            return new HostMovementModel.Result<>(
                Status.READY, new Bounds(new Vec3(begin, 0, 0), new Vec3(end, 0, 0)));
        }
    }
    private static void creation() {
        try (var model = declared(); var prepared = prepare(model, new World())) {
            var facts = prepared.inspect(0);
            require(facts.candidate().orElseThrow().phase().cost() == 5 && facts.wireBytes() == 0,
                    "native cost/zero wire");
            require(prepared.sample(0.5, SAMPLE).sample().orElseThrow().state().position().x() ==
                        0.5,
                    "declarative replay");
            require(model.info().model().equals(MODEL), "64-bit identity");
        }
        var host = new Host();
        try (var model =
                 NativeModel.hosted(MODEL, false, BYTES, host, HostMovementModel.Capabilities.NONE);
             var prepared = prepare(model, new World())) {
            require(model.retainedBytes() > model.info().handleBytes() && host.samples >= 3,
                    "host model and physical queries");
            require(prepared.inspect(0).candidate().orElseThrow().phase().extension() ==
                        Long.MIN_VALUE + 5,
                    "extension bits");
        }
        var trace = new SampledMovement(
            MODEL, state(0, 8),
            List.of(new SampledMovementStep(state(1, 8), new Bounds(ZERO, new Vec3(1, 0, 0))),
                    new SampledMovementStep(state(2, 8),
                                            new Bounds(new Vec3(1, 0, 0), new Vec3(2, 0, 0)))),
            Contact.ENDPOINT_SUPPORT, 7, 1, BYTES);
        var build = NativeModel.sampled(SOURCE, request().body(), trace, CREATE);
        require(build.status() == Status.READY, "sampled creation " + build);
        try (var model = build.model().orElseThrow(); var prepared = prepare(model, new World())) {
            require(prepared.sample(1, SAMPLE).status() == Status.READY, "sampled replay");
        }
        var invalid = NativeModel.declared(new Revision(0, 1), description(false), null, CREATE);
        require(invalid.status() == Status.INVALID && invalid.model().isEmpty(),
                "invalid revision without owner");
        var bad = description(false);
        var numeric = new MovementDescription(
            -1, bad.maximumAcceleration(), bad.maximumRange(), bad.maximumDuration(),
            bad.costPerSecond(), bad.fixedCost(), bad.priority(), bad.metric(), bad.contact(),
            bad.endpoints(), bad.maximumControlAcceleration(), false, bad.transfer());
        var rejected = NativeModel.declared(MODEL, numeric, null, CREATE);
        require(rejected.status() == Status.INVALID && rejected.model().isEmpty(),
                "native settings validation");
    }
    private static void expect(Class<? extends Throwable> kind, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (kind.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + kind.getSimpleName());
    }
    private static void captures() throws Exception {
        var hosted = NativeModel.hosted(MODEL, false, BYTES, new Host(),
                                        HostMovementModel.Capabilities.NONE);
        var hostedShare = (NativeModel)((NativeModel)hosted)
                              .share(hosted.info().handleBytes())
                              .model()
                              .orElseThrow();
        hosted.close();
        var hostedPrepared = prepare(hostedShare, new World());
        hostedShare.close();
        try (hostedPrepared) {
            require(hostedPrepared.sample(1, SAMPLE).status() == Status.READY,
                    "callbacks retained by native model after both Java sources close");
        }
        var original = declared();
        var shared =
            (NativeModel)original.share(original.info().handleBytes()).model().orElseThrow();
        original.close();
        var world = new World();
        world.allocate = true;
        var prepared = prepare(shared, world);
        shared.close();
        try (prepared) {
            require(prepared.sample(1, SAMPLE).status() == Status.READY,
                    "native capture after both source closes");
            expect(IllegalStateException.class, () -> world.retained.sample(1));
            expect(IllegalStateException.class,
                   () -> world.scratch.getAtIndex(ValueLayout.JAVA_BYTE, 0));
            var error = new AtomicReference<Throwable>();
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    prepared.sample(1, SAMPLE);
                } catch (Throwable failure) {
                    error.set(failure);
                }
            });
            thread.join();
            require(error.get() instanceof WrongThreadException, "owner confinement");
        }
        expect(IllegalStateException.class, () -> prepared.sample(1, SAMPLE));
        prepared.close();
        original.close();
        try (var model = declared()) {
            var worldReentrant = new World() {
                @Override
                public Check validate(MovementModel.Candidate candidate,
                                      MovementTrajectory trajectory) {
                    expect(IllegalStateException.class, model::close);
                    return super.validate(candidate, trajectory);
                }
            };
            try (var candidate = prepare(model, worldReentrant)) {
                require(candidate.inspect(0).status() == Status.READY,
                        "close refused during prepare");
            }
        }
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var model = declared(); var virtualPrepared = prepare(model, new World())) {
                    for (int step = 0; step < 8; ++step) {
                        Thread.sleep(1);
                        require(virtualPrepared.sample(1, SAMPLE).status() == Status.READY,
                                "virtual-thread owner across suspension");
                    }
                } catch (Throwable failure) {
                    virtualFailure.set(failure);
                }
            })
            .join();
        require(virtualFailure.get() == null, "virtual owner: " + virtualFailure.get());
    }
    private static void physics() {
        try (var model = declared()) {
            var world = new World();
            world.refusal = MovementRefusal.COLLISION;
            var collision = NativePrepared.prepare(model, request(), CHECKS, PREPARE, world);
            require(collision.report().status() == Status.COLLISION &&
                        collision.prepared().isEmpty(),
                    "physical collision");
            world.refusal = MovementRefusal.NONE;
            world.coverage = MovementCoverage.ENDPOINTS;
            var coverage = NativePrepared.prepare(model, request(), CHECKS, PREPARE, world);
            require(coverage.report().detail() == MovementStatus.UNSUPPORTED &&
                        coverage.report().refusal() == MovementRefusal.COVERAGE,
                    "endpoints never certify whole body");
            world.coverage = MovementCoverage.WHOLE_MOVEMENT;
            try (var prepared = prepare(model, world)) {
                world.source = new Revision(7, 3);
                require(prepared.sample(1, SAMPLE).status() == Status.STALE,
                        "live revision checked on replay");
                require(prepared.inspect(0).status() == Status.READY,
                        "inspection is immutable facts");
            }
        }
        var calls = new int[1];
        MovementPoseSampler pose = (revision, input, time, context) -> {
            calls[0]++;
            require(context.consume(1), "pose credit");
            return new MovementPoseSampler.Sample(
                MovementStatus.READY, time == 0                  ? input.initial().hostState()
                                      : time == input.duration() ? input.terminal().hostState()
                                                                 : 99);
        };
        var changing = new MovementModel.Request(state(0, 8), state(2, 16), request().body(), 2);
        try (var model = declared(pose); var prepared = prepare(model, new World(), changing)) {
            require(prepared.sample(1, SAMPLE).sample().orElseThrow().state().hostState() == 99 &&
                        calls[0] >= 4,
                    "independent pose sampler");
        }
        var build = NativeModel.declared(MODEL, description(true), null, CREATE);
        try (var model = build.model().orElseThrow()) {
            var world = new World() {
                @Override
                public OrientedFollowing.PoseSampler poseSampler() {
                    return (input, time, remaining)
                               -> new OrientedFollowing.PoseSample(
                                   Status.READY, time == input.duration() ? 16 : 8, 1);
                }
            };
            try (var prepared = prepare(model, world, changing)) {
                require(prepared.sample(1, SAMPLE).status() == Status.READY,
                        "real world pose provider");
            }
        }
        try (var model = NativeModel.declared(MODEL, description(true), null, CREATE)
                             .model()
                             .orElseThrow()) {
            var refusedPose = new World() {
                @Override
                public OrientedFollowing.PoseSampler poseSampler() {
                    return (input, time,
                            remaining) -> new OrientedFollowing.PoseSample(Status.COLLISION, 0, 1);
                }
            };
            var refused = NativePrepared.prepare(model, changing, CHECKS, PREPARE, refusedPose);
            require(refused.report().status() == Status.REFUSED && refused.cause().isEmpty() &&
                        refused.prepared().isEmpty(),
                    "shared callback status mapping for pose refusal");
        }
        var observed = new AtomicReference<MovementWorld.View>();
        var parentTrajectory = new AtomicReference<MovementTrajectory>();
        var expectedGravity = new AtomicReference<>(ZERO);
        var contextualHost = new Host() {
            @Override
            public HostMovementModel.Result<MovementModel.Sample> sampleInWorld(
                MovementModel.Candidate candidate, double elapsed, MovementWorld.View world,
                QueryContext context) {
                observed.set(world);
                if (parentTrajectory.get() != null)
                    expect(IllegalStateException.class, () -> parentTrajectory.get().source());
                var metadata = world.metadata();
                require(metadata.source().equals(SOURCE) &&
                            metadata.gravity().equals(expectedGravity.get()),
                        "host model reads current world metadata");
                long before = context.remainingWork();
                var pose = world.samplePose(elapsed);
                require(pose.status() == Status.READY && pose.hostState().orElseThrow() == 8,
                        "nested physical pose query");
                require(context.remainingWork() < before, "nested query shares original credits");
                return super.sample(candidate, elapsed, context);
            }
        };
        var selections = new int[1];
        var contextualWorld = new World() {
            @Override
            public Check validate(MovementModel.Candidate candidate,
                                  MovementTrajectory trajectory) {
                parentTrajectory.set(trajectory);
                return super.validate(candidate, trajectory);
            }
            @Override
            public OrientedFollowing.PoseSampler poseSampler() {
                selections[0]++;
                return (input, elapsed,
                        work) -> new OrientedFollowing.PoseSample(Status.READY, 8, 1);
            }
        };
        try (var model = NativeModel.hosted(MODEL, false, BYTES, contextualHost,
                                            HostMovementModel.Capabilities.NONE);
             var prepared = prepare(model, contextualWorld)) {
            require(prepared.sample(1, SAMPLE).status() == Status.READY && selections[0] == 1,
                    "pose provider captured once, used by actual model world");
            contextualWorld.gravity = new Vec3(1.25, -9.81, -0.5);
            expectedGravity.set(contextualWorld.gravity);
            observed.set(null);
            require(prepared.sample(1, SAMPLE).status() == Status.READY && observed.get() != null,
                    "gravity refreshed after preparation");
            expect(IllegalStateException.class, () -> observed.get().metadata());
        }
    }
    private static void resources() {
        var host = new Host();
        long retained;
        try (var model = NativeModel.hosted(MODEL, false, BYTES, host,
                                            HostMovementModel.Capabilities.NONE)) {
            retained = model.retainedBytes();
        }
        try (var model = NativeModel.hosted(MODEL, false, retained, host,
                                            HostMovementModel.Capabilities.NONE)) {
            require(model.retainedBytes() == retained, "exact hosted model bytes");
        }
        try {
            NativeModel
                .hosted(MODEL, false, retained - 1, host, HostMovementModel.Capabilities.NONE)
                .close();
            throw new AssertionError("one short hosted model bytes");
        } catch (PlanningException failure) {
            require(failure.report().status() == Status.MEMORY_LIMIT,
                    "typed hosted memory refusal");
        }
        try (var model = declared()) {
            var exact = model.info().handleBytes();
            require(model.share(exact - 1).status() == Status.MEMORY_LIMIT, "one short share");
            try (var shared = model.share(exact).model().orElseThrow()) {
                require(shared.info().work() == 0, "share does not rebuild model");
            }
            var world = new World();
            world.query = false;
            var result = NativePrepared.prepare(model, request(), CHECKS, PREPARE, world);
            long handle = result.report().handleBytes(), work = result.report().statistics().work();
            result.prepared().orElseThrow().close();
            require(NativePrepared
                            .prepare(model, request(), CHECKS,
                                     new NativePrepared.Limits(handle - 1, BYTES, WORK), world)
                            .report()
                            .status() == Status.MEMORY_LIMIT,
                    "one short peer");
            require(NativePrepared
                            .prepare(model, request(), CHECKS,
                                     new NativePrepared.Limits(handle, BYTES, work - 1), world)
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "one short work");
            try (var prepared = NativePrepared
                                    .prepare(model, request(), CHECKS,
                                             new NativePrepared.Limits(handle, BYTES, work), world)
                                    .prepared()
                                    .orElseThrow()) {
                require(
                    prepared.sample(1, new PreparedMovement.SamplingLimits(0, BYTES, 0)).status() ==
                        Status.WORK_LIMIT,
                    "sampling zero work");
            }
        }
        var zero = NativeModel.declared(MODEL, description(false), null,
                                        new NativeModel.CreationLimits(0, BYTES, BYTES, WORK));
        require(zero.status() == Status.MEMORY_LIMIT, "model allocation quota");
        require(NativeModel
                        .declared(MODEL, description(false), null,
                                  new NativeModel.CreationLimits(BYTES, BYTES, BYTES, 0))
                        .status() == Status.WORK_LIMIT,
                "declaration conversion credit");
        var trace = new SampledMovement(
            MODEL, state(0, 8),
            List.of(new SampledMovementStep(state(2, 8), new Bounds(ZERO, new Vec3(2, 0, 0)))),
            Contact.ENDPOINT_SUPPORT, 0, 0, BYTES);
        require(NativeModel
                        .sampled(SOURCE, request().body(), trace,
                                 new NativeModel.CreationLimits(BYTES, BYTES, 0, WORK))
                        .status() == Status.MEMORY_LIMIT,
                "trace conversion scratch");
    }
    private static void diagnostics() {
        var left = new World();
        var right = new World();
        right.source = new Revision(Long.MIN_VALUE + 7, Long.MIN_VALUE + 2);
        try (var model = declared(); var first = prepare(model, left);
             var second = prepare(model, right)) {
            require(first.sample(1, SAMPLE).status() == Status.READY &&
                        second.sample(1, SAMPLE).status() == Status.READY,
                    "independent owners preserve all revision bits");
            left.metadataFailure = new IllegalStateException("late host error");
            var failed = first.sample(1, SAMPLE);
            require(failed.status() == Status.CALLBACK_FAILURE &&
                        failed.cause().orElseThrow() == left.metadataFailure,
                    "metadata error after successful reads preserves cause");
            require(second.sample(1, SAMPLE).status() == Status.READY,
                    "metadata failure isolated to its owner");
            right.source = new Revision(7, Long.MIN_VALUE + 2);
            require(second.sample(1, SAMPLE).status() == Status.STALE,
                    "identity sign bit change invalidates prior proof");
        }
        var first = new IllegalArgumentException("first nested sample failure");
        var second = new IllegalStateException("later parent failure");
        boolean[] insideValidation = {false};
        var nestedHost = new Host() {
            @Override
            public HostMovementModel.Result<MovementModel.Sample> sample(
                MovementModel.Candidate candidate, double elapsed, QueryContext context) {
                if (insideValidation[0])
                    throw first;
                return super.sample(candidate, elapsed, context);
            }
        };
        var nestedWorld = new World() {
            @Override
            public Check validate(MovementModel.Candidate candidate,
                                  MovementTrajectory trajectory) {
                insideValidation[0] = true;
                try {
                    trajectory.sample(1);
                    throw new AssertionError("nested sample must throw its original cause");
                } catch (IllegalArgumentException error) {
                    require(error == first, "same nested cause through intermediate JNI return");
                } finally {
                    insideValidation[0] = false;
                }
                throw second;
            }
        };
        try (var model = NativeModel.hosted(MODEL, false, BYTES, nestedHost,
                                            HostMovementModel.Capabilities.NONE)) {
            var failed = NativePrepared.prepare(model, request(), CHECKS, PREPARE, nestedWorld);
            require(failed.report().status() == Status.CALLBACK_FAILURE &&
                        failed.cause().orElseThrow() == first && failed.prepared().isEmpty(),
                    "first nested cause survives later parent exception and frame cleanup");
            try (var recovered = prepare(model, new World())) {
                require(recovered.sample(1, SAMPLE).status() == Status.READY,
                        "next owner call has no stale exception root");
            }
        }
        var host = new Host();
        try (var model = NativeModel.hosted(MODEL, false, BYTES, host,
                                            HostMovementModel.Capabilities.NONE)) {
            var error = new IllegalArgumentException("same host error");
            host.error = error;
            var result = NativePrepared.prepare(model, request(), CHECKS, PREPARE, new World());
            require(result.report().status() == Status.CALLBACK_FAILURE &&
                        result.cause().orElseThrow() == error && result.prepared().isEmpty(),
                    "first cause in result");
            require(result.report().statistics().work() > 0, "failure preserves credits");
            host.error = null;
            try (var prepared = prepare(model, new World())) {
                host.error = error;
                var sample = prepared.sample(1, SAMPLE);
                require(sample.status() == Status.CALLBACK_FAILURE &&
                            sample.cause().orElseThrow() == error,
                        "sampling original cause");
                host.error = null;
                require(prepared.sample(1, SAMPLE).status() == Status.READY,
                        "next call independent");
            }
            host.ignoreWork = true;
            require(NativePrepared.prepare(model, request(), CHECKS, PREPARE, new World())
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "ignored work failure latched");
            host.ignoreWork = false;
            host.ignoreMemory = true;
            require(NativePrepared.prepare(model, request(), CHECKS, PREPARE, new World())
                            .report()
                            .status() == Status.MEMORY_LIMIT,
                    "ignored scratch failure latched");
        }
        try (var model = declared()) {
            var ignored = new World() {
                @Override
                public Check validate(MovementModel.Candidate candidate,
                                      MovementTrajectory trajectory) {
                    require(trajectory.sample(-1).status() == Status.INVALID, "invalid query");
                    return new Check(MovementStatus.READY, MovementRefusal.NONE,
                                     MovementCoverage.WHOLE_MOVEMENT, SOURCE);
                }
            };
            require(NativePrepared.prepare(model, request(), CHECKS, PREPARE, ignored)
                            .report()
                            .status() == Status.INVALID,
                    "ignored trajectory failure latched");
            var cause = new IllegalStateException("world failure");
            var world = new World() {
                @Override
                public Metadata metadata() {
                    throw cause;
                }
            };
            var failure = NativePrepared.prepare(model, request(), CHECKS, PREPARE, world);
            require(failure.report().status() == Status.CALLBACK_FAILURE &&
                        failure.cause().orElseThrow() == cause,
                    "metadata cause identity");
        }
    }
    public static void main(String[] arguments) throws Exception {
        NativeLibrary.load(Path.of(arguments[0]));
        switch (arguments[1]) {
        case "creation" -> creation();
        case "captures" -> captures();
        case "physics" -> physics();
        case "resources" -> resources();
        case "diagnostics" -> diagnostics();
        default -> throw new IllegalArgumentException("Unknown category");
        }
        System.out.println("JNI model owners " + arguments[1] + ": OK");
    }
}
