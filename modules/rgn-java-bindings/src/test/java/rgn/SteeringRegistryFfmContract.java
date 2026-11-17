// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnState;
import rgn.internal.ffm.RgnSteeringAlgorithm;
import rgn.internal.ffm.RgnSteeringAlgorithmDefinition;
import rgn.internal.ffm.RgnSteeringAlgorithmDrive;
import rgn.internal.ffm.RgnSteeringAlgorithmInput;
import rgn.internal.ffm.RgnSteeringAlgorithmResult;
import rgn.internal.ffm.RgnSteeringAlgorithmSettings;
import rgn.internal.ffm.RgnSteeringEpoch;
import rgn.internal.ffm.RgnSteeringExtendedReport;
import rgn.internal.ffm.RgnSteeringFacingObservation;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnSteeringRecipeInput;
import rgn.internal.ffm.RgnSteeringRecipeReport;
import rgn.internal.ffm.RgnSteeringRegistryInput;
import rgn.internal.ffm.RgnSteeringRegistryReport;
import rgn.internal.ffm.RgnSteeringReport;
import rgn.internal.ffm.RgnSteeringTarget;
import rgn.internal.ffm.RgnSteeringTerm;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.FfmLibrary;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.steering.Steering;
import rgn.movement.State;
import rgn.support.Revision;

