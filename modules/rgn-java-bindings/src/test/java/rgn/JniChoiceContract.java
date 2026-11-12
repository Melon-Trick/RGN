// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeChoice.Branch;
import rgn.internal.jni.motion.steering.NativeChoice.InspectionLimits;
import rgn.internal.jni.motion.steering.NativeChoice.ProgramLimits;
import rgn.internal.jni.motion.steering.NativeChoice.RecipeLimits;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering.Condition;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.SupportCondition;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.movement.State;
import rgn.support.Status;

/** Native recipe/program owners and guard selector. No test native factory or C transport. */
public final class JniChoiceContract {
    private static final long BYTES = 2097152, WORK = 1000000;
    private static final RecipeLimits RECIPE = new RecipeLimits(1024, BYTES, BYTES, WORK, BYTES);
    private static final ProgramLimits PROGRAM =
        new ProgramLimits(16, 8192, 4096, BYTES, 17, BYTES, BYTES, WORK, BYTES);
    private static final InspectionLimits INSPECT = new InspectionLimits(65536, 8192, 17, WORK);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> kind, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (kind.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + kind.getSimpleName());
    }
    private static Axes axes(String radial, String linear, String facing) {
        return new Axes(Optional.ofNullable(radial), Optional.empty(), Optional.ofNullable(linear),
                        Optional.empty(), Optional.ofNullable(facing), Optional.empty(), false);
    }
    private static NativeChoice recipe(Axes input) {
        var built = NativeChoice.builtinRecipe(input, RECIPE);
        require(built.report().status() == Status.READY, "recipe " + built.report());
        return built.choice().orElseThrow();
    }
    private static NativeChoice moving() {
        return recipe(axes("rgn.maintain-range", null, "rgn.face-target"));
    }
    private static NativeChoice stopped() { return recipe(axes(null, "rgn.stop", null)); }
    private static SteeringGuard test(SupportCondition support, Double maximumSpeed) {
        return SteeringGuard.test(new Condition(support, maximumSpeed == null
                                                             ? OptionalDouble.empty()
                                                             : OptionalDouble.of(maximumSpeed)));
    }
    private static SteeringGuard first() {
        return SteeringGuard.all(test(SupportCondition.PRESENT, null),
                                 test(SupportCondition.ANY, 1.0));
    }
    private static SteeringGuard second() {
        return SteeringGuard.any(test(SupportCondition.ABSENT, null),
                                 SteeringGuard.not(test(SupportCondition.ANY, 3.0)));
    }
    private static State state(boolean support, double speed) {
        return new State(new Vec3(0, 0, 0), new Vec3(speed, 0, 0),
                         support ? OptionalLong.of(Long.MIN_VALUE + 9) : OptionalLong.empty(), 42);
    }
    private static NativeChoice program(List<Branch> branches, NativeChoice fallback) {
        var built = NativeChoice.program(branches, fallback, PROGRAM);
        require(built.report().status() == Status.READY, "program " + built.report());
        return built.choice().orElseThrow();
    }
    private static void composition() {
        var full =
            new Axes(Optional.of("rgn.maintain-range"), Optional.of("rgn.strafe"), Optional.empty(),
                     Optional.empty(), Optional.of("rgn.face-target"), Optional.empty(), false);
        try (var source = recipe(full)) {
            var snapshot = source.inspect(INSPECT).snapshot().orElseThrow();
            require(snapshot.kind() == NativeChoice.Kind.RECIPE &&
                        snapshot.choices().equals(List.of(full)) && snapshot.nodes().isEmpty(),
                    "all recipe axes copied");
            expect(UnsupportedOperationException.class, () -> snapshot.choices().clear());
        }
        for (var input : List.of(
                 new Axes(Optional.empty(), Optional.empty(), Optional.empty(),
                          Optional.of("rgn.maintain-plane"), Optional.empty(), Optional.empty(),
                          false),
                 new Axes(Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
                          Optional.empty(), Optional.of("rgn.move-velocity"), false),
                 new Axes(Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
                          Optional.empty(), Optional.empty(), true))) {
            try (var source = recipe(input)) {
                require(
                    source.inspect(INSPECT).snapshot().orElseThrow().choices().getFirst().equals(
                        input),
                    "other axis roles preserved");
            }
        }
        try (var active = moving(); var fallback = stopped()) {
            var rows = new ArrayList<>(
                List.of(new Branch(first(), active), new Branch(second(), fallback)));
            try (var source = program(rows, fallback)) {
                rows.clear();
                var inspected = source.inspect(INSPECT).snapshot().orElseThrow();
                require(inspected.kind() == NativeChoice.Kind.PROGRAM &&
                            inspected.conditions() == 2 && inspected.choices().size() == 3 &&
                            inspected.nodes().size() == 7,
                        "native forest and fallback");
                var nodes = inspected.nodes();
                require(
                    nodes.get(0).kind() == SteeringGuard.Kind.ALL && nodes.get(0).parent() == 0 &&
                        nodes.get(0).end() == 3 && nodes.get(3).kind() == SteeringGuard.Kind.ANY &&
                        nodes.get(3).parent() == 3 && nodes.get(3).end() == 7 &&
                        nodes.get(5).kind() == SteeringGuard.Kind.NOT && nodes.get(6).parent() == 5,
                    "canonical preorder parent/end");
                require(nodes.get(2).predicate().orElseThrow().maximumSpeed().orElseThrow() == 1,
                        "predicate values copied");
                expect(UnsupportedOperationException.class, () -> inspected.nodes().clear());
            }
        }
    }
    private static void contracts() {
        var unknown =
            NativeChoice.builtinRecipe(axes("host.unknown\u0000\ud83d\ude80", null, null), RECIPE);
        require(unknown.report().status() == Status.UNSUPPORTED &&
                    unknown.report().issue() == Issue.UNKNOWN_STRATEGY &&
                    unknown.choice().isEmpty(),
                "unknown key not inferred as builtin");
        var malformed = NativeChoice.builtinRecipe(axes("bad\ud800", null, null), RECIPE);
        require(malformed.report().status() == Status.INVALID &&
                    malformed.report().statistics().recipe().isEmpty(),
                "malformed UTF-16, native phase not falsely measured");
        var wrongAxis = NativeChoice.builtinRecipe(axes("rgn.face-target", null, null), RECIPE);
        require(wrongAxis.report().issue() == Issue.INCOMPATIBLE_AXIS &&
                    wrongAxis.choice().isEmpty(),
                "actual registry axis validation");
        var conflicting =
            new Axes(Optional.empty(), Optional.empty(), Optional.empty(),
                     Optional.of("rgn.maintain-plane"), Optional.empty(), Optional.empty(), true);
        require(NativeChoice.builtinRecipe(conflicting, RECIPE).report().issue() ==
                    Issue.INCOMPATIBLE_AXIS,
                "normal position/rate conflict");
        try (var active = moving(); var fallback = stopped()) {
            var invalid = NativeChoice.program(
                List.of(new Branch(test(SupportCondition.ANY, -1.0), active)), fallback, PROGRAM);
            require(invalid.report().status() == Status.INVALID && invalid.choice().isEmpty(),
                    "native predicate validation");
            try (var existing = program(List.of(new Branch(first(), active)), fallback)) {
                require(NativeChoice.program(List.of(), existing, PROGRAM).report().status() ==
                            Status.INVALID,
                        "program is not silently used as recipe");
            }
            var empty = NativeChoice.program(List.of(), fallback, PROGRAM);
            require(empty.report().status() == Status.READY, "explicit fallback-only program");
            try (var source = empty.choice().orElseThrow()) {
                require(source.select(state(false, 5), WORK).branch().orElseThrow() == 0,
                        "fallback-only selection");
            }
            var cause = new IllegalStateException("choice producer");
            var broken = new AbstractList<Branch>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Branch get(int index) {
                    throw cause;
                }
            };
            try {
                NativeChoice.program(broken, fallback, PROGRAM);
                throw new AssertionError("missing error");
            } catch (IllegalStateException error) {
                require(error == cause, "original exception identity through local frame");
            }
            var missing = new AbstractList<Branch>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Branch get(int index) {
                    return null;
                }
            };
            expect(NullPointerException.class,
                   () -> NativeChoice.program(missing, fallback, PROGRAM));
            var negative = new AbstractList<Branch>() {
                @Override
                public int size() {
                    return -1;
                }
                @Override
                public Branch get(int index) {
                    throw new AssertionError("negative size reached element");
                }
            };
            require(NativeChoice.program(negative, fallback, PROGRAM).report().status() ==
                        Status.INVALID,
                    "negative count before allocation");
        }
    }
    private static void ownership() throws Exception {
        var active = moving();
        var fallback = stopped();
        var source = program(List.of(new Branch(first(), active)), fallback);
        var shared =
            source.share(source.report().statistics().handleBytes()).choice().orElseThrow();
        active.close();
        fallback.close();
        source.close();
        source.close();
        try (shared) {
            require(shared.inspect(INSPECT)
                        .snapshot()
                        .orElseThrow()
                        .choices()
                        .getFirst()
                        .radial()
                        .orElseThrow()
                        .equals("rgn.maintain-range"),
                    "captures survive every source owner");
            var error = new AtomicReference<Throwable>();
            Thread.ofPlatform()
                .start(() -> {
                    try {
                        shared.report();
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                })
                .join();
            require(error.get() instanceof WrongThreadException, "Java Thread confinement");
        }
        expect(IllegalStateException.class, shared::report);
        try (var first = moving(); var last = stopped()) {
            var rows = new AbstractList<Branch>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Branch get(int index) {
                    expect(IllegalStateException.class, first::close);
                    expect(IllegalStateException.class, last::close);
                    return new Branch(first(), first);
                }
            };
            try (var result = program(rows, last)) {
                require(result.select(state(true, .5), WORK).branch().orElseThrow() == 0,
                        "reentrant source closes refused");
            }
        }
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var a = moving(); var b = stopped();
                     var p = program(List.of(new Branch(first(), a)), b)) {
                    Thread.sleep(1);
                    require(p.select(state(true, .5), WORK).status() == Status.READY,
                            "virtual-thread selection");
                } catch (Throwable error) {
                    virtualFailure.set(error);
                }
            })
            .join();
        require(virtualFailure.get() == null, "virtual owner " + virtualFailure.get());
    }
    private static void resources() {
        var input = axes("rgn.maintain-range", null, "rgn.face-target");
        NativeChoice.Statistics measured;
        try (var source = recipe(input)) {
            measured = source.report().statistics();
        }
        var exact = new RecipeLimits(1024, measured.recipe().orElseThrow().peakBytes(),
                                     measured.conversionPeakBytes(), measured.work(),
                                     measured.handleBytes());
        try (var fitted = NativeChoice.builtinRecipe(input, exact).choice().orElseThrow()) {
            var read = fitted.inspect(INSPECT);
            var totalKeys = "rgn.maintain-range".length() + "rgn.face-target".length();
            require(fitted.inspect(new InspectionLimits(totalKeys, 0, 1, read.work())).status() ==
                        Status.READY,
                    "exact copied-key/work inspection caps");
            require(fitted.inspect(new InspectionLimits(totalKeys - 1, 0, 1, WORK))
                        .snapshot()
                        .isEmpty(),
                    "aggregate inspection keys");
            require(fitted.share(measured.handleBytes() - 1).choice().isEmpty(),
                    "peer one byte short");
        }
        for (var limits :
             List.of(new RecipeLimits(1024, exact.maximumBytes() - 1, BYTES, WORK, BYTES),
                     new RecipeLimits(1024, BYTES, exact.conversionBytes() - 1, WORK, BYTES),
                     new RecipeLimits(1024, BYTES, BYTES, WORK, exact.maximumHandleBytes() - 1))) {
            var failed = NativeChoice.builtinRecipe(input, limits);
            require(failed.report().status() == Status.MEMORY_LIMIT && failed.choice().isEmpty(),
                    "one byte short " + failed.report());
        }
        var noWork =
            NativeChoice.builtinRecipe(input, new RecipeLimits(1024, BYTES, BYTES, 0, BYTES));
        require(noWork.report().status() == Status.WORK_LIMIT &&
                    noWork.report().statistics().conversionPeakBytes() == 0 &&
                    noWork.report().statistics().recipe().isEmpty(),
                "zero work before payload/conversion");
        require(NativeChoice
                        .builtinRecipe(
                            input, new RecipeLimits(1024, BYTES, BYTES, exact.work() - 1, BYTES))
                        .report()
                        .status() == Status.WORK_LIMIT,
                "recipe one credit short");
        try (var active = moving(); var fallback = stopped()) {
            var rows = List.of(new Branch(first(), active));
            var visited = new boolean[1];
            var lateProducer = new AbstractList<Branch>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public Branch get(int index) {
                    visited[0] = true;
                    return rows.get(index);
                }
            };
            var firstFailure = NativeChoice.program(
                lateProducer, fallback, new ProgramLimits(1, 3, 2, 0, 2, BYTES, BYTES, 3, BYTES));
            require(firstFailure.report().status() == Status.MEMORY_LIMIT &&
                        firstFailure.choice().isEmpty() && !visited[0],
                    "native memory refusal precedes later conversion/work/producer");

            NativeChoice.Statistics usage;
            try (var source = program(rows, fallback)) {
                usage = source.report().statistics();
            }
            var fitted =
                new ProgramLimits(1, 3, 2, usage.guards().orElseThrow().peakBytes(), 2,
                                  usage.program().orElseThrow().peakBytes(),
                                  usage.conversionPeakBytes(), usage.work(), usage.handleBytes());
            try (var source = NativeChoice.program(rows, fallback, fitted).choice().orElseThrow()) {
                require(
                    source.inspect(new InspectionLimits(65536, 2, 2, WORK)).snapshot().isEmpty(),
                    "node output cap");
                require(
                    source.inspect(new InspectionLimits(65536, 3, 1, WORK)).snapshot().isEmpty(),
                    "fallback included in output choice cap");
            }
            for (var limits :
                 List.of(new ProgramLimits(1, 3, 2, fitted.guardBytes() - 1, 2, BYTES, BYTES, WORK,
                                           BYTES),
                         new ProgramLimits(1, 3, 2, BYTES, 2, fitted.programBytes() - 1, BYTES,
                                           WORK, BYTES),
                         new ProgramLimits(1, 3, 2, BYTES, 2, BYTES, fitted.conversionBytes() - 1,
                                           WORK, BYTES))) {
                var failed = NativeChoice.program(rows, fallback, limits);
                require(failed.report().status() == Status.MEMORY_LIMIT &&
                            failed.choice().isEmpty(),
                        "program byte cap " + failed.report());
            }
            require(
                NativeChoice
                        .program(rows, fallback,
                                 new ProgramLimits(1, 3, 1, BYTES, 2, BYTES, BYTES, WORK, BYTES))
                        .report()
                        .issue() == Issue.TERM_LIMIT,
                "depth cap before traversal allocation");
            require(
                NativeChoice
                        .program(rows, fallback,
                                 new ProgramLimits(1, 2, 2, BYTES, 2, BYTES, BYTES, WORK, BYTES))
                        .report()
                        .issue() == Issue.TERM_LIMIT,
                "node occurrence cap");
            require(
                NativeChoice
                        .program(rows, fallback,
                                 new ProgramLimits(1, 2, 2, BYTES, 2, BYTES, BYTES, WORK, BYTES))
                        .report()
                        .status() == Status.MEMORY_LIMIT,
                "native term limit keeps public memory-limit status");

            require(NativeChoice
                            .program(rows, fallback,
                                     new ProgramLimits(1, 3, 2, BYTES, 2, BYTES, BYTES,
                                                       usage.work() - 1, BYTES))
                            .report()
                            .status() == Status.WORK_LIMIT,
                    "program one credit short");
        }
    }
    private static void consumers() {
        var active = moving();
        var fallback = stopped();
        var source =
            program(List.of(new Branch(first(), active), new Branch(second(), fallback)), fallback);
        active.close();
        fallback.close();
        try (source) {
            require(source.select(state(true, .5), WORK).branch().orElseThrow() == 0,
                    "ALL selected");
            require(source.select(state(true, 2), WORK).branch().orElseThrow() == 2,
                    "explicit fallback");
            require(source.select(state(true, 4), WORK).branch().orElseThrow() == 1,
                    "ANY/NOT selected");
            require(source.select(state(false, 2), WORK).branch().orElseThrow() == 1,
                    "support predicate");
            var refused = source.select(state(true, .5), 0);
            require(refused.status() == Status.WORK_LIMIT && refused.branch().isEmpty(),
                    "no hidden evaluation grant");
            require(source.select(state(true, Double.NaN), WORK).status() == Status.INVALID,
                    "invalid observed speed refused");
        }
        var deep = test(SupportCondition.ANY, 1.0);
        for (int index = 0; index < 1500; ++index)
            deep = SteeringGuard.not(deep);
        try (var deepActive = moving(); var deepFallback = stopped();
             var program = program(List.of(new Branch(deep, deepActive)), deepFallback)) {
            require(program.inspect(INSPECT).snapshot().orElseThrow().nodes().size() == 1501,
                    "deep guard kept without native recursion");
            require(program.select(state(false, .5), WORK).branch().orElseThrow() == 0,
                    "deep guard actual native evaluation");
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException("Unknown choice category");
        }
        System.out.println("PASS JNI choice " + args[1]);
    }
}
