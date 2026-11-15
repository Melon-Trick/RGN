// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.nio.charset.StandardCharsets;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.BoundRecipe;
import rgn.internal.jni.motion.steering.BoundProgram;
import rgn.internal.jni.motion.steering.BoundSteeringRegistry;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.support.Revision;
import rgn.support.Status;

/** Complete public choices: real captures, native selection, preference and physical consumers. */
public final class JniPublicChoiceContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final SteeringRecipe.Axes SEEK = axes("rgn.seek");
    private static SteeringRecipe.Axes axes(String key) {
        return new SteeringRecipe.Axes(Optional.empty(), Optional.empty(), Optional.of(key),
                                       Optional.empty(), Optional.empty(), Optional.empty(), false);
    }
    private static SteeringRecipe.Limits recipeLimits(long wire, long work) {
        return new SteeringRecipe.Limits(4096, BYTES, wire, work);
    }
    private static SteeringProgram.Limits programLimits(long wire, long work) {
        return new SteeringProgram.Limits(new SteeringGuard.Limits(8, 16, 16), BYTES, 8, BYTES,
                                          BYTES, wire, work);
    }
    private static SteeringGuard guard() {
        return SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ABSENT, OptionalDouble.empty()));
    }
    private static SteeringRecipe recipe(SteeringRecipe.Axes axes) {
        return BoundRecipe.create(recipeLimits(BYTES, WORK), axes, null).recipe().orElseThrow();
    }
    private static SteeringProgram.Build build(SteeringRecipe active, SteeringRecipe fallback,
                                               long wire, long work) {
        try (var setup = new BoundProgram.Setup(programLimits(wire, work))) {
            return setup.when(guard(), active).otherwise(fallback).build();
        }
    }
    private static Steering.Input input() {
        return new Steering.Input(JniMovementSourceContract.state(0), new Revision(12, 1), null, .1,
                                  new Steering.Settings(4, 100, 0, 2, OptionalDouble.empty(), null,
                                                        null, OptionalDouble.empty(), null),
                                  new Steering.Limits(16, 4096, BYTES, BYTES, BYTES, WORK));
    }
    private static Steering.ExtendedComposition observations() {
        return new Steering.ExtendedComposition(
            new Steering.Composition(new Steering.Target(new Vec3(10, 0, 0), null), null, null,
                                     null, null),
            null, null, null, OptionalDouble.empty(), null, null, null, null,
            new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Status status, Runnable action) {
        try {
            action.run();
        } catch (ExecutionException e) {
            require(e.status() == status, "exception " + e.status());
            return;
        }
        throw new AssertionError("Expected " + status);
    }
    private static void composition() {
        var created =
            BoundSteeringRegistry.create(new SteeringRegistry.Limits(1, 64, WORK, BYTES, BYTES));
        require(created.report().status() == Status.READY && created.report().work() == 1 &&
                    created.report().wireBytes() == NativeRegistry.controls().setupBytes(),
                "public setup limits create the actual native registry");
        try (var registry = created.registry().orElseThrow()) {
            require(registry.inspect().strategies() == 0,
                    "custom registry starts with no registered extensions");
        }
        try (var active = recipe(SEEK); var fallback = recipe(axes("rgn.stop"))) {
            require(active.compose(input(), observations()).preference().status() == Status.READY,
                    "builtin recipe compose");
            var spring = new Steering.SpringSettings(4, 2, .1, OptionalDouble.of(1));
            require(active.compose(input(), observations(), spring).preference().status() ==
                        Status.READY,
                    "explicit spring recipe overload");
            var built = build(active, fallback, BYTES, WORK);
            try (var program = built.program().orElseThrow()) {
                require(program.snapshot().choices() == 2 && program.snapshot().nodes() == 1 &&
                            program.snapshot().choice(0).linear().orElseThrow().equals("rgn.seek"),
                        "owned validated snapshot");
                var calls = new int[1];
                var result = program.compose(input(), acquired -> {
                    ++calls[0];
                    require(acquired.branch() == 0 && acquired.recipe().equals(active.axes()) &&
                                acquired.consume(1),
                            "native selected branch/capture/grant");
                    return SteeringProgram.Observation.ready(observations());
                });
                require(calls[0] == 1 && result.branch().orElseThrow() == 0 &&
                            result.preference().preference().status() == Status.READY &&
                            result.callbackFailure().isEmpty(),
                        "one actual acquisition and preference " + result);
                require(
                    program.compose(input(),
                                    a -> SteeringProgram.Observation.ready(observations()), spring)
                            .preference()
                            .preference()
                            .status() == Status.READY,
                    "explicit spring program overload");
            }
        }
    }
    private static void contracts() {
        require(BoundRecipe.create(recipeLimits(BYTES, WORK), axes(""), null).report().status() ==
                    Status.INVALID,
                "explicit empty key remains a native refusal");
        require(BoundRecipe.create(recipeLimits(BYTES, WORK), axes("unknown.strategy"), null)
                        .report()
                        .status() == Status.UNSUPPORTED,
                "unknown keys rejected by native registry");
        String key = "custom.choice\u0000é";
        try (var registry = BoundSteeringRegistry
                                .create(new SteeringRegistry.Limits(1, 64, WORK, BYTES, BYTES))
                                .registry()
                                .orElseThrow()) {
            require(registry.add(key, SteeringRegistry.Axis.LINEAR, (i, s, c) -> {
                                require(c.consume(1), "custom work");
                                require(BoundSteeringRegistry
                                                .create(new SteeringRegistry.Limits(1, 64, WORK,
                                                                                    BYTES, BYTES))
                                                .report()
                                                .status() == Status.REENTRANT,
                                        "factory refuses creation inside its native callback");
                                return SteeringAlgorithm.Result.velocity(new Vec3(.75, 0, 0));
                            }).status() == Status.READY, "custom registered mode");
            try (var custom = BoundRecipe.create(recipeLimits(BYTES, WORK), axes(key), registry)
                                  .recipe()
                                  .orElseThrow()) {
                require(custom.compose(input(), observations()).preference().status() ==
                            Status.UNSUPPORTED,
                        "builtin call does not invent custom provenance");
                var value = registry.compose(custom, input(), observations(), null);
                require(value.preference().preference().status() == Status.READY &&
                            value.preference().preference().velocity().orElseThrow().x() == .75,
                        "explicit actual registry");
                require(custom.report().keyBytes() == key.getBytes(StandardCharsets.UTF_8).length,
                        "native key metric is UTF-8, including NUL");
            }
        }
    }
    private static void ownership() throws Exception {
        try (var registry = BoundSteeringRegistry
                                .create(new SteeringRegistry.Limits(1, 64, WORK, BYTES, BYTES))
                                .registry()
                                .orElseThrow()) {
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    registry.inspect();
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof SteeringRegistry.RegistryException &&
                        ((SteeringRegistry.RegistryException)failure.get()).status() ==
                            Status.WRONG_THREAD &&
                        registry.inspect().status() == Status.READY,
                    "factory preserves confinement and the live owner after refusal");
        }
        var active = recipe(SEEK);
        var fallback = recipe(axes("rgn.stop"));
        SteeringProgram program;
        try (var setup = new BoundProgram.Setup(programLimits(BYTES, WORK))) {
            setup.when(guard(), active);
            active.close();
            setup.otherwise(fallback);
            fallback.close();
            program = setup.build().program().orElseThrow();
        }
        try (var shared = program.share(BYTES)) {
            var snapshot = program.snapshot();
            require(shared.snapshot() == snapshot, "shared immutable metadata, no tree copy");
            program.close();
            require(program.snapshot() == snapshot && active.axes().equals(SEEK),
                    "snapshots survive closure");
            var saved = new AtomicReference<SteeringProgram.Acquisition>();
            var result = shared.compose(input(), request -> {
                saved.set(request);
                expect(Status.REENTRANT, shared::close);
                return SteeringProgram.Observation.ready(observations());
            });
            require(result.preference().preference().status() == Status.READY,
                    "shared native program survives original");
            try {
                saved.get().recipe();
                throw new AssertionError("expired acquisition");
            } catch (IllegalStateException expected) {
            }
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    shared.compose(input(), r -> SteeringProgram.Observation.ready(observations()));
                } catch (Throwable e) {
                    failure.set(e);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof ExecutionException &&
                        ((ExecutionException)failure.get()).status() == Status.WRONG_THREAD,
                    "owner confinement");
            var cause = new IllegalArgumentException("public source cause");
            var refused = shared.compose(input(), request -> { throw cause; });
            require(refused.callbackFailure().orElseThrow() == cause &&
                        refused.preference().preference().status() == Status.CALLBACK_FAILURE,
                    "first cause identity");
        }
    }
    private static void resources() {
        var controls = NativeRegistry.controls();
        for (boolean exact : new boolean[] {true, false}) {
            var built = BoundSteeringRegistry.create(new SteeringRegistry.Limits(
                1, 64, WORK, controls.setupBytes() - (exact ? 0 : 1), BYTES));
            require(built.report().status() == (exact ? Status.READY : Status.MEMORY_LIMIT),
                    "registry setup uses its exact native metadata cap");
            built.registry().ifPresent(SteeringRegistry::close);
        }
        require(
            BoundSteeringRegistry
                        .create(new SteeringRegistry.Limits(1, Long.MAX_VALUE, WORK, BYTES, BYTES))
                        .report()
                        .status() == Status.MEMORY_LIMIT &&
                BoundSteeringRegistry.create(new SteeringRegistry.Limits(1, 64, 0, BYTES, BYTES))
                        .report()
                        .status() == Status.WORK_LIMIT,
            "overflow and absent setup work refuse without an owner");
        for (boolean exact : new boolean[] {true, false}) {
            String key = "factory.key";
            try (var registry = BoundSteeringRegistry
                                    .create(new SteeringRegistry.Limits(
                                        1, key.length() - (exact ? 0 : 1), WORK, BYTES, BYTES))
                                    .registry()
                                    .orElseThrow()) {
                var added =
                    registry.add(key, SteeringRegistry.Axis.LINEAR,
                                 (i, s, c) -> SteeringAlgorithm.Result.velocity(new Vec3(1, 0, 0)));
                require(added.status() == (exact ? Status.READY : Status.MEMORY_LIMIT),
                        "entry envelope follows the public key cap and native entry debit");
                if (exact)
                    require(
                        registry.add("extra", SteeringRegistry.Axis.LINEAR,
                                     (i, s,
                                      c) -> SteeringAlgorithm.Result.velocity(new Vec3(1, 0, 0)))
                                .status() == Status.MEMORY_LIMIT,
                        "entry count remains bounded");
            }
        }
        long recipeWire, recipeWork;
        var measured = BoundRecipe.create(recipeLimits(BYTES, WORK), SEEK, null);
        try (var recipe = measured.recipe().orElseThrow()) {
            recipeWire = measured.report().wireBytes();
            recipeWork = measured.report().work();
            require(recipeWire > 0 && recipeWork > 0, "real creation metrics");
        }
        for (boolean work : new boolean[] {false, true})
            for (boolean exact : new boolean[] {false, true}) {
                var built =
                    BoundRecipe.create(recipeLimits(work ? BYTES : recipeWire - (exact ? 0 : 1),
                                                    work ? recipeWork - (exact ? 0 : 1) : WORK),
                                       SEEK, null);
                require(built.report().status() == (exact  ? Status.READY
                                                    : work ? Status.WORK_LIMIT
                                                           : Status.MEMORY_LIMIT),
                        "recipe exact/reduced " + built);
                built.recipe().ifPresent(SteeringRecipe::close);
            }
        try (var active = recipe(SEEK); var fallback = recipe(axes("rgn.stop"))) {
            var built = build(active, fallback, BYTES, WORK);
            long wire = built.report().wireBytes(), work = built.report().work();
            built.program().orElseThrow().close();
            for (boolean credits : new boolean[] {false, true})
                for (boolean exact : new boolean[] {false, true}) {
                    var limited = build(active, fallback, credits ? BYTES : wire - (exact ? 0 : 1),
                                        credits ? work - (exact ? 0 : 1) : WORK);
                    require(limited.report().status() == (exact     ? Status.READY
                                                          : credits ? Status.WORK_LIMIT
                                                                    : Status.MEMORY_LIMIT),
                            "program exact/reduced " + limited);
                    limited.program().ifPresent(SteeringProgram::close);
                }
            try (var program = build(active, fallback, BYTES, WORK).program().orElseThrow()) {
                expect(Status.MEMORY_LIMIT, () -> program.share(0));
            }
            System.out.println("Choice setup: recipe bytes=" + recipeWire + " work=" + recipeWork +
                               "; program bytes=" + wire + " work=" + work);
        }
    }
    private static void consumers() {
        for (boolean program : new boolean[] {false, true})
            for (boolean ground : new boolean[] {false, true}) {
                try (var registry =
                         BoundSteeringRegistry
                             .create(new SteeringRegistry.Limits(1, 64, WORK, BYTES, BYTES))
                             .registry()
                             .orElseThrow();
                     var f = new JniPublicPhaseContract.Sampled(ground)) {
                    var original = f.request;
                    var physicalRequest = new SteeringPhase.Request(
                        original.world(), original.body(), original.execution(),
                        original.configuration(), original.observed(), original.duration(),
                        original.steering(), original.limits(), original.physical(),
                        original.model(), original.intent(), original.responses(),
                        Optional.of(registry));
                    var axes = new SteeringRecipe.Axes(
                        Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
                        Optional.of("rgn.face-target"), Optional.of("rgn.move-velocity"), false);
                    try (var recipe = recipe(axes)) {
                        if (program) {
                            try (var choice =
                                     build(recipe, recipe, BYTES, WORK).program().orElseThrow()) {
                                var calls = new int[1];
                                var request =
                                    physicalRequest.withIntent(new SteeringPhase.Acquired(a -> {
                                        ++calls[0];
                                        require(a.branch() == (ground ? 1 : 0) &&
                                                    a.recipe().equals(recipe.axes()),
                                                "physical selected capture");
                                        return SteeringProgram.Observation.ready(
                                            f.request.composition());
                                    }));
                                var refused = choice.preparePhase(request, f.host);
                                require(refused.diagnostics().status() == Status.MEMORY_LIMIT &&
                                            calls[0] == 1 && f.host.resolves == 0,
                                        "axes inspection and incoming keys share their cap");
                                var l = request.limits();
                                request = new SteeringPhase.Request(
                                    request.world(), request.body(), request.execution(),
                                    request.configuration(), request.observed(), request.duration(),
                                    request.steering(),
                                    new Steering.Limits(l.maximumTerms(),
                                                        Math.multiplyExact(2, l.maximumKeyBytes()),
                                                        l.maximumWireBytes(),
                                                        l.maximumConversionBytes(),
                                                        l.maximumScratchBytes(), l.work()),
                                    request.physical(), request.model(), request.intent(),
                                    request.responses(), request.registry());
                                var prepared = choice.preparePhase(request, f.host);
                                require(prepared.diagnostics().status() == Status.READY &&
                                            calls[0] == 2,
                                        "real program phase " + prepared);
                                f.phase = prepared.phase().orElseThrow();
                            }
                        } else {
                            var prepared = recipe.preparePhase(physicalRequest, f.host);
                            require(prepared.diagnostics().status() == Status.READY,
                                    "real recipe phase " + prepared);
                            f.phase = prepared.phase().orElseThrow();
                        }
                    }
                    require(f.driver.effects == 0, "no effect before commands");
                    f.finish();
                    require(f.driver.current.state().equals(f.host.body.terminal),
                            "actual native captured phase reaches destination");
                }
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
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI public choice " + args[1] + ": OK");
    }
}