/** Low-level generated ABI contract; the public registry facade is qualified separately. */
public final class SteeringRegistryFfmContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Vec3 UP = new Vec3(0, 1, 0);
    private static final Steering.Epoch EPOCH = new Steering.Epoch(new Revision(1, 2), 4);
    private static final Steering.Limits LIMITS = new Steering.Limits(3, 256, 16384, 8192, 8192, 4096);
    private static final Steering.CompositionSettings NO_SETTINGS =
        new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty());

    private SteeringRegistryFfmContract() {}

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    private static Steering.Input input() {
        return new Steering.Input(new State(ZERO, ZERO, OptionalLong.empty(), 73),
            new Revision(3, 4), EPOCH, .25,
            new Steering.Settings(10, 100, 0, 1, OptionalDouble.empty(), null, null,
                OptionalDouble.empty(), new Steering.FacingSettings(2, 4, 16)), LIMITS);
    }

    private static Steering.ExtendedComposition composition(String linear, Steering.Facing facing,
                                                            Steering.Drive drive) {
        return new Steering.ExtendedComposition(
            new Steering.Composition(new Steering.Target(new Vec3(8, 0, 0), null),
                null, null, null, facing),
            linear, null, drive, OptionalDouble.empty(), null, null, null, null, NO_SETTINGS);
    }

    private enum Failure { NONE, WORK, MEMORY, VALIDATION, MALFORMED, THROW }

    private static final class Registry implements AutoCloseable {
        private final Arena arena = Arena.ofConfined();
        private final MemorySegment handle;
        private final MemorySegment report = RgnSteeringRegistryReport.allocate(arena);
        private int validations, calculations;
        private long token;
        private boolean angular, passive, scratch;
        private Failure failure = Failure.NONE;
        private Throwable callbackFailure;
        private Vec3 preference = new Vec3(1, 0, 0);

        Registry() { this(4, 256, 4096); }

        Registry(long count, long keyBytes, long work) {
            var settings = RgnSteeringRegistryInput.allocate(arena);
            RgnSteeringRegistryInput.maximumStrategies(settings, count);
            RgnSteeringRegistryInput.maximumKeyBytes(settings, keyBytes);
            RgnSteeringRegistryInput.work(settings, work);
            var output = arena.allocate(ValueLayout.ADDRESS);
            require(RgnNative.rgnSteeringRegistryCreate(settings, output, report) == RgnNative.rgnReady(),
                "create registry through generated ABI");
            handle = output.get(ValueLayout.ADDRESS, 0);
            require(handle.address() != 0 && RgnSteeringRegistryReport.work(report) == 1
                && RgnSteeringRegistryReport.strategies(report) == 0
                && RgnSteeringRegistryReport.handleBytes(report) > 0, "creation accounting");
        }

        int add(String name, int axis) {
            // The arena owns stubs until native destruction succeeds. This raw harness
            // deliberately keeps setup buffers too; it is not a runtime owner design.
            var wire = new SteeringWire(arena, LIMITS);
            var key = RgnSteeringKey.allocate(wire);
            wire.writeKey(key, name, true);
            var definition = RgnSteeringAlgorithmDefinition.allocate(arena);
            RgnSteeringAlgorithmDefinition.calculate(definition,
                RgnSteeringAlgorithm.allocate((user, in, settings, context, out) ->
                    callback(false, in, settings, context, out), arena));
            RgnSteeringAlgorithmDefinition.validate(definition,
                RgnSteeringAlgorithm.allocate((user, in, settings, context, out) ->
                    callback(true, in, settings, context, out), arena));
            RgnSteeringAlgorithmDefinition.axis(definition, axis);
            int status = RgnNative.rgnSteeringRegistryAdd(handle, key, definition, report);
            // Native registration must own the copied key, independently of this buffer.
            RgnSteeringKey.data(key).reinterpret(RgnSteeringKey.bytes(key)).fill((byte)'x');
            return status;
        }

        private int callback(boolean validation, MemorySegment inputPointer,
                             MemorySegment settingsPointer, long context, MemorySegment outputPointer) {
            // No Throwable may cross an upcall, including a failed harness assertion.
            try (var scope = Arena.ofConfined()) {
                var observed = RgnSteeringAlgorithmInput.reinterpret(inputPointer, scope, null);
                var settings = RgnSteeringAlgorithmSettings.reinterpret(settingsPointer, scope, null);
                var output = RgnSteeringAlgorithmResult.reinterpret(outputPointer, scope, null);
                require(RgnState.hostState(RgnSteeringAlgorithmInput.observed(observed)) == 73
                    && RgnSteeringAlgorithmInput.interval(observed) == .25
                    && RgnSteeringAlgorithmSettings.maximumSpeed(settings) == 10
                    && RgnSteeringAlgorithmSettings.maximumAcceleration(settings) == 100
                    && RgnSteeringAlgorithmSettings.maximumTerms(settings) == 3
                    && RgnSteeringAlgorithmSettings.maximumScratchBytes(settings) == 8192,
                    "callback state and scalar settings keep their ABI meaning");
                var epoch = RgnSteeringEpoch.reinterpret(
                    RgnSteeringAlgorithmInput.epoch(observed), scope, null);
                require(RgnSteeringEpoch.time(epoch) == 4, "callback epoch pointer");
                var remaining = scope.allocate(ValueLayout.JAVA_LONG);
                require(RgnNative.rgnSteeringAlgorithmRemaining(context, remaining) == RgnNative.rgnReady()
                    && remaining.get(ValueLayout.JAVA_LONG, 0) > 0, "live native work context");
                require(RgnNative.rgnSteeringAlgorithmConsume(context, 2) == RgnNative.rgnReady(),
                    "callback debits the real work context");
                token = context;
                if (validation) {
                    ++validations;
                    return failure == Failure.VALIDATION ? RgnNative.rgnCallbackFailure() : RgnNative.rgnReady();
                }
                ++calculations;
                require(RgnNative.rgnSteeringRegistryDestroy(handle) == RgnNative.rgnReentrant(),
                    "active native registry cannot be retired from callback");
                if (angular) {
                    var normal = RgnSteeringAlgorithmInput.planeNormal(observed).reinterpret(RgnVec3.sizeof());
                    var facing = RgnSteeringFacingObservation.reinterpret(
                        RgnSteeringAlgorithmInput.facing(observed), scope, null);
                    var up = RgnSteeringFacingObservation.upHint(facing).reinterpret(RgnVec3.sizeof());
                    require(RgnVec3.y(normal) == 1 && RgnVec3.y(up) == 1
                        && RgnSteeringAlgorithmSettings.facing(settings).address() != 0,
                        "normalized plane, facing and optional settings reach Java");
                }
                if (passive) {
                    var drive = RgnSteeringAlgorithmDrive.reinterpret(
                        RgnSteeringAlgorithmInput.drive(observed), scope, null);
                    require(RgnSteeringAlgorithmDrive.kind(drive) == RgnNative.rgnSteeringDriveCoast(),
                        "coast remains a distinct drive variant");
                }
                if (failure == Failure.WORK)
                    RgnNative.rgnSteeringAlgorithmConsume(context, -1L);
                if (scratch || failure == Failure.MEMORY) {
                    var allocation = scope.allocate(ValueLayout.ADDRESS);
                    int status = RgnNative.rgnSteeringAlgorithmAllocate(context,
                        failure == Failure.MEMORY ? 16384 : 16, 8, allocation);
                    if (scratch) {
                        require(status == RgnNative.rgnReady(), "native scratch allocation");
                        var bytes = allocation.get(ValueLayout.ADDRESS, 0).reinterpret(16, scope, null);
                        bytes.set(ValueLayout.JAVA_LONG, 0, 73);
                        require(bytes.get(ValueLayout.JAVA_LONG, 0) == 73, "scratch writable during callback");
                    }
                    // On purpose, ignore a memory refusal: native quota health must win.
                }
                if (failure == Failure.THROW) throw new IllegalStateException("host calculation failed");
                GeometryWire.write(RgnSteeringAlgorithmResult.velocity(output), preference);
                RgnSteeringAlgorithmResult.hasVelocity(output, passive ? 0 : failure == Failure.MALFORMED ? 2 : 1);
                RgnSteeringAlgorithmResult.passiveTranslation(output, passive ? 1 : 0);
                return RgnNative.rgnReady();
            } catch (Throwable error) {
                callbackFailure = error;
                return RgnNative.rgnCallbackFailure();
            }
        }

        int evaluate(double weight, boolean includeStop, MemorySegment output) {
            try (var scope = Arena.ofConfined()) {
                var wire = new SteeringWire(scope, LIMITS);
                var terms = RgnSteeringTerm.allocateArray(includeStop ? 2 : 1, wire);
                term(wire, RgnSteeringTerm.asSlice(terms, 0), "host.preference", weight);
                if (includeStop) term(wire, RgnSteeringTerm.asSlice(terms, 1), "rgn.stop", 1);
                return RgnNative.rgnSteeringRegistryEvaluate(handle, wire.input(input()), terms,
                    includeStop ? 2 : 1, MemorySegment.NULL, output);
            }
        }

        private static void term(SteeringWire wire, MemorySegment output, String name, double weight) {
            wire.writeKey(RgnSteeringTerm.strategy(output), name, true);
            var target = wire.target(new Steering.Target(new Vec3(8, 0, 0), null));
            MemorySegment.copy(target, 0, RgnSteeringTerm.target(output), 0, RgnSteeringTarget.sizeof());
            RgnSteeringTerm.weight(output, weight);
        }

        @Override public void close() {
            require(RgnNative.rgnSteeringRegistryDestroy(handle) == RgnNative.rgnReady(), "destroy before stubs");
            arena.close();
        }
    }

    private static void composition() {
        try (var registry = new Registry(); var arena = Arena.ofConfined()) {
            require(registry.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnReady(),
                "register callback and validator with key passed by value");
            var report = RgnSteeringReport.allocate(arena);
            require(registry.evaluate(1, false, report) == RgnNative.rgnReady()
                && RgnSteeringReport.hasVelocity(report) == 1
                && RgnVec3.x(RgnSteeringReport.velocity(report)) == 1
                && registry.validations == 1 && registry.calculations == 1, "custom preference round trip");
            var wire = new SteeringWire(arena, LIMITS);
            var recipeInput = RgnSteeringRecipeInput.allocate(wire);
            var key = RgnSteeringKey.allocate(wire);
            wire.writeKey(key, "host.preference", true);
            RgnSteeringRecipeInput.linear(recipeInput, key);
            RgnSteeringRecipeInput.maximumKeyBytes(recipeInput, 128);
            RgnSteeringRecipeInput.maximumBytes(recipeInput, 8192);
            RgnSteeringRecipeInput.work(recipeInput, 4096);
            var pointer = arena.allocate(ValueLayout.ADDRESS);
            require(RgnNative.rgnSteeringRecipeCreateWithRegistry(recipeInput, registry.handle,
                pointer, RgnSteeringRecipeReport.allocate(arena)) == RgnNative.rgnReady(), "custom recipe validation");
            var recipe = pointer.get(ValueLayout.ADDRESS, 0);
            try {
                var output = RgnSteeringExtendedReport.allocate(arena);
                var observed = wire.extendedComposition(composition(null, null, null));
                require(RgnNative.rgnSteeringRegistryComposeRecipe(registry.handle, recipe,
                    wire.input(input()), observed, MemorySegment.NULL, output) == RgnNative.rgnReady()
                    && RgnVec3.x(RgnSteeringReport.velocity(RgnSteeringExtendedReport.preference(output))) == 1,
                    "custom recipe uses explicit native registry");
                require(RgnNative.rgnSteeringRegistryComposeRecipe(
                            MemorySegment.NULL, recipe, wire.input(input()), observed,
                            MemorySegment.NULL, output) != RgnNative.rgnReady(),
                        "no ambient registry selection");
            } finally {
                require(RgnNative.rgnSteeringRecipeDestroy(recipe) == RgnNative.rgnReady(), "destroy recipe");
            }
            require(registry.add("host.angular", RgnNative.rgnSteeringAxisAngular()) == RgnNative.rgnReady(), "angular key");
            registry.angular = true;
            registry.preference = new Vec3(0, .5, 0);
            var facing = new Steering.Facing("host.angular",
                new Steering.FacingObservation(new Vec3(0, 0, 1), ZERO, EPOCH, UP),
                new Vec3(0, 2, 0), null, null, null);
            var output = RgnSteeringExtendedReport.allocate(arena);
            require(RgnNative.rgnSteeringRegistryCompose(registry.handle, wire.input(input()),
                wire.extendedComposition(composition(null, facing, null)), MemorySegment.NULL, output) == RgnNative.rgnReady()
                && RgnSteeringReport.hasAngularVelocity(RgnSteeringExtendedReport.preference(output)) == 1
                && RgnVec3.y(RgnSteeringReport.angularVelocity(RgnSteeringExtendedReport.preference(output))) == .5,
                "angular preference keeps its native axis");
            registry.angular = false;
            registry.passive = true;
            require(registry.add("host.passive", RgnNative.rgnSteeringAxisDrive()) == RgnNative.rgnReady(), "drive key");
            require(RgnNative.rgnSteeringRegistryCompose(registry.handle, wire.input(input()),
                wire.extendedComposition(composition(null, null,
                    new Steering.Drive("host.passive", EPOCH, new Steering.Coast()))),
                MemorySegment.NULL, output) == RgnNative.rgnReady()
                && RgnSteeringExtendedReport.passiveTranslation(output) == 1
                && RgnSteeringReport.hasVelocity(RgnSteeringExtendedReport.preference(output)) == 0,
                "passive translation is preserved");
            require(registry.callbackFailure == null, "no callback assertion was swallowed");
        }
    }

    private static void contracts() {
        try (var registry = new Registry(); var angular = new Registry(); var arena = Arena.ofConfined()) {
            require(registry.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnReady()
                && registry.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnInvalid(),
                "duplicate does not replace existing callback");
            var output = RgnSteeringReport.allocate(arena);
            require(registry.evaluate(0, true, output) == RgnNative.rgnReady()
                && registry.validations == 1 && registry.calculations == 0, "zero weight validates without calculation");
            registry.failure = Failure.VALIDATION;
            require(registry.evaluate(0, true, output) == RgnNative.rgnCallbackFailure()
                && RgnSteeringReport.hasVelocity(output) == 0, "zero-weight refusal retained");
            registry.failure = Failure.MALFORMED;
            require(registry.evaluate(1, false, output) == RgnNative.rgnInvalid()
                && RgnSteeringReport.hasVelocity(output) == 0, "invalid output flags publish nothing");
            registry.failure = Failure.THROW;
            require(registry.evaluate(1, false, output) == RgnNative.rgnCallbackFailure()
                && registry.callbackFailure instanceof IllegalStateException
                && "host calculation failed".equals(registry.callbackFailure.getMessage())
                && RgnSteeringReport.hasVelocity(output) == 0, "Java exception contained before leaving stub");
            require(angular.add("host.preference", RgnNative.rgnSteeringAxisAngular()) == RgnNative.rgnReady(),
                "register an angular-only strategy");
            require(angular.evaluate(1, false, output) == RgnNative.rgnInvalid()
                && RgnSteeringReport.issue(output) == RgnNative.rgnSteeringIncompatibleAxis()
                && angular.validations == 0 && angular.calculations == 0,
                "native role check rejects a linear use before entering Java");
        }
    }

    private static void resources() {
        try (var count = new Registry(1, 256, 4096);
             var bytes = new Registry(2, 3, 4096);
             var work = new Registry(2, 256, 2);
             var registry = new Registry(); var arena = Arena.ofConfined()) {
            require(count.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnReady()
                && count.add("host.second", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnMemoryLimit(), "entry quota");
            require(bytes.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnMemoryLimit(), "key quota");
            require(work.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnWorkLimit()
                && work.add("a", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnWorkLimit(), "setup work never resets");
            require(registry.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnReady(), "resource callback");
            var output = RgnSteeringReport.allocate(arena);
            registry.scratch = true;
            require(registry.evaluate(1, false, output) == RgnNative.rgnReady()
                && RgnSteeringReport.scratchPeakBytes(output) > 0, "native scratch accounted");
            registry.scratch = false;
            registry.failure = Failure.WORK;
            require(registry.evaluate(1, false, output) == RgnNative.rgnWorkLimit()
                && RgnSteeringReport.hasVelocity(output) == 0, "ignored consume refusal cannot publish");
            registry.failure = Failure.MEMORY;
            require(registry.evaluate(1, false, output) == RgnNative.rgnMemoryLimit()
                && RgnSteeringReport.hasVelocity(output) == 0, "ignored scratch refusal cannot publish");
            require(registry.callbackFailure == null, "resource callbacks completed normally");
        }
    }

    private static void ownership() throws Exception {
        try (var registry = new Registry(); var arena = Arena.ofConfined()) {
            require(registry.add("host.preference", RgnNative.rgnSteeringAxisLinear()) == RgnNative.rgnReady(), "owner callback");
            require(registry.evaluate(1, false, RgnSteeringReport.allocate(arena)) == RgnNative.rgnReady(), "capture context token");
            var remaining = arena.allocate(ValueLayout.JAVA_LONG);
            remaining.set(ValueLayout.JAVA_LONG, 0, 1);
            require(RgnNative.rgnSteeringAlgorithmRemaining(registry.token, remaining) == RgnNative.rgnStale()
                && remaining.get(ValueLayout.JAVA_LONG, 0) == 0
                && RgnNative.rgnSteeringAlgorithmConsume(registry.token, 0) == RgnNative.rgnStale(), "expired work token");
            var pointer = arena.allocate(ValueLayout.ADDRESS);
            pointer.set(ValueLayout.ADDRESS, 0, registry.handle);
            require(RgnNative.rgnSteeringAlgorithmAllocate(registry.token, 16, 8, pointer) == RgnNative.rgnStale()
                && pointer.get(ValueLayout.ADDRESS, 0).address() == 0, "expired scratch returns no pointer");
            var error = new AtomicReference<Throwable>();
            var foreign = new Thread(() -> {
                try (var local = Arena.ofConfined()) {
                    require(RgnNative.rgnSteeringRegistryInspect(registry.handle,
                        RgnSteeringRegistryReport.allocate(local)) == RgnNative.rgnWrongThread(), "native owner confinement");
                } catch (Throwable failure) { error.set(failure); }
            });
            foreign.start();
            foreign.join();
            if (error.get() != null) throw new AssertionError("foreign-thread check failed", error.get());
            require(RgnNative.rgnSteeringRegistryInspect(registry.handle, registry.report) == RgnNative.rgnReady()
                && RgnSteeringRegistryReport.strategies(registry.report) == 1, "owner still live after refusals");
            require(registry.callbackFailure == null, "owner callback completed normally");
        }
    }

    public static void main(String[] args) throws Exception {
        FfmLibrary.load(Path.of(args[0]));
        switch (args[1]) {
            case "composition" -> composition();
            case "contracts" -> contracts();
            case "resources" -> resources();
            case "ownership" -> ownership();
            default -> throw new IllegalArgumentException("Unknown registry FFM category: " + args[1]);
        }
        System.out.println("PASS registry FFM " + args[1]);
    }
}
