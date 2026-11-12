// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.jni;

import java.util.concurrent.atomic.AtomicReference;
import rgn.jni.Foundation.Context;
import rgn.jni.Foundation.Model;
import rgn.jni.Foundation.Outcome;
import rgn.jni.Foundation.Pose;
import rgn.jni.Foundation.Scratch;

public final class FoundationContract {
    private static final long WORK = 10000, SCRATCH = 65536;
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static Pose replay() {
        return (revision, initial, terminal, elapsed, duration, context) -> {
            require(revision == 3, "Native revision");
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
    }
    private static void errors() {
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
            var bytes = c.allocate(32, 16);
            if (bytes == null)
                return e == 0 ? i : e == d ? t : 13;
            bytes.put(31, (byte)117);
            require(bytes.get(31) == 117, "Native scratch read/write");
            expect(IndexOutOfBoundsException.class, () -> bytes.get(32));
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
            require(c.allocate((int)SCRATCH + 1, 8) == null, "Scratch refusal");
            return e == 0 ? i : e == d ? t : 13;
        })) {
            require(evaluate(model).status() == Foundation.MEMORY_LIMIT,
                    "Ignored allocation failure");
        }
    }
    private static void scopes() throws InterruptedException {
        var context = new AtomicReference<Context>();
        var scratch = new AtomicReference<Scratch>();
        var owner = new AtomicReference<Model>();
        var threadError = new AtomicReference<Throwable>();
        try (var model = Model.create((r, i, t, e, d, c) -> {
            context.set(c);
            scratch.set(c.allocate(1, 1));
            expect(IllegalStateException.class, owner.get()::close);
            expect(IllegalStateException.class, () -> evaluate(owner.get()));
            var thread = new Thread(() -> {
                try {
                    expect(IllegalStateException.class, c::remaining);
                    expect(IllegalStateException.class, c::nativeRemainingForProbe);
                    expect(IllegalStateException.class, () -> evaluate(owner.get()));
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
            expect(IllegalStateException.class, context.get()::remaining);
            expect(IllegalStateException.class, context.get()::nativeRemainingForProbe);
            expect(IllegalStateException.class, () -> scratch.get().get(0));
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
