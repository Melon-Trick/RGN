// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.Iterator;
import java.util.List;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.motion.steering.SteeringRegistry.Axis;
import rgn.motion.steering.SteeringRegistry.RegistryException;
import rgn.movement.State;
import rgn.support.Revision;
import rgn.support.Status;

public final class SteeringRegistryContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), UP = new Vec3(0, 1, 0),
                              FORWARD = new Vec3(0, 0, 1);
    private static final Steering.Epoch EPOCH = new Steering.Epoch(new Revision(1, 2), 4);
    private static final Steering.Limits USE = new Steering.Limits(4, 256, 16384, 8192, 8192, 4096);
    private static final SteeringRegistry.Limits SETUP =
        new SteeringRegistry.Limits(6, 256, 4096, 16384, 8192);
    private static final SteeringRecipe.Limits RECIPE =
        new SteeringRecipe.Limits(256, 8192, 8192, 4096);
    private static final Steering.Settings SETTINGS =
        new Steering.Settings(10, 100, .1, 1, OptionalDouble.of(5),
                              new Steering.PredictionSettings(2, OptionalDouble.of(3)),
                              new Steering.RangeSettings(1, 2, 3, .5), OptionalDouble.of(2),
                              new Steering.FacingSettings(2, 4, 16));
    private static final Steering.CompositionSettings RESPONSES =
        new Steering.CompositionSettings(OptionalDouble.of(.75), OptionalDouble.of(.8));

    private SteeringRegistryContract() {}
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static Steering.Input input() {
        return new Steering.Input(new State(ZERO, ZERO, OptionalLong.of(2), 73), new Revision(3, 4),
                                  EPOCH, .25, SETTINGS, USE);
    }
    private static SteeringRegistry registry() {
        var built = SteeringRegistry.create(SETUP);
        require(built.report().status() == Status.READY, "native registry setup");
        return built.registry().orElseThrow();
    }
    private static List<Steering.Term> terms(double weight) {
        return List.of(new Steering.Term("host.preference",
                                         new Steering.Target(new Vec3(8, 0, 0), null), weight),
                       new Steering.Term("rgn.stop", new Steering.Target(ZERO, null), 1));
    }
    private static void ready(SteeringRegistry.Evaluation result) {
        if (result.preference().preference().status() != Status.READY)
            throw new AssertionError("Expected READY: " + result,
                                     result.callbackFailure().orElse(null));
        require(result.callbackFailure().isEmpty(), "ready result has no stale callback exception");
    }
    private static Steering.ExtendedComposition
    composition(Steering.Composition axes, String linear, Steering.PlaneCorrection normal,
                Steering.Drive drive, Steering.Orbit orbit, Steering.Lead lead,
                Steering.FacingTarget facingTarget) {
        return new Steering.ExtendedComposition(axes, linear, normal, drive, OptionalDouble.empty(),
                                                null, orbit, lead, facingTarget, RESPONSES);
    }
    private static Steering.Composition axes(Steering.Target target, Steering.Facing facing) {
        return new Steering.Composition(target, null, null, null, facing);
    }

    private static void composition() {
        try (var registry = registry()) {
            var calls = new int[2];
            var calculationError = new AtomicReference<RuntimeException>();
            require(registry.add("host.preference", Axis.LINEAR,
                                 (observed, settings, context)
                                     -> {
                                     ++calls[0];
                                     if (calculationError.get() != null)
                                         throw calculationError.get();
                                     return SteeringAlgorithm.Result.velocity(new Vec3(2, 0, 0));
                                 },
                                 (observed, settings, context) -> {
                                     ++calls[1];
                                     return SteeringAlgorithm.Validation.ready();
                                 })
                            .status() == Status.READY,
                    "register native extension through typed facade");
            var result = registry.evaluate(input(), terms(1));
            ready(result);
            require(result.preference().preference().velocity().orElseThrow().equals(
                        new Vec3(1, 0, 0)) &&
                        calls[0] == 1 && calls[1] == 1,
                    "native weighted composition, not a Java mean");
            var selected = SteeringRecipe.builder(RECIPE).linear("host.preference").build(registry);
            require(selected.report().status() == Status.READY, "fluent custom recipe terminal");
            try (var recipe = selected.recipe().orElseThrow()) {
                var observations =
                    composition(axes(new Steering.Target(new Vec3(8, 0, 0), null), null), null,
                                null, null, null, null, null);
                var composed = registry.compose(recipe, input(), observations);
                ready(composed);
                require(composed.preference().preference().velocity().orElseThrow().equals(
                            new Vec3(2, 0, 0)),
                        "recipe invokes selected native registry");
                require(recipe.compose(input(), observations).preference().status() != Status.READY,
                        "recipe data do not capture an ambient registry");
                int calculations = calls[0], validations = calls[1];
                var conflict = composition(observations.axes(), "host.difference", null, null,
                                           null, null, null);
                var conflicting = registry.compose(recipe, input(), conflict);
                require(conflicting.preference().preference().status() == Status.INVALID &&
                            conflicting.preference().preference().velocity().isEmpty() &&
                            conflicting.callbackFailure().isEmpty() && calls[0] == calculations &&
                            calls[1] == validations,
                        "a conflicting observation key cannot replace or invoke the recipe");
                var programLimits = new SteeringProgram.Limits(new SteeringGuard.Limits(2, 8, 4),
                                                               8192, 2, 8192, 8192, 8192, 4096);
                try (var builder = SteeringProgram.builder(programLimits);
                     var fallback = SteeringRecipe.builder(RECIPE)
                                        .linear("rgn.stop")
                                        .build()
                                        .recipe()
                                        .orElseThrow()) {
                    var supported = SteeringGuard.test(new Steering.Condition(
                        Steering.SupportCondition.PRESENT, OptionalDouble.empty()));
                    try (var program = builder.when(supported, recipe)
                                           .otherwise(fallback)
                                           .build()
                                           .program()
                                           .orElseThrow()) {
                        recipe.close();
                        fallback.close();
                        var acquired = new int[1];
                        SteeringProgram.ObservationSource source = request -> {
                            ++acquired[0];
                            require(request.consume(1), "program acquisition shares native grant");
                            require(request.recipe().linear().orElseThrow().equals(
                                        request.branch() == 0 ? "host.preference" : "rgn.stop"),
                                    "selected custom axes");
                            return SteeringProgram.Observation.ready(observations);
                        };
                        var chosen = registry.compose(program, input(), source);
                        require(
                            chosen.preference().preference().status() == Status.READY &&
                                chosen.branch().orElseThrow() == 0 &&
                                chosen.preference().preference().velocity().orElseThrow().equals(
                                    new Vec3(2, 0, 0)) &&
                                chosen.callbackFailure().isEmpty(),
                            "program selection uses custom registry after source recipe close");
                        var base = input();
                        var unsupported = new Steering.Input(
                            new State(ZERO, ZERO, OptionalLong.empty(), 73), base.configuration(),
                            base.epoch(), base.interval(), base.settings(), base.limits());
                        var stopped = registry.compose(program, unsupported, source);
                        require(
                            stopped.preference().preference().status() == Status.READY &&
                                stopped.branch().orElseThrow() == 1 &&
                                stopped.preference().preference().velocity().orElseThrow().equals(
                                    ZERO) &&
                                acquired[0] == 2,
                            "native fallback acquires once without custom calculation");
                        var customError = new IllegalStateException("program calculation failure");
                        calculationError.set(customError);
                        var failed = registry.compose(program, input(), source);
                        require(
                            failed.preference().preference().status() == Status.CALLBACK_FAILURE &&
                                failed.callbackFailure().orElseThrow() == customError,
                            "program retains calculation exception as well as native diagnostics");
                        calculationError.set(null);
                        var sourceError = new IllegalStateException("acquisition failure");
                        var refused =
                            registry.compose(program, input(), request -> { throw sourceError; });
                        require(refused.preference().preference().status() ==
                                        Status.CALLBACK_FAILURE &&
                                    refused.callbackFailure().orElseThrow() == sourceError,
                                "program source exception retained");
                    }
                }
            }
            require(registry.inspect().strategies() == 1,
                    "recipe setup does not add registrations");
        }
    }

    private static void metadata() {
        try (var registry = registry()) {
            var last = new AtomicReference<SteeringAlgorithm.Input>();
            var capturedSettings = new AtomicReference<SteeringAlgorithm.Settings>();
            SteeringAlgorithm algorithm = (observed, settings, context) -> {
                last.set(observed);
                capturedSettings.set(settings);
                return observed.drive() instanceof Steering.Coast
                    ? SteeringAlgorithm.Result.passive()
                    : SteeringAlgorithm.Result.velocity(
                          observed.plane() != null ? UP : new Vec3(1, 0, 0));
            };
            for (var axis : List.of(Axis.LINEAR, Axis.ANGULAR, Axis.NORMAL, Axis.DRIVE))
                require(registry.add("host." + axis, axis, algorithm).status() == Status.READY,
                        "metadata registration");
            var motion =
                new Steering.TargetMotion(new Vec3(.2, 0, 0), EPOCH.frame(), new Revision(9, 1), 4,
                                          6, Steering.TimeModel.LINEAR);
            var target = new Steering.Target(new Vec3(8, 0, 0), motion);
            var lead = new Steering.Lead(new Vec3(.1, 0, 0), .25, 6);
            var radius = new Steering.RadiusProgram(EPOCH, 5, 2, 3);
            var ellipse = new Steering.Ellipse(new Vec3(1, 0, 0), 2, 3);
            var orbit = new Steering.Orbit(new Vec3(0, 2, 0), radius, ellipse, null);
            var spring = new Steering.SpringSettings(4, 2, 1, OptionalDouble.of(2));
            ready(registry.compose(
                input(),
                composition(axes(target, null), "host.LINEAR", null, null, orbit, lead, null),
                spring));
            var observed = last.get();
            var settings = capturedSettings.get();
            require(
                observed.observed().equals(input().observed()) && observed.epoch().equals(EPOCH) &&
                    observed.interval() == .25 && observed.target().equals(target) &&
                    observed.linearPlaneNormal().equals(UP) &&
                    observed.radiusProgram().equals(radius) && observed.ellipse().equals(ellipse) &&
                    observed.lead().equals(lead) && observed.drive() == null &&
                    observed.plane() == null && observed.facing() == null,
                "typed positions, motion, optional orbit/lead and absence");
            require(
                settings.maximumSpeed() == 10 && settings.maximumAcceleration() == 100 &&
                    settings.arrivalRadius() == .1 && settings.slowingRadius() == 1 &&
                    settings.maximumTerms() == 4 && settings.maximumScratchBytes() == 8192 &&
                    settings.fleeDistance().equals(SETTINGS.fleeDistance()) &&
                    settings.prediction().equals(SETTINGS.prediction()) &&
                    settings.range().equals(SETTINGS.range()) &&
                    settings.tangentialSpeed().equals(SETTINGS.tangentialSpeed()) &&
                    settings.facing().equals(SETTINGS.facing()) &&
                    settings.planeResponseTime().equals(RESPONSES.planeResponseTime()) &&
                    settings.rendezvousResponseTime().equals(RESPONSES.rendezvousResponseTime()) &&
                    settings.spring().equals(spring),
                "all typed settings retain units and options");
            var frame = new Steering.Frame(new Vec3(2, 0, 0), FORWARD, UP, ZERO, ZERO, EPOCH,
                                           new Revision(9, 1));
            ready(registry.compose(
                input(),
                composition(axes(new Steering.Target(ZERO, null), null), "host.LINEAR", null, null,
                            new Steering.Orbit(UP, radius, ellipse, frame), null, null)));
            require(last.get().orbitFrame().equals(frame) &&
                        last.get().target().position().equals(frame.origin()) &&
                        last.get().target().motion() != null,
                    "native frame composition reaches snapshot");
            var facing = new Steering.FacingObservation(FORWARD, ZERO, EPOCH, UP);
            var attitude = new Steering.FacingObservation(new Vec3(1, 0, 0), ZERO, EPOCH, UP);
            var prediction = new Steering.Displacement(new Vec3(1, 0, 0), .25, EPOCH);
            var angular = new Steering.Facing("host.ANGULAR", facing, null, new Vec3(0, 2, 0), null,
                                              prediction);
            ready(registry.compose(
                input(), composition(axes(new Steering.Target(ZERO, null), angular), null, null,
                                     null, null, null, new Steering.AttitudeTarget(attitude))));
            require(last.get().facing().equals(facing) &&
                        last.get().attitudeTarget().equals(attitude) &&
                        last.get().displacementPrediction().equals(prediction) &&
                        last.get().reversalAxis().equals(UP),
                    "facing, attitude, forecast and normalized reversal axis");
            var rate = new Steering.AngularVelocityTarget(new Vec3(0, .2, 0), EPOCH);
            ready(registry.compose(input(),
                                   composition(axes(new Steering.Target(ZERO, null),
                                                    new Steering.Facing("host.ANGULAR", facing,
                                                                        null, null, null, null)),
                                               null, null, null, null, null, rate)));
            require(last.get().angularVelocityTarget().equals(rate), "angular-rate alternative");
            var plane =
                new Steering.PlaneCorrection("host.NORMAL", ZERO, new Vec3(0, 2, 0), .5, EPOCH);
            ready(registry.compose(input(), composition(axes(new Steering.Target(ZERO, null), null),
                                                        null, plane, null, null, null, null)));
            require(last.get().plane().equals(new SteeringAlgorithm.Plane(ZERO, UP, .5, EPOCH)),
                    "normalized plane target");
            for (Steering.DriveTarget drive : List.of(
                     new Steering.Direction(FORWARD, 2), new Steering.Velocity(UP),
                     new Steering.DirectedAcceleration(FORWARD, 3), new Steering.Acceleration(UP),
                     new Steering.Brake(2), new Steering.Coast())) {
                var result = registry.compose(
                    input(),
                    composition(axes(new Steering.Target(ZERO, null), null), null, null,
                                new Steering.Drive("host.DRIVE", EPOCH, drive), null, null, null));
                ready(result);
                require(last.get().drive().equals(drive),
                        "six native drive alternatives: " + drive);
                require(result.preference().passiveTranslation() ==
                            (drive instanceof Steering.Coast),
                        "passive semantics");
            }
            ready(registry.evaluate(
                input(), List.of(new Steering.Term(
                             "host.LINEAR",
                             new Steering.Target(ZERO, new Steering.TargetMotion(
                                                           ZERO, EPOCH.frame(), new Revision(9, 1),
                                                           4, 4, Steering.TimeModel.INSTANTANEOUS)),
                             1))));
            require(last.get().target().motion().timeModel() == Steering.TimeModel.INSTANTANEOUS,
                    "instantaneous target model remains distinct");
        }
    }

    private static void contracts(Steering steering) {
        try (var registry = registry()) {
            var calls = new int[2];
            var validation = new AtomicReference<>(SteeringAlgorithm.Validation.ready());
            var throwError = new IllegalStateException("host failure");
            require(registry.add("host.preference", Axis.LINEAR,
                                 (observed, settings, context)
                                     -> {
                                     ++calls[0];
                                     throw throwError;
                                 },
                                 (observed, settings, context) -> {
                                     ++calls[1];
                                     return validation.get();
                                 })
                            .status() == Status.READY,
                    "throwing callback");
            ready(registry.evaluate(input(), terms(0)));
            require(calls[0] == 0 && calls[1] == 1, "zero-weight validator only");
            validation.set(new SteeringAlgorithm.Validation(Status.STALE, Steering.Issue.STALE_TARGET));
            var stale = registry.evaluate(input(), terms(0));
            require(stale.preference().preference().status() == Status.STALE &&
                        stale.preference().preference().issue() == Steering.Issue.STALE_TARGET &&
                        stale.preference().preference().velocity().isEmpty() && calls[0] == 0 &&
                        calls[1] == 2,
                    "zero-weight refusal propagates its exact native diagnosis");
            validation.set(SteeringAlgorithm.Validation.ready());
            var failure = registry.evaluate(input(), terms(1));
            require(failure.preference().preference().status() == Status.CALLBACK_FAILURE &&
                        failure.callbackFailure().orElseThrow() == throwError &&
                        failure.preference().preference().velocity().isEmpty(),
                    "exception cause retained with no preference");
            ready(registry.evaluate(input(), terms(0)));
            require(
                registry.add("host.preference", Axis.LINEAR,
                             (observed, settings, context) -> SteeringAlgorithm.Result.velocity(UP))
                        .status() == Status.INVALID,
                "duplicate cannot replace callback");
            require(registry.add("host.angular", Axis.ANGULAR, (observed, settings, context) -> {
                                throw new AssertionError("wrong axis entered callback");
                            }).status() == Status.READY, "angular role");
            var wrong = registry.evaluate(
                input(),
                List.of(new Steering.Term("host.angular", new Steering.Target(ZERO, null), 1)));
            require(wrong.preference().preference().status() == Status.INVALID &&
                        wrong.preference().preference().issue() ==
                            Steering.Issue.INCOMPATIBLE_AXIS &&
                        wrong.callbackFailure().isEmpty(),
                    "role check remains native");
            int calculations = calls[0], validations = calls[1];
            var provided = terms(1);
            for (int declared : new int[] {0, 1, 3}) {
                var incoherent = new AbstractList<Steering.Term>() {
                    @Override
                    public int size() {
                        return declared;
                    }
                    @Override
                    public Steering.Term get(int index) {
                        throw new AssertionError("expected sequential term conversion");
                    }
                    @Override
                    public Iterator<Steering.Term> iterator() {
                        return provided.iterator();
                    }
                };
                var registered = registry.evaluate(input(), incoherent);
                var builtin = steering.evaluate(input(), incoherent);
                require(registered.preference().preference().status() == Status.INVALID &&
                            registered.preference().preference().velocity().isEmpty() &&
                            registered.callbackFailure().isEmpty() &&
                            builtin.status() == Status.INVALID && builtin.velocity().isEmpty(),
                        "shared JNI reader rejects a term count mismatch");
            }
            require(calls[0] == calculations && calls[1] == validations,
                    "mismatched lists are refused before registry callbacks");
        }
    }

    private static void resources() {
        try (var registry = registry()) {
            var added = registry.add(
                "host.preference", Axis.LINEAR,
                (observed, settings, context) -> SteeringAlgorithm.Result.velocity(UP));
            var refused = registry.add(
                "x".repeat(20000), Axis.LINEAR,
                (observed, settings, context) -> SteeringAlgorithm.Result.velocity(UP));
            require(refused.status() == Status.MEMORY_LIMIT && refused.strategies() == 1 &&
                        refused.keyBytes() == added.keyBytes() && refused.work() == added.work(),
                    "wire refusal preserves known registration counts and native setup work");
            ready(registry.evaluate(input(), terms(1)));
        }
        for (var limits : List.of(new SteeringRegistry.Limits(0, 256, 4096, 16384, 8192),
                                  new SteeringRegistry.Limits(1, 1, 4096, 16384, 8192),
                                  new SteeringRegistry.Limits(1, 256, 2, 16384, 8192))) {
            try (var registry = SteeringRegistry.create(limits).registry().orElseThrow()) {
                var status =
                    registry
                        .add("host.preference", Axis.LINEAR,
                             (observed, settings, context) -> SteeringAlgorithm.Result.velocity(UP))
                        .status();
                require(status == (limits.work() == 2 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT),
                        "literal setup quota");
                require(registry.inspect().strategies() == 0,
                        "failed candidate not retained natively");
                if (status == Status.WORK_LIMIT) {
                    var retry = registry.add("a", Axis.LINEAR, (observed, settings, context) ->
                                                  SteeringAlgorithm.Result.velocity(UP));
                    require(retry.status() == Status.WORK_LIMIT && retry.strategies() == 0,
                            "the same registration grant remains exhausted");
                }
            }
        }
        require(SteeringRegistry.create(new SteeringRegistry.Limits(1, 256, 4096, 0, 8192))
                    .registry()
                    .isEmpty(),
                "wire refusal publishes no owner");
        try (var registry =
                 SteeringRegistry.create(new SteeringRegistry.Limits(1, 256, 4096, 16384, 16))
                     .registry()
                     .orElseThrow()) {
            registry.add("host.preference", Axis.LINEAR, (observed, settings, context) -> {
                throw new AssertionError("callback metadata cap ignored");
            });
            require(registry.evaluate(input(), terms(1)).preference().preference().status() ==
                        Status.MEMORY_LIMIT,
                    "callback metadata cap is enforced before host calculation");
        }
        for (boolean memory : List.of(false, true)) {
            for (boolean validate : List.of(false, true)) {
                try (var registry = registry()) {
                    registry.add("host.preference", Axis.LINEAR,
                                 (observed, settings, context)
                                     -> {
                                     require(!validate,
                                             "zero-weight strategy must only use the validator");
                                     refuseQuota(context, memory);
                                     return null;
                                 },
                                 (observed, settings, context) -> {
                                     if (!validate)
                                         return SteeringAlgorithm.Validation.ready();
                                     refuseQuota(context, memory);
                                     return null;
                                 });
                    var result = registry.evaluate(input(), terms(validate ? 0 : 1));
                    require(result.preference().preference().status() ==
                                    (memory ? Status.MEMORY_LIMIT : Status.WORK_LIMIT) &&
                                result.preference().preference().velocity().isEmpty() &&
                                result.callbackFailure().isEmpty(),
                            "null steering result cannot replace a quota refusal: " + result);
                }
            }
        }
        try (var registry = registry()) {
            var marker = new IllegalArgumentException("host steering error after work refusal");
            registry.add("host.preference", Axis.LINEAR, (observed, settings, context) -> {
                refuseQuota(context, false);
                throw marker;
            });
            var result = registry.evaluate(input(), terms(1));
            require(result.preference().preference().status() == Status.WORK_LIMIT &&
                        result.preference().preference().velocity().isEmpty() &&
                        result.callbackFailure().orElseThrow() == marker,
                    "actual host steering exception survives the work refusal");
        }
    }

    private static void refuseQuota(SteeringAlgorithm.Context context, boolean memory) {
        if (!memory) {
            require(!context.consume(Long.MAX_VALUE), "work exceeds the grant");
            return;
        }
        try {
            context.allocate(16384, 8);
            throw new AssertionError("scratch unexpectedly fit");
        } catch (IllegalStateException expected) {
        }
    }

    private static void ownership() throws InterruptedException {
        var registry = registry();
        var retained = new AtomicReference<SteeringAlgorithm.Context>();
        var scratch = new AtomicReference<MemorySegment>();
        var snapshot = new AtomicReference<SteeringAlgorithm.Input>();
        var foreignError = new AtomicReference<Throwable>();
        try {
            registry.add("host.preference", Axis.LINEAR, (observed, settings, context) -> {
                retained.set(context);
                snapshot.set(observed);
                var bytes = context.allocate(16, 8);
                scratch.set(bytes);
                bytes.set(ValueLayout.JAVA_LONG, 0, 73);
                require(bytes.get(ValueLayout.JAVA_LONG, 0) == 73,
                        "native scratch accessible during callback");
                for (int index = 0; index < 32; ++index)
                    require(context.remainingWork() > 0, "reuse context slots");
                require(context.consume(2), "native work available");
                try {
                    registry.close();
                    throw new AssertionError("registry closed in callback");
                } catch (RegistryException expected) {
                    require(expected.status() == Status.REENTRANT, "scoped registry pin");
                }
                var thread = new Thread(() -> {
                    try {
                        context.remainingWork();
                        foreignError.set(new AssertionError("callback crossed threads"));
                    } catch (WrongThreadException expected) {
                    } catch (Throwable error) {
                        foreignError.set(error);
                    }
                });
                thread.start();
                try {
                    thread.join();
                } catch (InterruptedException interrupted) {
                    throw new AssertionError(interrupted);
                }
                return SteeringAlgorithm.Result.velocity(new Vec3(1, 0, 0));
            });
            var result = registry.evaluate(input(), terms(1));
            ready(result);
            require(result.preference().preference().scratchPeakBytes() > 0 &&
                        foreignError.get() == null,
                    "counted scratch and callback confinement");
            require(snapshot.get().observed().hostState() == 73, "owned snapshot survives return");
            try {
                retained.get().remainingWork();
                throw new AssertionError("expired context readable");
            } catch (IllegalStateException expected) {
            }
            try {
                scratch.get().get(ValueLayout.JAVA_LONG, 0);
                throw new AssertionError("expired scratch readable");
            } catch (IllegalStateException expected) {
            }
            var thread = new Thread(() -> {
                try {
                    registry.close();
                    foreignError.set(new AssertionError("owner closed on foreign thread"));
                } catch (RegistryException expected) {
                    if (expected.status() != Status.WRONG_THREAD)
                        foreignError.set(expected);
                } catch (Throwable error) {
                    foreignError.set(error);
                }
            });
            thread.start();
            thread.join();
            if (foreignError.get() != null)
                throw new AssertionError("foreign registry close", foreignError.get());
            require(registry.inspect().strategies() == 1, "refusal preserves owner");
        } finally {
            registry.close();
        }
        registry.close();
        try {
            registry.inspect();
            throw new AssertionError("closed owner readable");
        } catch (IllegalStateException expected) {
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        var steering = Steering.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "metadata" -> metadata();
        case "contracts" -> contracts(steering);
        case "resources" -> resources();
        case "ownership" -> ownership();
        default -> throw new IllegalArgumentException("Unknown registry category: " + category);
        }
        System.out.println("PASS typed steering registry " + category);
    }
}
