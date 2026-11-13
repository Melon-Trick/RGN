// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.generated.probe;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.math.BigInteger;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.support.NativeOwner;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.support.QueryContext;

/** Real C++ virtual calls with generated values; no Java navigation or quota implementation. */
public final class CallbackContract {
    private static final BigInteger MAX = BigInteger.ONE.shiftLeft(64).subtract(BigInteger.ONE);
    private static final BigInteger BYTES = BigInteger.ONE.shiftLeft(20);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static BigInteger number(long value) { return BigInteger.valueOf(value); }
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static Throwable expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return failure;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static MovementContingencyDescription description(boolean optional) {
        var revision = new SourceRevision(MAX, number(17));
        var state = new MovementState(
            new Vec3(1e9 + .25, -.125, 1e-9), ZERO,
            optional ? Optional.of(new MovementSupport(MAX)) : Optional.empty(), MAX);
        var observation =
            new MovementObservation(new MovementBody(MAX), revision, MAX, 123.125, state,
                                    optional ? Optional.of(revision) : Optional.empty());
        return new MovementContingencyDescription(revision, observation, MAX, .125, .75);
    }
    private static QueryLimits limits(long work, BigInteger bytes, long calls) {
        return new QueryLimits(number(work), bytes, number(calls), .125, .5);
    }
    private static final class Source implements ContingencySource {
        int calls;
        QueryContext saved;
        long token;
        MemorySegment memory;
        boolean overdraw, ignoredAllocation;
        RuntimeException failure;
        Runnable nested;
        @Override
        public MovementBoundsResult bounds(double begin, double end, QueryContext context) {
            require(begin == .125 && end == .5, "exact native arguments");
            calls++;
            saved = context;
            token = ((NativeQueryContext)context).token();
            if (nested != null)
                nested.run();
            require(context.consume(2), "caller grant");
            if (overdraw)
                context.consume(context.remainingWork() + 1);
            if (failure != null)
                throw failure;
            if (ignoredAllocation) {
                try {
                    context.allocate(2L << 20, 8);
                } catch (NativeQueryContext.ResourceRefusal ignored) {
                }
            } else {
                memory = context.allocate(16, 8);
                memory.set(ValueLayout.JAVA_BYTE, 0, (byte)42);
            }
            return new MovementBoundsResult(
                MovementStatus.ready,
                Optional.of(new Aabb(new Vec3(-.125, 0, 0), new Vec3(.5, 1, 2))));
        }
    }
    private static CallbackOwner owner(Source source) {
        return new CallbackOwner(description(true), source, BYTES);
    }
    private static void generation() {
        require(CallbackOwner.class.getSuperclass() == NativeOwner.class, "one owner protocol");
        require(ContingencySource.class.getDeclaredMethods().length == 1,
                "metadata is captured, not a noexcept upcall");
        require(MovementContingencyDescription.class.isRecord() && QueryReport.class.isRecord(),
                "AST values have no native owner/finalizer");
        for (var method : CallbackOwner.class.getMethods())
            require(!method.getName().startsWith("swig"), "no director ownership controls");
        for (var method : CallbackOwner.class.getDeclaredMethods())
            require(!method.getName().equals("finalize"), "no finalizer");
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static void values() {
        for (boolean optional : new boolean[] {false, true}) {
            var metadata = description(optional);
            try (var owner = new CallbackOwner(metadata, new Source(), BYTES)) {
                require(owner.description().equals(metadata),
                        "full uint64/double/optional graph copy");
            }
        }
        var baseline = CallbackBindings.liveReferences();
        var invalid = new MovementContingencyDescription(
            new SourceRevision(number(-1), MAX), description(true).observation(), MAX, 0, 1);
        expect(IllegalArgumentException.class,
               () -> new CallbackOwner(invalid, new Source(), BYTES));
        expect(NullPointerException.class, () -> new CallbackOwner(description(true), null, BYTES));
        var metadata = description(true);
        var malformedState =
            new MovementState(ZERO, ZERO, (Optional)Optional.of("wrong type"), MAX);
        var malformedObservation =
            new MovementObservation(metadata.observation().body(), metadata.observation().source(),
                                    MAX, 0, malformedState, Optional.empty());
        var malformed = new MovementContingencyDescription(metadata.revision(),
                                                           malformedObservation, MAX, 0, 1);
        expect(ClassCastException.class, () -> new CallbackOwner(malformed, new Source(), BYTES));
        require(CallbackBindings.liveReferences().equals(baseline),
                "failed construction rolls back refs");
        var source = new Source();
        try (var owner = owner(source)) {
            var report = owner.query(limits(100, BYTES, 1));
            require(report.result().bounds().orElseThrow().maximum().equals(new Vec3(.5, 1, 2)),
                    "copied callback result uses native Aabb factory");
        }
        ContingencySource invalidBounds = (begin, end, context)
            -> new MovementBoundsResult(MovementStatus.ready,
                                        Optional.of(new Aabb(new Vec3(2, 0, 0), ZERO)));
        try (var owner = new CallbackOwner(description(true), invalidBounds, BYTES)) {
            expect(IllegalStateException.class, () -> owner.query(limits(100, BYTES, 1)));
        }
        ContingencySource absentBounds =
            (begin, end,
             context) -> new MovementBoundsResult(MovementStatus.ready, Optional.empty());
        try (var owner = new CallbackOwner(description(true), absentBounds, BYTES)) {
            require(owner.query(limits(100, BYTES, 1)).result().status() ==
                        MovementStatus.callbackFailure,
                    "ready requires actual bounds");
        }
        ContingencySource refusal = (begin, end, context)
            -> new MovementBoundsResult(MovementStatus.refused,
                                        Optional.of(new Aabb(ZERO, new Vec3(1, 1, 1))));
        try (var owner = new CallbackOwner(description(true), refusal, BYTES)) {
            var result = owner.query(limits(100, BYTES, 1)).result();
            require(result.status() == MovementStatus.refused && result.bounds().isEmpty(),
                    "refusal publishes no successful envelope");
        }
    }
    private static void scopes() throws Exception {
        var source = new Source();
        var owned = owner(source);
        source.nested = () -> {
            expect(IllegalStateException.class, owned::close);
            expect(IllegalStateException.class, () -> owned.query(limits(100, BYTES, 1)));
        };
        require(owned.query(limits(100, BYTES, 1)).parentRestored(), "native parent restored");
        expect(IllegalStateException.class, () -> source.saved.consume(1));
        expect(IllegalStateException.class, () -> source.memory.get(ValueLayout.JAVA_BYTE, 0));
        long expired = source.token;
        owned.close();
        owned.close();
        expect(IllegalStateException.class, owned::description);
        try (var view = NativeQueryContext.open(expired)) {
            expect(IllegalStateException.class, () -> view.consume(1));
        }
        var marker = new RuntimeException("first host cause");
        var failingSource = new Source();
        failingSource.failure = marker;
        failingSource.overdraw = true;
        try (var owner = owner(failingSource)) {
            require(expect(RuntimeException.class, () -> owner.query(limits(100, BYTES, 3))) ==
                        marker,
                    "host cause identity survives quota refusal and nested frames");
            var foreign = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        owner.description();
                    } catch (Throwable failure) {
                        foreign.set(failure);
                    }
                })
                .join();
            require(foreign.get() instanceof WrongThreadException,
                    "foreign virtual thread refused");
        }
    }
    private static void resources() {
        var source = new Source();
        try (var owner = owner(source)) {
            require(owner.query(limits(0, BYTES, 1)).result().status() ==
                            MovementStatus.workLimit &&
                        source.calls == 0,
                    "no callback on exhausted dispatch grant");
        }
        try (var owner = new CallbackOwner(description(true), source, BigInteger.ZERO)) {
            require(owner.query(limits(100, BYTES, 1)).result().status() ==
                            MovementStatus.memoryLimit &&
                        source.calls == 0,
                    "no callback below structural conversion payload");
        }
        source.overdraw = true;
        try (var owner = owner(source)) {
            require(owner.query(limits(100, BYTES, 3)).result().status() ==
                            MovementStatus.workLimit &&
                        source.calls == 1,
                    "ignored credit refusal latches and stops dispatch");
        }
        source.overdraw = false;
        source.ignoredAllocation = true;
        try (var owner = owner(source)) {
            require(owner.query(limits(100, BYTES, 1)).result().status() ==
                        MovementStatus.memoryLimit,
                    "ignored scratch refusal latches");
        }
        source.ignoredAllocation = false;
        try (var owner = owner(source)) {
            require(owner.query(limits(100, BigInteger.ZERO, 1)).result().status() ==
                        MovementStatus.memoryLimit,
                    "zero caller scratch is literal and native allocation refusal is technical");
        }
    }
    private static void consumers() throws Exception {
        var baseline = CallbackBindings.liveReferences();
        for (int i = 0; i < 16; i++) {
            var source = new Source();
            try (var owner = owner(source)) {
                var report = owner.query(limits(1000, BYTES, 16));
                require(report.result().status() == MovementStatus.ready && source.calls == 16 &&
                            report.used().equals(number(48)) && report.parentRestored(),
                        "C++ polymorphic consumer shares credits and restores parent each time");
            }
        }
        require(CallbackBindings.liveReferences().equals(baseline),
                "no retained callback roots after close");
        var failure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var owner = owner(new Source())) {
                    Thread.sleep(1);
                    require(owner.query(limits(100, BYTES, 1)).result().status() ==
                                MovementStatus.ready,
                            "actual native callback on a virtual owner after suspension");
                } catch (Throwable error) {
                    failure.set(error);
                }
            })
            .join();
        require(failure.get() == null, "virtual owner callback: " + failure.get());
    }
    public static void main(String[] args) throws Exception {
        System.load(args[0]);
        switch (args[1]) {
        case "generation" -> generation();
        case "values" -> values();
        case "scopes" -> scopes();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("Generated native callback " + args[1] + " passed");
    }
}
