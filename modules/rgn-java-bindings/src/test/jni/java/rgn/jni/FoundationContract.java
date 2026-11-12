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
import rgn.jni.Foundation.Pose;

public final class FoundationContract {
    private static final long WORK = 10000, SCRATCH = 65536;
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static Pose replay() {
        return (revision, initial, terminal, elapsed, duration, context) -> {
            require(revision == 3, "Native revision");
            require(Foundation.echoValue(42) == 42, "Pure native value inside callback");
            expect(IllegalStateException.class, () -> Foundation.echoValue(0));
            expect(IllegalStateException.class, Foundation::reenterForProbe);
            context.consume(2);
            return elapsed == 0 ? initial : elapsed == duration ? terminal : Long.MIN_VALUE + 13;
        };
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
    private static void ownership() {
        require(Foundation.liveCallbacks() == 0, "Initial refs");
        var original = Model.create(replay());
        var capture = original.share();
        var second = capture.share();
        original.close();
        original.close();
        expect(IllegalStateException.class, () -> evaluate(original));
        require(Foundation.liveCallbacks() == 1, "One shared callback");
        capture.close();
        require(evaluate(second).status() == Foundation.READY, "Capture survives source close");
        second.close();
        require(Foundation.liveCallbacks() == 0, "Last owner releases JNI refs");
        require(Foundation.verifyWorkerRelease(), "Global reference released on attached worker");
    }
    private static void errors() {
        require(Foundation.verifyLocalFrames(10000), "Bounded JNI local frames");
        var marker = new RuntimeException("original callback cause");
        try (var model = Model.create((r, i, t, e, d, c) -> { throw marker; })) {
            try {
                evaluate(model);
                throw new AssertionError("Missing original cause");
            } catch (RuntimeException error) {
                require(error == marker, "Original throwable identity");
            }
        }
        try (var model = Model.create((r, i, t, e, d, c) -> 999)) {
            require(evaluate(model).status() == Foundation.REFUSED, "Endpoint identity refusal");
        }
        try (var model = Model.create(replay())) {
            require(model.evaluate(Double.NaN, WORK, SCRATCH).status() == Foundation.INVALID_INPUT,
                    "Native input refusal");
        }
        expect(NullPointerException.class, () -> Model.create(null));
        try (var model = Model.create((r, i, t, e, d, c) -> {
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
        try (var model = Model.create(replay())) {
            var baseline = evaluate(model);
            require(model.evaluate(1, baseline.work(), SCRATCH).status() == Foundation.READY,
                    "Exact work");
            require(model.evaluate(1, baseline.work() - 1, SCRATCH).status() ==
                        Foundation.WORK_LIMIT,
                    "One credit short");
        }
        try (var model = Model.create((r, i, t, e, d, c) -> {
            c.consume(WORK + 1);
            return e == 0 ? i : e == d ? t : 13;
        })) {
            require(evaluate(model).status() == Foundation.WORK_LIMIT, "Ignored failed consume");
        }
        try (var model = Model.create((r, i, t, e, d, c) -> {
            c.consume(WORK + 1);
            expect(ResourceRefusal.class, () -> c.allocate(32, 16));
            return e == 0 ? i : e == d ? t : 13;
        })) {
            var refused = evaluate(model);
            require(refused.status() == Foundation.WORK_LIMIT && refused.peak() == 0,
                    "No allocation after a failed grant");
        }
        try (var model = Model.create((r, i, t, e, d, c) -> {
            var bytes = c.allocate(32, 16);
            byte[] data = new byte[32];
            data[31] = 117;
            MemorySegment.copy(MemorySegment.ofArray(data), 0, bytes, 0, data.length);
            require(bytes.get(ValueLayout.JAVA_BYTE, 31) == 117, "Bulk native scratch read/write");
            bytes.set(ValueLayout.JAVA_LONG, 0, 73);
            require(bytes.get(ValueLayout.JAVA_LONG, 0) == 73, "Aligned typed access");
            expect(IndexOutOfBoundsException.class, () -> bytes.get(ValueLayout.JAVA_BYTE, 32));
            return replay().sample(r, i, t, e, d, c);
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
        try (var model = Model.create((r, i, t, e, d, c) -> {
            expect(ResourceRefusal.class, () -> c.allocate(SCRATCH + 1, 8));
            return e == 0 ? i : e == d ? t : 13;
        })) {
            require(evaluate(model).status() == Foundation.MEMORY_LIMIT,
                    "Ignored allocation failure");
        }
    }
    private static void scopes() throws InterruptedException {
        require(Foundation.verifyNestedScopes(), "Shared credits and parent scope suspension");
        var context = new AtomicReference<QueryContext>();
        var scratch = new AtomicReference<MemorySegment>();
        var buffer = new AtomicReference<ByteBuffer>();
        var token = new AtomicLong();
        var owner = new AtomicReference<Model>();
        var threadError = new AtomicReference<Throwable>();
        try (var model = Model.create((r, i, t, e, d, c) -> {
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
            return replay().sample(r, i, t, e, d, c);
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
    }
    public static void main(String[] arguments) throws InterruptedException {
        switch (arguments[0]) {
        case "values" -> values();
        case "ownership" -> ownership();
        case "errors" -> errors();
        case "resources" -> resources();
        case "scopes" -> scopes();
        default -> throw new IllegalArgumentException(arguments[0]);
        }
        require(Foundation.liveCallbacks() == 0, "No retained callback after category");
        System.out.println("JNI foundation " + arguments[0] + " PASS");
    }
}
