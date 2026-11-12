// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.jni;

import java.util.concurrent.atomic.AtomicReference;
import java.util.concurrent.atomic.AtomicLong;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.ByteBuffer;
import rgn.internal.jni.support.NativeQueryContext.ResourceRefusal;
import rgn.support.QueryContext;
import rgn.jni.Foundation.Model;
import rgn.jni.Foundation.Outcome;
import rgn.movement.MovementPoseSampler;
import rgn.movement.MovementStatus;
import rgn.movement.MovementModel;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementWorld;
import rgn.movement.State;
import rgn.movement.Contact;
import rgn.geometry.Vec3;
import rgn.geometry.Bounds;
import rgn.support.Status;
import java.util.OptionalLong;
import java.util.function.BiConsumer;

public final class FoundationContract {
    private static final long WORK = 10000, SCRATCH = 65536;
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static MovementPoseSampler replay() {
        return (revision, request, elapsed, context) -> {
            require(revision.identity() == 5 && revision.revision() == 3, "Native revision");
            require(request.body() == Long.MIN_VALUE + 9 &&
                        request.initial().support().isPresent() &&
                        request.initial().support().getAsLong() == 0 &&
                        request.terminal().support().isEmpty(),
                    "Full typed request, unsigned ID bits and present zero support");
            require(Foundation.echoValue(42) == 42, "Pure native value inside callback");
            expect(IllegalStateException.class, () -> Foundation.echoValue(0));
            expect(IllegalStateException.class, Foundation::reenterForProbe);
            context.consume(2);
            return pose(request, elapsed, Long.MIN_VALUE + 13);
        };
    }
    private static MovementPoseSampler.Sample pose(MovementModel.Request request, double elapsed,
                                                   long middle) {
        return new MovementPoseSampler.Sample(
            MovementStatus.READY, elapsed == 0                    ? request.initial().hostState()
                                  : elapsed == request.duration() ? request.terminal().hostState()
                                                                  : middle);
    }
    private static HostMovementModel.Callbacks linear() {
        return linear(false, (world, context) -> {});
    }
    private static HostMovementModel.Callbacks
    linear(boolean ignoreRefusal, BiConsumer<MovementWorld.View, QueryContext> probe) {
        return new HostMovementModel.Callbacks() {
            public HostMovementModel.Result<HostMovementModel.Program> predict(
                MovementModel.Request request, Vec3 gravity, QueryContext context) {
                require(gravity.length() == 0 && request.body() == Long.MIN_VALUE + 9,
                        "Host receives real gravity and opaque body bits");
                context.consume(1);
                return new HostMovementModel.Result<>(
                    Status.READY,
                    new HostMovementModel.Program(new Vec3(0, 0, 0), new Vec3(0, 0, 0), 3, 7,
                                                  Contact.ENDPOINT_SUPPORT, Long.MIN_VALUE + 15));
            }
            public HostMovementModel.Result<MovementModel.Sample> sample(
                MovementModel.Candidate candidate, double elapsed, QueryContext context) {
                context.consume(1);
                require(candidate.source().identity() == 7 && candidate.source().revision() == 1 &&
                            candidate.body() == Long.MIN_VALUE + 9 && candidate.priority() == 7 &&
                            candidate.phase().extension() == Long.MIN_VALUE + 15 &&
                            candidate.phase().cost() == 3 &&
                            candidate.phase().model().identity() == 5,
                        "Typed native candidate/program provenance");
                var phase = candidate.phase();
                long identity = elapsed == 0                  ? phase.initial().hostState()
                                : elapsed == phase.duration() ? phase.terminal().hostState()
                                                              : Long.MIN_VALUE + 13;
                var state =
                    new State(new Vec3(2 * elapsed, 0, 0), new Vec3(2, 0, 0),
                              elapsed == 0 ? OptionalLong.of(0) : OptionalLong.empty(), identity);
                return new HostMovementModel.Result<>(
                    Status.READY, new MovementModel.Sample(state, new Vec3(0, 0, 0), true));
            }
            public HostMovementModel.Result<MovementModel.Sample> sampleInWorld(
                MovementModel.Candidate candidate, double elapsed, MovementWorld.View world,
                QueryContext context) {
                probe.accept(world, context);
                var metadata = world.metadata();
                require(metadata.source().equals(candidate.source()) &&
                            metadata.gravity().length() == 0,
                        "Live native model world metadata");
                long before = context.remainingWork();
                var pose = world.samplePose(elapsed);
                if (pose.status() != Status.READY && !ignoreRefusal)
                    return new HostMovementModel.Result<>(pose.status(), null);
                if (ignoreRefusal && pose.status() != Status.READY)
                    return sample(candidate, elapsed, context);
                require(pose.status() == Status.READY && pose.hostState().isPresent() &&
                            context.remainingWork() == before - 1,
                        "Physical pose shares the same native grant");
                var sampled = sample(candidate, elapsed, context);
                require(sampled.value().state().hostState() == pose.hostState().getAsLong(),
                        "Physical pose replay");
                return sampled;
            }
            public HostMovementModel.Result<Bounds> bounds(
                MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
                context.consume(1);
                return new HostMovementModel.Result<>(
                    Status.READY, new Bounds(new Vec3(2 * begin, 0, 0), new Vec3(2 * end, 0, 0)));
            }
            public boolean supportsAdvance(double begin, double end) { return end - begin == 1; }
        };
    }
    private static HostMovementModel.Callbacks malformedSample() {
        var base = linear();
        return new HostMovementModel.Callbacks() {
            public HostMovementModel.Result<HostMovementModel.Program> predict(
                MovementModel.Request request, Vec3 gravity, QueryContext context) {
                return base.predict(request, gravity, context);
            }
            public HostMovementModel.Result<MovementModel.Sample> sample(
                MovementModel.Candidate candidate, double elapsed, QueryContext context) {
                var normal = base.sample(candidate, elapsed, context).value();
                return new HostMovementModel.Result<>(
                    Status.READY,
                    new MovementModel.Sample(normal.state(), new Vec3(Double.NaN, 0, 0), true));
            }
            public HostMovementModel.Result<Bounds> bounds(
                MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
                return base.bounds(candidate, begin, end, context);
            }
        };
    }
    private static HostMovementModel.Capabilities capabilities() {
        return new HostMovementModel.Capabilities(
            candidate
            -> new HostMovementModel.CubicReference(new Vec3(0, 0, 0), new Vec3(4. / 3, 0, 0),
                                                    new Vec3(8. / 3, 0, 0), new Vec3(4, 0, 0)),
            (active, elapsed, replacement)
                -> active.phase().extension() == Long.MIN_VALUE + 15 &&
                       replacement.phase().extension() == active.phase().extension() &&
                       elapsed == 1);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw new AssertionError("Unexpected error", error);
        }
        throw new AssertionError("Missing " + type.getSimpleName());
    }
    private static Outcome evaluate(Model model) { return model.evaluate(1, WORK, SCRATCH); }

    private static void values() {
        try (var model = Model.create(replay())) {
            var start = model.evaluate(0, WORK, SCRATCH);
            var middle = evaluate(model);
            var end = model.evaluate(2, WORK, SCRATCH);
            require(start.status() == Foundation.READY && start.position() == 0 &&
                        start.pose() == 11,
                    "Start");
            require(middle.status() == Foundation.READY && middle.position() == 2 &&
                        middle.velocity() == 3 && middle.pose() == Long.MIN_VALUE + 13,
                    "Native cubic");
            require(end.status() == Foundation.READY && end.position() == 4 && end.pose() == 22,
                    "End");
            require(middle.equals(evaluate(model)), "Replay and exact statistics");
        }
    }
    private static void hostedValues() {
        try (var model = Model.hosted(linear(), capabilities())) {
            var result = evaluate(model);
            require(result.status() == Foundation.READY && result.position() == 2 &&
                        result.velocity() == 2 && result.pose() == Long.MIN_VALUE + 13,
                    "Real native host model and physical view");
            require(model.capabilities(), "Real cubic/advance/retarget capabilities");
        }
    }
    private static void ownership() {
        require(Foundation.liveReferences() == 0, "Initial refs");
        var original = Model.create(replay());
        var capture = original.share();
        var second = capture.share();
        original.close();
        original.close();
        expect(IllegalStateException.class, () -> evaluate(original));
        require(Foundation.liveReferences() == 3,
                "One shared callback, dispatch class and Java owner");
        capture.close();
        require(evaluate(second).status() == Foundation.READY, "Capture survives source close");
        second.close();
        require(Foundation.liveReferences() == 0, "Last owner releases JNI refs");
        require(Foundation.verifyWorkerRelease(), "Global reference released on attached worker");
        var host = Model.hosted(linear(), capabilities());
        var retained = host.share();
        host.close();
        require(Foundation.liveReferences() == 4 && evaluate(retained).status() == Foundation.READY,
                "Native host capture owns callbacks/capabilities after source closure");
        retained.close();
        require(Foundation.liveReferences() == 0, "Last host capture releases all global roots");
    }
    private static void errors() {
        require(Foundation.verifyLocalFrames(10000), "Bounded JNI local frames");
        var marker = new RuntimeException("original callback cause");
        try (var model = Model.create((r, q, e, c) -> { throw marker; })) {
            try {
                evaluate(model);
                throw new AssertionError("Missing original cause");
            } catch (RuntimeException error) {
                require(error == marker, "Original throwable identity");
            }
        }
        try (var model = Model.create(
                 (r, q, e, c) -> new MovementPoseSampler.Sample(MovementStatus.READY, 999))) {
            require(evaluate(model).status() == Foundation.REFUSED, "Endpoint identity refusal");
        }
        try (var model = Model.create(replay())) {
            require(model.evaluate(Double.NaN, WORK, SCRATCH).status() == Foundation.INVALID_INPUT,
                    "Native input refusal");
        }
        expect(NullPointerException.class, () -> Model.create(null));
        var publication = new OutOfMemoryError("fixture publication failure");
        Model.publicationFailure = publication;
        try {
            try {
                Model.create(replay());
                throw new AssertionError("Publication accepted");
            } catch (OutOfMemoryError error) {
                require(error == publication, "Original constructor OOM");
            }
            require(Foundation.liveReferences() == 0,
                    "Failed publication rolls back native callback");
        } finally {
            Model.publicationFailure = null;
        }

        try (var model = Model.hosted(malformedSample(), capabilities())) {
            require(evaluate(model).status() == 9,
                    "Malformed ready sample cannot publish a candidate");
        }
        try (var model = Model.hosted(linear(true, (world, context) -> {}), capabilities())) {
            require(model.evaluateWorld(1).status() == 5,
                    "Ignored world revision change stays stale");
            require(model.evaluateWorld(2).status() == 11,
                    "Ignored world missing-data stays final");
            require(model.evaluateWorld(3).status() == 9,
                    "Ignored native world exception stays final");
        }
        var capabilityFailure = new RuntimeException("cubic capability failure");
        try (var model = Model.hosted(linear(), new HostMovementModel.Capabilities(candidate -> {
            throw capabilityFailure;
        }, capabilities().retarget()))) {
            try {
                model.capabilities();
                throw new AssertionError("Capability error hidden");
            } catch (RuntimeException error) {
                require(error == capabilityFailure, "Noexcept capability retains cause");
            }
        }
        try (var model = Model.create((r, q, e, c) -> null)) {
            expect(NullPointerException.class, () -> evaluate(model));
        }
        try (var model = Model.create((r, q, e, c) -> {
            c.consume(WORK + 1);
            throw marker;
        })) {
            try {
                evaluate(model);
                throw new AssertionError("Missing cause after grant refusal");
            } catch (RuntimeException error) {
                require(error == marker, "Host error is not absorbed");
            }
        }
    }
    private static void resources() {
        try (var model = Model.hosted(linear(), capabilities())) {
            var baseline = evaluate(model);
            require(model.evaluate(1, baseline.work(), SCRATCH).status() == Foundation.READY,
                    "Host exact shared work grant");
            require(model.evaluate(1, baseline.work() - 1, SCRATCH).status() ==
                        Foundation.WORK_LIMIT,
                    "Host one-credit-short grant is final");
        }

        long retained;
        try (var model = Model.create(replay())) {
            retained = model.retainedBytes();
        }
        try (var model = Model.create(replay(), retained)) {
            require(model.retainedBytes() == retained,
                    "Exact sampler/model retained allocation cap");
        }
        expect(OutOfMemoryError.class, () -> Model.create(replay(), retained - 1));
        expect(OutOfMemoryError.class, () -> Model.create(replay(), 0));
        require(Foundation.liveReferences() == 0,
                "Refused creation has no retained callback roots");

        try (var model = Model.create(replay())) {
            var baseline = evaluate(model);
            require(model.evaluate(1, baseline.work(), SCRATCH).status() == Foundation.READY,
                    "Exact work");
            require(model.evaluate(1, baseline.work() - 1, SCRATCH).status() ==
                        Foundation.WORK_LIMIT,
                    "One credit short");
        }
        try (var model = Model.create((r, q, e, c) -> {
            c.consume(WORK + 1);
            return pose(q, e, 13);
        })) {
            require(evaluate(model).status() == Foundation.WORK_LIMIT, "Ignored failed consume");
        }
        try (var model = Model.create((r, q, e, c) -> {
            c.consume(WORK + 1);
            expect(ResourceRefusal.class, () -> c.allocate(32, 16));
            return pose(q, e, 13);
        })) {
            var refused = evaluate(model);
            require(refused.status() == Foundation.WORK_LIMIT && refused.peak() == 0,
                    "No allocation after a failed grant");
        }
        try (var model = Model.create((r, q, e, c) -> {
            var bytes = c.allocate(32, 16);
            byte[] data = new byte[32];
            data[31] = 117;
            MemorySegment.copy(MemorySegment.ofArray(data), 0, bytes, 0, data.length);
            require(bytes.get(ValueLayout.JAVA_BYTE, 31) == 117, "Bulk native scratch read/write");
            bytes.set(ValueLayout.JAVA_LONG, 0, 73);
            require(bytes.get(ValueLayout.JAVA_LONG, 0) == 73, "Aligned typed access");
            expect(IndexOutOfBoundsException.class, () -> bytes.get(ValueLayout.JAVA_BYTE, 32));
            return replay().sample(r, q, e, c);
        })) {
            var baseline = evaluate(model);
            require(baseline.status() == Foundation.READY && baseline.peak() >= 32,
                    "Accounted scratch");
            require(model.evaluate(1, WORK, baseline.peak()).status() == Foundation.READY,
                    "Exact scratch");
            require(model.evaluate(1, WORK, baseline.peak() - 1).status() ==
                        Foundation.MEMORY_LIMIT,
                    "One byte short");
        }
        try (var model = Model.create((r, q, e, c) -> {
            expect(ResourceRefusal.class, () -> c.allocate(SCRATCH + 1, 8));
            return pose(q, e, 13);
        })) {
            require(evaluate(model).status() == Foundation.MEMORY_LIMIT,
                    "Ignored allocation failure");
        }
    }
    private static void scopes() throws InterruptedException {
        require(Foundation.verifyNestedScopes(), "Shared credits and parent scope suspension");
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var model = Model.create(replay());
                     var hosted = Model.hosted(linear(), capabilities())) {
                    for (int step = 0; step < 32; ++step) {
                        Thread.sleep(1);
                        require(evaluate(model).status() == Foundation.READY &&
                                    evaluate(hosted).status() == Foundation.READY,
                                "Suspending virtual thread keeps the same Java callback owner");
                    }
                } catch (Throwable failure) {
                    virtualFailure.set(failure);
                }
            })
            .join();
        if (virtualFailure.get() != null)
            throw new AssertionError(virtualFailure.get());

        var context = new AtomicReference<QueryContext>();
        var scratch = new AtomicReference<MemorySegment>();
        var buffer = new AtomicReference<ByteBuffer>();
        var token = new AtomicLong();
        var owner = new AtomicReference<Model>();
        var threadError = new AtomicReference<Throwable>();
        try (var model = Model.create((r, q, e, c) -> {
            context.set(c);
            var bytes = c.allocate(1, 1);
            scratch.set(bytes.asSlice(0, 1));
            buffer.set(bytes.asByteBuffer());
            long nativeToken = Foundation.currentTokenForProbe();
            token.set(nativeToken);
            expect(IllegalStateException.class, owner.get()::close);
            expect(IllegalStateException.class, () -> evaluate(owner.get()));
            var thread = new Thread(() -> {
                try {
                    expect(WrongThreadException.class, c::remainingWork);
                    expect(IllegalStateException.class,
                           () -> Foundation.probeRemaining(nativeToken));
                    expect(WrongThreadException.class, () -> bytes.get(ValueLayout.JAVA_BYTE, 0));
                    expect(WrongThreadException.class, () -> buffer.get().get(0));
                    expect(WrongThreadException.class, () -> evaluate(owner.get()));
                } catch (Throwable error) {
                    threadError.set(error);
                }
            });
            thread.start();
            try {
                thread.join();
            } catch (InterruptedException error) {
                throw new AssertionError(error);
            }
            return replay().sample(r, q, e, c);
        })) {
            owner.set(model);
            require(evaluate(model).status() == Foundation.READY, "Scope evaluation");
            if (threadError.get() != null)
                throw new AssertionError(threadError.get());
            expect(IllegalStateException.class, context.get()::remainingWork);
            expect(IllegalStateException.class, () -> Foundation.probeRemaining(token.get()));
            expect(IllegalStateException.class, () -> scratch.get().get(ValueLayout.JAVA_BYTE, 0));
            expect(IllegalStateException.class, () -> buffer.get().get(0));
        }
        var worldView = new AtomicReference<MovementWorld.View>();
        var worldContext = new AtomicReference<QueryContext>();
        try (var hosted = Model.hosted(linear(false, (view, grant) -> {
                                           worldView.set(view);
                                           worldContext.set(grant);
                                       }), capabilities())) {
            require(evaluate(hosted).status() == Foundation.READY, "Host world view lifetime test");
            expect(IllegalStateException.class, () -> worldView.get().metadata());
            expect(IllegalStateException.class, () -> worldView.get().samplePose(1));
            expect(IllegalStateException.class, () -> worldContext.get().consume(0));
        }
    }
    public static void main(String[] arguments) throws InterruptedException {
        switch (arguments[0]) {
        case "values" -> {
            values();
            hostedValues();
        }
        case "ownership" -> ownership();
        case "errors" -> errors();
        case "resources" -> resources();
        case "scopes" -> scopes();
        default -> throw new IllegalArgumentException(arguments[0]);
        }
        require(Foundation.liveReferences() == 0, "No retained callback after category");
        System.out.println("JNI foundation " + arguments[0] + " PASS");
    }
}
