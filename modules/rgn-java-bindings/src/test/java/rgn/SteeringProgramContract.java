// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.motion.steering.Steering;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.Condition;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.Input;
import rgn.motion.steering.Steering.Issue;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.SupportCondition;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringProgram.Acquisition;
import rgn.motion.steering.SteeringProgram.Evaluation;
import rgn.motion.steering.SteeringProgram.Observation;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.State;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Revision;
import rgn.support.Status;

/** Five behavioral categories of the public facade, all backed by real native owners/calls. */
public final class SteeringProgramContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), TARGET = new Vec3(10, 0, 0);
    private static final Epoch EPOCH = new Epoch(new Revision(1, 1), 2);
    private static final SteeringRecipe.Limits RECIPE =
        new SteeringRecipe.Limits(128, 8192, 4096, 2048);
    private static final SteeringProgram.Limits SETUP = new SteeringProgram.Limits(
        new SteeringGuard.Limits(4, 32, 8), 8192, 5, 8192, 8192, 8192, 4096);
    private static final Steering.Limits USE = new Steering.Limits(3, 64, 8192, 8192, 8192, 4096);
    private static final CompositionSettings NO_SETTINGS =
        new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty());
    private SteeringProgramContract() {}
    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var steering = Steering.load(Path.of(args[0]));
        values(steering);
        distance(steering);
        acquisition();
        ownership();
        validity();
        resources();
        System.out.println("PASS program: values, acquisition, ownership, validity, resources");
    }
    static Input input(double speed, boolean support, Steering.Limits limits) {
        return new Input(new State(ZERO, new Vec3(speed, 0, 0),
                                   support ? OptionalLong.of(1) : OptionalLong.empty(), 0),
                         new Revision(5, 2), EPOCH, .25,
                         new Settings(10, 100, 0, 1, OptionalDouble.of(100), null, null,
                                      OptionalDouble.empty(), null),
                         limits);
    }
    private static void distance(Steering steering) {
        var condition = new Condition(SupportCondition.ANY, OptionalDouble.empty(),
                                      OptionalDouble.of(5));
        var guard = SteeringGuard.test(condition);
        try (var builder = SteeringProgram.builder(SETUP);
             var seek = recipe("rgn.seek"); var arrive = recipe("rgn.arrive");
             var program = builder.when(guard, arrive).otherwise(seek).build().program().orElseThrow()) {
            require(program.snapshot().branches().getFirst().guard().predicate().equals(condition),
                    "native snapshot preserves the distance predicate");
            var input = input(0, true, USE);
            var direct = SteeringGuard.selection(new SteeringGuard.Limits(1, 1, 1))
                             .when(guard, intent("rgn.arrive"))
                             .otherwise(intent("rgn.seek"));
            var flat = Steering.selection(1).when(condition, intent("rgn.arrive"))
                           .otherwise(intent("rgn.seek"));
            var calls = new AtomicInteger();
            SteeringProgram.ObservationSource source = selected -> {
                calls.incrementAndGet();
                return Observation.ready(intent(selected.recipe().linear().orElseThrow()));
            };
            for (var position : new Vec3[] {new Vec3(0, 3, 4), new Vec3(1, 3, 4)}) {
                var target = new SteeringGuard.Target(position, EPOCH);
                long expected = position.x() == 0 ? 0 : 1;
                ready(program.compose(input.withGuardTarget(target), source), expected,
                      "owned guard selects the same closed threshold as C++");
                var result = steering.composeGuards(input, direct.withGuardTarget(target));
                require(result.branch().orElseThrow() == expected &&
                            result.selected().preference().status() == Status.READY &&
                            steering.composeSelection(input, flat.withGuardTarget(target))
                                    .branch().orElseThrow() == expected,
                        "direct guards and flat conditions use the same native selector");
            }
            var stale = new SteeringGuard.Target(ZERO, new Epoch(EPOCH.frame(), EPOCH.time() - 1));
            var refused = program.compose(input.withGuardTarget(stale), source);
            require(refused.preference().preference().issue() == Issue.STALE_TARGET &&
                        refused.branch().isEmpty() && calls.get() == 2,
                    "stale reference is rejected before acquiring any recipe");
        }
    }
    static ExtendedComposition intent(String linear) {
        return new ExtendedComposition(
            new Composition(new Target(TARGET, null), null, null, null, null), linear, null, null,
            OptionalDouble.empty(), null, null, null, null, NO_SETTINGS);
    }
    private static SteeringGuard slow() {
        return SteeringGuard.test(new Condition(SupportCondition.ANY, OptionalDouble.of(.5)));
    }
    private static SteeringGuard supported() {
        return SteeringGuard.test(new Condition(SupportCondition.PRESENT, OptionalDouble.empty()));
    }
    private static SteeringRecipe recipe(String key) {
        return SteeringRecipe.builder(RECIPE).linear(key).build().recipe().orElseThrow();
    }
    private static SteeringProgram.Build build(SteeringProgram.Limits limits) {
        try (var builder = SteeringProgram.builder(limits)) {
            // Each source is closed BEFORE the terminal operation. Captures are real shared owners.
            try (var seek = recipe("rgn.seek")) {
                builder.when(slow(), seek);
            }
            try (var flee = recipe("rgn.flee")) {
                builder.when(SteeringGuard.all(supported(), SteeringGuard.not(slow())), flee);
            }
            try (var seek = recipe("rgn.seek")) {
                builder.otherwise(seek);
            }
            return builder.build();
        }
    }
    private static SteeringProgram open() {
        return build(SETUP).program().orElseThrow();
    }
    private static void ready(Evaluation value, long branch, String message) {
        require(value.preference().preference().status() == Status.READY &&
                    value.branch().orElseThrow() == branch && value.callbackFailure().isEmpty(),
                message + ": " + value);
    }
    private static void values(Steering steering) {
        try (var program = open()) {
            require(program.snapshot().nodes() == 5 && program.snapshot().choices() == 3 &&
                        program.snapshot().choice(1).linear().orElseThrow().equals("rgn.flee"),
                    "native-owned snapshot");
            for (int branch = 0; branch < 3; ++branch) {
                var request = input(branch == 0 ? 0 : 1, branch == 1, USE);
                var count = new AtomicInteger();
                var actual = program.compose(request, selected -> {
                    count.incrementAndGet();
                    require(selected.recipe().equals(program.snapshot().choice(selected.branch())),
                            "chosen axes");
                    require(selected.consume(2), "external work");
                    return Observation.ready(intent(null));
                });
                ready(actual, branch, "native order/fallback");
                var expected = steering.composeExtended(
                    request, intent(branch == 1 ? "rgn.flee" : "rgn.seek"));
                require(count.get() == 1 && actual.preference().preference().velocity().equals(
                                                expected.preference().velocity()),
                        "native parity");
            }
            var before = program.snapshot();
            try {
                before.branches().clear();
                throw new AssertionError("mutable snapshot");
            } catch (UnsupportedOperationException expected) {
            }
        }
        // Any/all/not are encoded data, with short-circuit/selection performed by the kernel.
        try (var builder = SteeringProgram.builder(SETUP); var seek = recipe("rgn.seek");
             var flee = recipe("rgn.flee")) {
            try (var program = builder.when(SteeringGuard.any(slow(), supported()), seek)
                                   .otherwise(flee)
                                   .build()
                                   .program()
                                   .orElseThrow()) {
                ready(program.compose(input(1, true, USE),
                                      selected -> Observation.ready(intent(null))),
                      0, "any");
                ready(program.compose(input(1, false, USE),
                                      selected -> Observation.ready(intent(null))),
                      1, "any fallback");
            }
        }
    }
    private static void acquisition() {
        try (var program = open()) {
            var request = input(0, false, USE);
            var refused = program.compose(request, selected -> {
                selected.consume(3);
                return Observation.refused(Status.STALE, Issue.STALE_TARGET);
            });
            require(refused.preference().preference().status() == Status.STALE &&
                        refused.preference().preference().issue() == Issue.STALE_TARGET &&
                        refused.branch().orElseThrow() == 0 &&
                        refused.preference().preference().velocity().isEmpty(),
                    "refusal before epoch retains branch");
            var noDebit = program.compose(
                request, selected -> Observation.refused(Status.STALE, Issue.STALE_TARGET));
            require(refused.preference().preference().work() ==
                        noDebit.preference().preference().work() + 3,
                    "refusal debit");
            var cause = new IllegalArgumentException("observation failed");
            var thrown = program.compose(request, selected -> {
                selected.consume(4);
                throw cause;
            });
            require(thrown.preference().preference().status() == Status.CALLBACK_FAILURE &&
                        thrown.callbackFailure().orElseThrow() == cause &&
                        thrown.branch().orElseThrow() == 0,
                    "contained exception");
            var noExceptionDebit = program.compose(request, selected -> { throw cause; });
            require(thrown.preference().preference().work() ==
                        noExceptionDebit.preference().preference().work() + 4,
                    "exception debit");
            var overdraw = program.compose(request, selected -> {
                require(!selected.consume(selected.remainingWork() + 1), "overdraw refused");
                require(!selected.consume(0) && selected.remainingWork() == 0, "sticky overdraw");
                return Observation.ready(intent(null));
            });
            require(overdraw.preference().preference().status() == Status.WORK_LIMIT &&
                        overdraw.preference().preference().work() ==
                            noDebit.preference().preference().work() &&
                        overdraw.preference().preference().velocity().isEmpty(),
                    "ignored overspend poisons native grant");
            var allocation = new OutOfMemoryError("declared host allocation failure");
            var exhausted = program.compose(request, selected -> {
                selected.consume(1);
                throw allocation;
            });
            require(exhausted.preference().preference().status() == Status.ALLOCATION_FAILURE &&
                        exhausted.callbackFailure().orElseThrow() == allocation,
                    "allocation contained");
            var invalidDebit = program.compose(request, selected -> {
                selected.consume(-1);
                return Observation.ready(intent(null));
            });
            require(invalidDebit.preference().preference().status() == Status.WORK_LIMIT,
                    "negative debit cannot refund");
        }
    }
    private static void ownership() throws Exception {
        var program = open();
        var snapshot = program.snapshot();
        var captured = new AtomicReference<Acquisition>();
        var threadFailure = new AtomicReference<Throwable>();
        ready(program.compose(input(0, false, USE), selected -> {
            captured.set(selected);
            var other = new Thread(() -> {
                try {
                    expectWrongThread(selected::remainingWork);
                    expectWrongThread(program::close);
                    expectWrongThread(
                        ()
                            -> program.compose(input(0, false, USE),
                                               request -> Observation.ready(intent(null))));
                } catch (Throwable thrown) {
                    threadFailure.set(thrown);
                }
            });
            other.start();
            try {
                other.join();
            } catch (InterruptedException interrupted) {
                throw new AssertionError(interrupted);
            }
            require(
                program.compose(input(0, false, USE), request -> Observation.ready(intent(null)))
                        .preference()
                        .preference()
                        .status() == Status.REENTRANT,
                "reentrant compose refused");
            try {
                program.close();
                throw new AssertionError("close while borrowed");
            } catch (ExecutionException expected) {
                require(expected.status() == Status.REENTRANT, "close reentrance");
            }
            return Observation.ready(intent(null));
        }), 0, "outer owner preserved");
        if (threadFailure.get() != null)
            throw new AssertionError(threadFailure.get());
        expectClosed(captured.get()::recipe);
        expectClosed(() -> captured.get().consume(0));
        long handleBytes = program.report().handleBytes();
        try {
            program.share(handleBytes - 1);
            throw new AssertionError("share wire cap ignored");
        } catch (ExecutionException expected) {
            require(expected.status() == Status.MEMORY_LIMIT, "public share refusal");
        }
        try (var shared = program.share(handleBytes)) {
            program.close();
            program.close();
            require(program.snapshot() == snapshot && shared.snapshot() == snapshot,
                    "snapshot survives close/share");
            expectClosed(()
                             -> program.compose(input(0, false, USE),
                                                selected -> Observation.ready(intent(null))));
            ready(shared.compose(input(0, false, USE), selected -> Observation.ready(intent(null))),
                  0, "independent shared owner");
        }
        try (var builder = SteeringProgram.builder(SETUP); var seek = recipe("rgn.seek")) {
            builder.otherwise(seek);
            builder.close();
            builder.close();
            expectClosed(builder::build);
        }
        // Failed Create during an outer native call must not strand already captured recipes.
        try (var owner = open(); var builder = SteeringProgram.builder(SETUP);
             var seek = recipe("rgn.seek")) {
            builder.otherwise(seek);
            ready(owner.compose(input(0, false, USE), selected -> {
                require(builder.build().report().status() == Status.REENTRANT,
                        "reentrant setup refused");
                try {
                    builder.close();
                    throw new AssertionError("reentrant capture retirement");
                } catch (ExecutionException expected) {
                    require(expected.status() == Status.REENTRANT, "capture retained");
                }
                return Observation.ready(intent(null));
            }), 0, "capture retirement deferred explicitly");
            builder.close();
        }
    }
    private static void validity() {
        try (var program = open()) {
            var mismatch = program.compose(input(0, false, USE),
                                           selected -> Observation.ready(intent("rgn.flee")));
            require(mismatch.preference().preference().status() == Status.INVALID &&
                        mismatch.branch().orElseThrow() == 0 &&
                        mismatch.preference().preference().velocity().isEmpty(),
                    "recipe enforced");
            var unknownPair = program.compose(
                input(0, false, USE),
                selected -> Observation.refused(Status.COLLISION, Issue.STALE_TARGET));
            require(unknownPair.preference().preference().status() == Status.INVALID &&
                        unknownPair.callbackFailure().isEmpty(),
                    "no invented status pairs");
            var missing = program.compose(
                input(0, false, USE), selected -> new Observation(Status.READY, Issue.NONE, null));
            require(missing.preference().preference().status() == Status.INVALID &&
                        missing.callbackFailure().isEmpty(),
                    "no fabricated empty target");
            var nullResult = program.compose(input(0, false, USE), selected -> null);
            require(nullResult.preference().preference().status() == Status.CALLBACK_FAILURE &&
                        nullResult.callbackFailure().orElseThrow() instanceof NullPointerException,
                    "null callback result contained");
        }
        try (var builder = SteeringProgram.builder(SETUP); var seek = recipe("rgn.seek")) {
            var invalid = SteeringGuard.test(
                new Condition(SupportCondition.ANY, OptionalDouble.of(Double.NaN)));
            var result = builder.when(invalid, seek).otherwise(seek).build();
            require(result.program().isEmpty() && result.report().status() == Status.INVALID,
                    "native guard validation");
        }
        try (var builder = SteeringProgram.builder(SETUP)) {
            require(builder.build().report().status() == Status.INVALID,
                    "explicit fallback required");
            expectClosed(builder::build);
        }
    }
    private static SteeringProgram.Limits limits(long guards, long bytes, long conversion,
                                                 long wire, long work) {
        return new SteeringProgram.Limits(SETUP.guards(), guards, SETUP.maximumChoices(), bytes,
                                          conversion, wire, work);
    }
    private static void resources() {
        var baseline = build(SETUP);
        var measured = baseline.report();
        baseline.program().orElseThrow().close();
        var exact =
            build(limits(measured.guardPeakBytes(), measured.programPeakBytes(),
                         measured.conversionPeakBytes(), measured.wireBytes(), measured.work()));
        try (var program = exact.program().orElseThrow()) {
            var acquired = program.compose(input(0, false, USE), selected -> {
                selected.consume(2);
                return Observation.ready(intent(null));
            });
            var value = acquired.preference().preference();
            // Metadata is copied only on demand, and a caught refusal cannot relax its cap.
            var read = program.compose(input(0, false, USE), selected -> {
                var axes = selected.recipe();
                require(selected.recipe() == axes, "chosen axes copied once within scope");
                require(axes.linear().orElseThrow().equals("rgn.seek"),
                        "actual selected native key");
                return Observation.ready(intent(null));
            });
            var noRead =
                program.compose(input(0, false, USE), selected -> Observation.ready(intent(null)));
            require(read.preference().preference().wireBytes() ==
                        noRead.preference().preference().wireBytes() +
                            NativeRegistry.choiceControls().recipeBytes() + "rgn.seek".length(),
                    "only the chosen axes and key enter logical wire cap");
            var metadataCap = new Steering.Limits(3, 7, 8192, 8192, 8192, 4096);
            var refusedMetadata = program.compose(input(0, false, metadataCap), selected -> {
                selected.consume(2);
                try {
                    selected.recipe();
                    throw new AssertionError("metadata cap ignored");
                } catch (RuntimeException expected) {
                }
                return Observation.ready(intent(null));
            });
            var expectedRefusal =
                program.compose(input(0, false, USE),
                                selected -> Observation.refused(Status.MEMORY_LIMIT, Issue.NONE));
            require(expectedRefusal.preference().preference().status() == Status.MEMORY_LIMIT &&
                        refusedMetadata.preference().preference().status() == Status.MEMORY_LIMIT &&
                        refusedMetadata.preference().preference().velocity().isEmpty() &&
                        refusedMetadata.preference().preference().work() ==
                            expectedRefusal.preference().preference().work() + 2,
                    "ignored metadata refusal remains latched and debited");

            var exactUse =
                new Steering.Limits(3, 64, value.wireBytes(), value.conversionPeakBytes(),
                                    value.scratchPeakBytes(), value.work());
            ready(program.compose(input(0, false, exactUse), selected -> {
                selected.consume(2);
                return Observation.ready(intent(null));
            }), 0, "exact runtime");
            var lessWork =
                new Steering.Limits(3, 64, value.wireBytes(), value.conversionPeakBytes(),
                                    value.scratchPeakBytes(), value.work() - 1);
            require(program.compose(input(0, false, lessWork),
                                    selected -> {
                                        selected.consume(2);
                                        return Observation.ready(intent(null));
                                    })
                            .preference()
                            .preference()
                            .status() == Status.WORK_LIMIT,
                    "one less runtime credit");
            var lessWire =
                new Steering.Limits(3, 64, value.wireBytes() - 1, value.conversionPeakBytes(),
                                    value.scratchPeakBytes(), value.work());
            require(program.compose(input(0, false, lessWire),
                                    selected -> {
                                        selected.consume(2);
                                        return Observation.ready(intent(null));
                                    })
                            .preference()
                            .preference()
                            .status() == Status.MEMORY_LIMIT,
                    "one less runtime wire byte");
        }
        refused(build(limits(8192, 8192, 8192, 8192, measured.work() - 1)), Status.WORK_LIMIT,
                "one less setup credit");
        refused(build(limits(measured.guardPeakBytes() - 1, 8192, 8192, 8192, 4096)),
                Status.MEMORY_LIMIT, "guard payload cap");
        refused(build(limits(8192, measured.programPeakBytes() - 1, 8192, 8192, 4096)),
                Status.MEMORY_LIMIT, "program payload cap");
        refused(build(limits(8192, 8192, measured.conversionPeakBytes() - 1, 8192, 4096)),
                Status.MEMORY_LIMIT, "conversion cap");
        refused(build(limits(8192, 8192, 8192, measured.wireBytes() - 1, 4096)),
                Status.MEMORY_LIMIT, "setup wire cap");
        refused(build(limits(8192, 8192, 8192, 7, 4096)), Status.MEMORY_LIMIT, "capture wire cap");
        var noChoices = new SteeringProgram.Limits(SETUP.guards(), 8192, 0, 8192, 8192, 8192, 4096);
        refused(build(noChoices), Status.MEMORY_LIMIT, "choice cap and sticky first failure");
        var noDepth = new SteeringProgram.Limits(new SteeringGuard.Limits(4, 32, 0), 8192, 5, 8192,
                                                 8192, 8192, 4096);
        refused(build(noDepth), Status.MEMORY_LIMIT, "guard depth cap");
        refused(build(limits(8192, 8192, 8192, 8192, 0)), Status.WORK_LIMIT, "zero setup credits");
        // Empty forests still own a quota-backed native storage/control block.
        var noNodes = new SteeringProgram.Limits(new SteeringGuard.Limits(0, 0, 0), 8192, 1, 8192,
                                                 0, 4096, 4096);
        try (var builder = SteeringProgram.builder(noNodes); var seek = recipe("rgn.seek");
             var fallback = builder.otherwise(seek).build().program().orElseThrow()) {
            ready(
                fallback.compose(input(1, false, USE), selected -> Observation.ready(intent(null))),
                0, "zero guard fallback");
        }
        System.out.println("program setup " + measured);
    }
    private static void refused(SteeringProgram.Build result, Status status, String message) {
        require(result.program().isEmpty() && result.report().status() == status,
                message + ": " + result.report());
    }
    private static void expectClosed(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("invalid scope accepted");
        } catch (IllegalStateException expected) {
        }
    }
    private static void expectWrongThread(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("foreign thread admitted");
        } catch (WrongThreadException expected) {
        } catch (ExecutionException expected) {
            require(expected.status() == Status.WRONG_THREAD, "typed foreign-thread refusal");
        }
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
