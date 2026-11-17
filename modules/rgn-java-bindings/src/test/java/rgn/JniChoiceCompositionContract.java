// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry.Axis;
import rgn.movement.State;
import rgn.navigation.configuration.NavigationSections;
import rgn.support.Status;
import rgn.support.Revision;

/** Actual independent recipe/program binding and native steering, without a profile. */
public final class JniChoiceCompositionContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final Steering.CompositionSettings COMPOSITION =
        new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty());
    private static final NativeRegistry.Limits LIMITS =
        new NativeRegistry.Limits(16, 4096, BYTES, BYTES, WORK);
    private static NativeRegistry registry() {
        return NativeRegistry
            .create(new NativeRegistry.Setup(16, 4096, BYTES, BYTES, BYTES, WORK, BYTES))
            .registry()
            .orElseThrow();
    }
    private static SteeringRecipe.Axes axes(String key) {
        return new SteeringRecipe.Axes(Optional.empty(), Optional.empty(), Optional.of(key),
                                       Optional.empty(), Optional.empty(), Optional.empty(), false);
    }
    private static NativeChoice recipe(String key) {
        return NativeChoice
            .builtinRecipe(axes(key),
                           new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    private static NativeChoice program(NativeChoice active, NativeChoice fallback) {
        var guard = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty()));
        return NativeChoice
            .program(List.of(new NativeChoice.Branch(guard, active)), fallback,
                     new NativeChoice.ProgramLimits(8, 16, 16, BYTES, 8, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    private static NativeRegistry.Input input(boolean support) {
        return new NativeRegistry.Input(
            new State(new Vec3(0, 0, 0), new Vec3(0, 0, 0),
                      support ? OptionalLong.of(1) : OptionalLong.empty(), 42),
            .1, Optional.empty(),
            new NavigationSections.SteeringSettings(
                new Steering.Settings(4, 100, 0, 2, OptionalDouble.empty(), null, null,
                                      OptionalDouble.empty(), null),
                16, BYTES, COMPOSITION, Optional.empty()));
    }
    private static Steering.ExtendedComposition composition(String key) {
        return new Steering.ExtendedComposition(
            new Steering.Composition(new Steering.Target(new Vec3(10, 0, 0), null), null, null,
                                     null, null),
            key, null, null, OptionalDouble.empty(), null, null, null, null, COMPOSITION);
    }
    private static NativeRegistry.Limits limits(long work, long keys, long entries,
                                                long conversion) {
        return new NativeRegistry.Limits(entries, keys, conversion, BYTES, work);
    }
    private static void require(boolean valid, String message) {
        if (!valid)
            throw new AssertionError(message);
    }
    private static void ready(NativeRegistry.Evaluation value) {
        require(value.status() == Status.READY && value.failure().isEmpty(), "ready " + value);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static void composition() {
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback)) {
            var direct = registry.compose(active, input(true), composition(null), LIMITS);
            ready(direct);
            require(direct.velocity().orElseThrow().x() > 0 && direct.branch().isEmpty(),
                    "real independent recipe preference");
            for (boolean supported : new boolean[] {true, false}) {
                var calls = new AtomicInteger();
                var value = registry.compose(program, input(supported), acquisition -> {
                    calls.incrementAndGet();
                    require(acquisition.branch() == (supported ? 0 : 1),
                            "native guard/fallback selection");
                    var metadata = acquisition.recipe();
                    require(metadata == acquisition.recipe() &&
                                metadata.linear().orElseThrow().equals(supported ? "rgn.seek"
                                                                                 : "rgn.stop"),
                            "one cached selected snapshot");
                    return SteeringProgram.Observation.ready(composition(null));
                }, LIMITS, BYTES);
                ready(value);
                require(calls.get() == 1 && value.branch().orElseThrow() == (supported ? 0 : 1),
                        "one acquisition only");
                require(supported ? value.velocity().orElseThrow().x() > 0
                                  : value.velocity().orElseThrow().equals(new Vec3(0, 0, 0)),
                        "real branch-specific result");
            }
            var original = input(true);
            var settings = original.settings();
            var revision = new Revision(72, 3);
            var publicInput =
                new NativeRegistry.Input(original.observed(), original.interval(), original.epoch(),
                                         new NavigationSections.SteeringSettings(
                                             settings.settings(), 1, settings.scratchBytes(),
                                             new Steering.CompositionSettings(
                                                 OptionalDouble.empty(), OptionalDouble.empty()),
                                             settings.spring()),
                                         Optional.of(revision), true);
            var publicResult = registry.compose(
                program, publicInput,
                acquisition
                -> SteeringProgram.Observation.ready(composition(null)),
                new NativeRegistry.Limits(Long.MAX_VALUE, 4096, BYTES, BYTES, WORK, BYTES), BYTES);
            ready(publicResult);
            require(
                publicResult.branch().orElseThrow() == 0 &&
                    publicResult.configuration().orElseThrow().equals(revision) &&
                    publicResult.inputBytes() > 0,
                "selected observation owns composition settings, unrelated choices do not spend term capacity");
        }
    }
    private static void contracts() {
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback)) {
            require(registry.compose(program, input(true), composition(null), LIMITS).status() ==
                        Status.INVALID,
                    "program cannot masquerade as recipe");
            var calls = new AtomicInteger();
            SteeringProgram.ObservationSource source = a -> {
                calls.incrementAndGet();
                return SteeringProgram.Observation.ready(composition(null));
            };
            require(registry.compose(active, input(true), source, LIMITS, BYTES).status() ==
                            Status.INVALID &&
                        calls.get() == 0,
                    "recipe cannot masquerade as program");
            var normal = input(true);
            var invalid = new NativeRegistry.Input(normal.observed(), Double.NaN, normal.epoch(),
                                                   normal.settings());
            require(registry.compose(program, invalid, source, LIMITS, BYTES).status() ==
                            Status.INVALID &&
                        calls.get() == 0,
                    "bad scalar refuses before host callback");
            var missing = registry.compose(program, input(true), a -> {
                calls.incrementAndGet();
                return SteeringProgram.Observation.refused(Status.MISSING_DATA,
                                                           Steering.Issue.MISSING_TARGET_MOTION);
            }, LIMITS, BYTES);
            require(missing.status() == Status.MISSING_DATA &&
                        missing.branch().orElseThrow() == 0 && calls.get() == 1 &&
                        missing.velocity().isEmpty(),
                    "selected refusal never retries fallback");
            var mismatch = registry.compose(
                program, input(true),
                a -> SteeringProgram.Observation.ready(composition("rgn.stop")), LIMITS, BYTES);
            require(mismatch.status() != Status.READY && mismatch.branch().orElseThrow() == 0,
                    "response cannot replace selected recipe role");
            var failure = new IllegalArgumentException("selected source failure");
            var thrown =
                registry.compose(program, input(true), a -> { throw failure; }, LIMITS, BYTES);
            require(thrown.status() == Status.CALLBACK_FAILURE &&
                        thrown.failure().orElseThrow() == failure &&
                        thrown.branch().orElseThrow() == 0,
                    "first callback cause and branch preserved");
            var absent = registry.compose(program, input(true), a -> null, LIMITS, BYTES);
            require(absent.failure().orElseThrow() instanceof NullPointerException,
                    "null response contained without publishing input");
        }
    }
    private static void ownership() throws Exception {
        var borrowed = new AtomicReference<SteeringProgram.Acquisition>();
        var ownedAxes = new AtomicReference<SteeringRecipe.Axes>();
        var failure = new AtomicReference<Throwable>();
        var active = recipe("rgn.seek");
        var fallback = recipe("rgn.stop");
        var program = program(active, fallback);
        active.close();
        fallback.close();
        try (program; var registry = registry()) {
            var value = registry.compose(program, input(true), acquisition -> {
                borrowed.set(acquisition);
                ownedAxes.set(acquisition.recipe());
                try {
                    Thread.ofPlatform()
                        .start(() -> {
                            try {
                                acquisition.recipe();
                            } catch (Throwable error) {
                                failure.set(error);
                            }
                        })
                        .join();
                } catch (InterruptedException interrupted) {
                    throw new AssertionError(interrupted);
                }
                require(failure.get() instanceof WrongThreadException,
                        "borrowed view confined during callback");
                return SteeringProgram.Observation.ready(composition(null));
            }, LIMITS, BYTES);
            ready(value);
            require(ownedAxes.get().linear().orElseThrow().equals("rgn.seek"),
                    "copied axes remain owned after callback");
            expect(IllegalStateException.class, () -> borrowed.get().branch());
            expect(IllegalStateException.class, () -> borrowed.get().recipe());
            expect(IllegalStateException.class, () -> borrowed.get().consume(0));
            expect(IllegalStateException.class, () -> borrowed.get().remainingWork());
            program.close();
            expect(IllegalStateException.class,
                   () -> registry.compose(program, input(true), composition(null), LIMITS));
        }
    }
    private static void resources() {
        var controls = NativeRegistry.choiceControls();
        long key = "rgn.seek".length();
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback)) {
            SteeringProgram.ObservationSource silent =
                a -> SteeringProgram.Observation.ready(composition(null));
            var noMetadata = registry.compose(program, input(true), silent, limits(WORK, 0, 2, 0),
                                              controls.acquisitionBytes());
            ready(noMetadata);
            require(noMetadata.conversionPeakBytes() == 0, "no eager metadata key buffer");
            var calls = new AtomicInteger();
            require(registry.compose(program, input(true),
                                     a
                                     -> {
                                         calls.incrementAndGet();
                                         return silent.acquire(a);
                                     },
                                     LIMITS, controls.acquisitionBytes() - 1)
                                .status() == Status.MEMORY_LIMIT &&
                        calls.get() == 0,
                    "descriptor bound before callback");
            require(registry.compose(program, input(true),
                                     a
                                     -> {
                                         calls.incrementAndGet();
                                         return silent.acquire(a);
                                     },
                                     limits(WORK, 4096, 1, BYTES), BYTES)
                                .status() == Status.MEMORY_LIMIT &&
                        calls.get() == 0,
                    "choice count before callback");
            SteeringProgram.ObservationSource inspected = a -> {
                a.recipe();
                return SteeringProgram.Observation.ready(composition(null));
            };
            long exact = controls.acquisitionBytes() + controls.recipeBytes() + key;
            var measured =
                registry.compose(program, input(true), inspected, limits(WORK, key, 2, 0), exact);
            ready(measured);
            ready(registry.compose(program, input(true), inspected,
                                   limits(measured.work(), key, 2, 0), exact));
            require(registry.compose(program, input(true), inspected,
                                     limits(measured.work() - 1, key, 2, 0), exact)
                            .status() == Status.WORK_LIMIT,
                    "aggregate exact work/un short");
            for (long sourceBytes : new long[] {controls.acquisitionBytes(), exact - 1}) {
                var denied = registry.compose(program, input(true), a -> {
                    try {
                        a.recipe();
                    } catch (IllegalStateException expected) {
                        return null;
                    }
                    throw new AssertionError("Recipe metadata exceeded its cap");
                }, LIMITS, sourceBytes);
                require(denied.status() == Status.MEMORY_LIMIT && denied.velocity().isEmpty() &&
                            denied.failure().isEmpty(),
                        "caught metadata refusal remains latched: " + denied);
            }
            SteeringProgram.ObservationSource keyed = a -> {
                a.recipe();
                return SteeringProgram.Observation.ready(composition("rgn.seek"));
            };
            ready(registry.compose(program, input(true), keyed, limits(WORK, 2 * key, 2, BYTES),
                                   exact + key));
            require(registry.compose(program, input(true), keyed,
                                     limits(WORK, 2 * key - 1, 2, BYTES), exact + key)
                            .status() == Status.MEMORY_LIMIT,
                    "metadata and response share key cap");
            require(
                registry.compose(program, input(true), keyed, LIMITS, exact + key - 1).status() ==
                    Status.MEMORY_LIMIT,
                "response and metadata share source payload cap");
            for (long credits : new long[] {-1, Long.MAX_VALUE}) {
                var exhausted = registry.compose(program, input(true), a -> {
                    require(!a.consume(credits) && a.remainingWork() == 0,
                            "ignored overdraw visible in scope");
                    return null;
                }, LIMITS, BYTES);
                require(exhausted.status() == Status.WORK_LIMIT && exhausted.velocity().isEmpty() &&
                            exhausted.failure().isEmpty(),
                        "ignored overdraw blocks publication: " + exhausted);
            }
        }
    }
    private static void consumers(String library) throws Exception {
        try (var registry = registry()) {
            var calls = new AtomicInteger();
            String key = "host.é" + (char)0 + Character.toString(0x1f680);
            require(registry.add(key, Axis.LINEAR, (in, settings, context) -> {
                                calls.incrementAndGet();
                                return SteeringAlgorithm.Result.velocity(new Vec3(2, 0, 0));
                            }, null).status() == Status.READY, "custom native registration");
            var limits = new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES);
            try (var recipe =
                     NativeChoice.recipe(axes(key), limits, registry).choice().orElseThrow();
                 var fallback = recipe("rgn.stop"); var program = program(recipe, fallback)) {
                require(calls.get() == 0, "setup validation never calculates a preference");
                var value = registry.compose(program, input(true), a -> {
                    require(a.recipe().linear().orElseThrow().equals(key),
                            "custom UTF-8 metadata preserves NUL/supplementary character");
                    return SteeringProgram.Observation.ready(composition(null));
                }, LIMITS, BYTES);
                ready(value);
                require(calls.get() == 1 && value.velocity().orElseThrow().x() == 2,
                        "same registered callback reached by native independent program");
            }
        }
        var first = registry();
        var previousCalls = new AtomicInteger();
        first.add("host.shared", Axis.LINEAR, (in, settings, context) -> {
            previousCalls.incrementAndGet();
            return SteeringAlgorithm.Result.velocity(new Vec3(1, 0, 0));
        }, null);
        var settings = new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES);
        var retained =
            NativeChoice.recipe(axes("host.shared"), settings, first).choice().orElseThrow();
        first.close();
        try (retained; var next = registry()) {
            next.add("host.shared", Axis.LINEAR,
                     (in, configuration, context)
                         -> SteeringAlgorithm.Result.velocity(new Vec3(3, 0, 0)),
                     null);
            var result = next.compose(retained, input(true), composition(null), LIMITS);
            ready(result);
            require(result.velocity().orElseThrow().x() == 3 && previousCalls.get() == 0,
                    "recipe retains keys only, not source registry callbacks");
        }
        JniSteeringExecutionContract.main(new String[] {library, "consumers"});
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers(args[0]);
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI independent choice " + category + " passed");
    }
}
