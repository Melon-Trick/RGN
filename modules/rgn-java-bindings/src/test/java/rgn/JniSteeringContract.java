// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.nio.charset.StandardCharsets;
import java.util.AbstractList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.motion.steering.NativeRegistry.Detail;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.motion.steering.SteeringRegistry.Axis;
import rgn.movement.State;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.profile.ProfileComposition;
import rgn.support.Revision;
import rgn.support.Status;

/** Native steering registry, complete callbacks and real profile builder consumers. */
public final class JniSteeringContract {
    private static final long BYTES = 1 << 20, WORK = 1000000;
    private static final Vec3 ZERO = new Vec3(0, 0, 0), X = new Vec3(1, 0, 0),
                              Y = new Vec3(0, 1, 0), Z = new Vec3(0, 0, 1);
    private static final State BODY =
        new State(ZERO, ZERO, OptionalLong.empty(), Long.MIN_VALUE + 42);
    private static final Steering.Epoch EPOCH =
        new Steering.Epoch(new Revision(Long.MIN_VALUE + 9, 2), 4);
    private static final NativeRegistry.Limits LIMITS =
        new NativeRegistry.Limits(16, 4096, BYTES, BYTES, WORK);
    private static final Steering.CompositionSettings COMPOSITION =
        new Steering.CompositionSettings(OptionalDouble.of(1), OptionalDouble.of(2));
    private static final String CUSTOM = "host.é\u0000velocity";
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable action) {
        try {
            action.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static NativeRegistry registry(long callbacks) {
        return NativeRegistry
            .create(new NativeRegistry.Setup(16, 4096, BYTES, BYTES, callbacks, WORK, BYTES))
            .registry()
            .orElseThrow();
    }
    private static NativeRegistry registry() { return registry(BYTES); }
    private static NavigationSections.SteeringSettings settings() {
        return new NavigationSections.SteeringSettings(
            new Steering.Settings(4, 100, 0, 2, OptionalDouble.of(10),
                                  new Steering.PredictionSettings(2, OptionalDouble.of(10)),
                                  new Steering.RangeSettings(1, 2, 4, 1), OptionalDouble.of(1),
                                  new Steering.FacingSettings(1, 4, 100)),
            16, BYTES, COMPOSITION,
            Optional.of(new Steering.SpringSettings(4, 2, 1, OptionalDouble.of(1))));
    }
    private static NativeRegistry.Input input() {
        return new NativeRegistry.Input(BODY, .1, Optional.of(EPOCH), settings());
    }
    private static Steering.Target target() {
        return new Steering.Target(new Vec3(10, 0, 0), null);
    }
    private static Steering.Term term(String key, double weight) {
        return new Steering.Term(key, target(), weight);
    }
    private static Steering.ExtendedComposition composition(String radial, String linear,
                                                            Steering.Facing facing,
                                                            Steering.PlaneCorrection normal,
                                                            Steering.Drive drive) {
        return new Steering.ExtendedComposition(
            new Steering.Composition(target(), radial, null, null, facing), linear, normal, drive,
            OptionalDouble.empty(), null, null, null, null, COMPOSITION);
    }
    private static void ready(NativeRegistry.Evaluation value) {
        require(value.status() == Status.READY && value.failure().isEmpty(), "ready " + value);
    }
    private static void composition() {
        try (var registry = registry()) {
            for (var point : List.of(new Vec3(10, 0, 0), new Vec3(0, 10, 0), new Vec3(0, 0, 10))) {
                var value = registry.evaluate(
                    input(),
                    List.of(new Steering.Term("rgn.seek", new Steering.Target(point, null), 1)),
                    LIMITS);
                ready(value);
                var nativeStatistics = value.statistics().orElseThrow();
                require(nativeStatistics.work() > 0 && nativeStatistics.work() <= value.work() &&
                            nativeStatistics.peakBytes() <= value.scratchPeakBytes(),
                        "native counters stay distinct from total conversion/dispatch work");
                var velocity = value.velocity().orElseThrow();
                require(Math.abs(velocity.x() - point.x() * .4) < 1e-12 &&
                            Math.abs(velocity.y() - point.y() * .4) < 1e-12 &&
                            Math.abs(velocity.z() - point.z() * .4) < 1e-12,
                        "2D/3D native direction");
                require(value.configuration().isEmpty() &&
                            value.epoch().orElseThrow().equals(EPOCH),
                        "direct registry has no invented configuration");
            }
            int[] calls = {0, 0};
            SteeringAlgorithm algorithm = (in, s, context) -> {
                calls[0]++;
                require(context.consume(3), "real grant");
                require(in.observed().equals(BODY) && in.epoch().equals(EPOCH) &&
                            in.interval() == .1 && s.maximumSpeed() == 4 &&
                            s.range().preferredDistance() == 2 && s.spring().stiffness() == 4 &&
                            s.planeResponseTime().orElseThrow() == 1,
                        "all settings and native observations");
                return SteeringAlgorithm.Result.velocity(new Vec3(2, 0, 0));
            };
            var setup = registry.add(CUSTOM, Axis.LINEAR, algorithm, (in, s, ctx) -> {
                calls[1]++;
                ctx.consume(2);
                return SteeringAlgorithm.Validation.ready();
            });
            require(setup.status() == Status.READY &&
                        setup.keyBytes() == CUSTOM.getBytes(StandardCharsets.UTF_8).length,
                    "exact UTF8 setup");
            var result =
                registry.evaluate(input(), List.of(term(CUSTOM, 1), term("rgn.stop", 0)), LIMITS);
            ready(result);
            require(result.velocity().orElseThrow().x() == 2 && calls[0] == 1 && calls[1] == 1,
                    "native custom contribution");
            ready(
                registry.evaluate(input(), List.of(term(CUSTOM, 0), term("rgn.seek", 1)), LIMITS));
            require(calls[0] == 1 && calls[1] == 2,
                    "zero weight still validates but never calculates");
        }
    }
    @SuppressWarnings({"unchecked", "rawtypes"})
    private static List<Steering.Term> polluted() {
        return (List)List.of("bad term");
    }
    private static void contracts() {
        try (var registry = registry()) {
            expect(ClassCastException.class, () -> registry.evaluate(input(), polluted(), LIMITS));
            var missing =
                registry.evaluate(input(), List.of(term("rgn.match-velocity", 1)), LIMITS);
            require(missing.detail() == Detail.MISSING_TARGET_MOTION &&
                        missing.velocity().isEmpty(),
                    "specific missing motion " + missing);
            require(registry.add("rgn.seek", Axis.RADIAL,
                                 (in, s, c) -> SteeringAlgorithm.Result.velocity(X), null)
                            .status() == Status.INVALID,
                    "no key replacement");
            registry.add(CUSTOM, Axis.ANGULAR,
                         (in, s, c) -> SteeringAlgorithm.Result.velocity(X), null);
            require(registry.evaluate(input(), List.of(term(CUSTOM, 1)), LIMITS).detail() ==
                        Detail.INCOMPATIBLE_AXIS,
                    "axis never silently coerced");
            var conflict = new Steering.ExtendedComposition(
                new Steering.Composition(target(), null, null, null, null), "rgn.seek", null, null,
                OptionalDouble.empty(), null, null, null, null,
                new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
            require(registry.compose(input(), conflict, LIMITS).detail() == Detail.INVALID_SETTINGS,
                    "duplicate setting sources cannot disagree");
            registry.add(
                "host.reject", Axis.LINEAR,
                (in, s, c)
                    -> { throw new AssertionError("zero-weight calculate"); },
                (in, s,
                 c) -> new SteeringAlgorithm.Validation(Status.STALE, Steering.Issue.STALE_TARGET));
            var refused = registry.evaluate(
                input(), List.of(term("host.reject", 0), term("rgn.seek", 1)), LIMITS);
            require(refused.detail() == Detail.STALE_TARGET && refused.velocity().isEmpty(),
                    "validator refusal for zero weight " + refused);
        }
    }
    private static void ownership() {
        var segment = new AtomicReference<MemorySegment>();
        var context = new AtomicReference<SteeringAlgorithm.Context>();
        var original = new IllegalArgumentException("original JNI steering callback");
        var registry = registry();
        registry.add(CUSTOM, Axis.LINEAR, (in, s, c) -> {
            context.set(c);
            segment.set(c.allocate(16, 8));
            segment.get().set(ValueLayout.JAVA_LONG, 0, 77);
            return SteeringAlgorithm.Result.velocity(X);
        }, null);
        try (var shared = registry.share(BYTES).registry().orElseThrow()) {
            registry.close();
            ready(shared.evaluate(input(), List.of(term(CUSTOM, 1)), LIMITS));
            expect(IllegalStateException.class, () -> context.get().remainingWork());
            expect(IllegalStateException.class, () -> segment.get().get(ValueLayout.JAVA_LONG, 0));
            int[] calls = {0};
            shared.add("host.error", Axis.LINEAR, (in, s, c) -> {
                expect(IllegalStateException.class, shared::close);
                if (calls[0]++ == 0)
                    throw original;
                return SteeringAlgorithm.Result.velocity(X);
            }, null);
            var failed = shared.evaluate(input(), List.of(term("host.error", 1)), LIMITS);
            require(failed.failure().orElseThrow() == original, "original cause");
            ready(shared.evaluate(input(), List.of(term("host.error", 1)), LIMITS));
            require(failed.failure().orElseThrow() == original, "old result owns original cause");
            var error = new AtomicReference<Throwable>();
            var thread = Thread.ofVirtual().start(() -> {
                try {
                    shared.inspect();
                } catch (Throwable value) {
                    error.set(value);
                }
            });
            try {
                thread.join();
            } catch (InterruptedException failure) {
                throw new AssertionError(failure);
            }
            require(error.get() instanceof WrongThreadException, "actual Java Thread confinement");
        }
    }
    private static void resources() {
        try (var registry =
                 NativeRegistry
                     .create(new NativeRegistry.Setup(1, 4, BYTES, BYTES, BYTES, WORK, BYTES))
                     .registry()
                     .orElseThrow();
             var shared = registry.share(BYTES).registry().orElseThrow()) {
            require(registry.add("abcd", Axis.LINEAR,
                                 (in, s, c) -> SteeringAlgorithm.Result.velocity(X), null)
                            .status() == Status.READY,
                    "exact shared setup admission");
            require(shared.add("x", Axis.LINEAR,
                               (in, s, c) -> SteeringAlgorithm.Result.velocity(X), null)
                                .status() == Status.MEMORY_LIMIT &&
                        shared.inspect().keyBytes() == 4,
                    "sharing never resets setup caps or counts");
        }
        var small =
            NativeRegistry.create(new NativeRegistry.Setup(1, 4, BYTES, BYTES, BYTES, WORK, 0));
        require(small.registry().isEmpty() && small.report().status() == Status.MEMORY_LIMIT,
                "control cap");
        try (var registry = registry(0)) {
            int[] calls = {0};
            registry.add(CUSTOM, Axis.LINEAR, (in, s, c) -> {
                calls[0]++;
                return SteeringAlgorithm.Result.velocity(X);
            }, null);
            var refused = registry.evaluate(input(), List.of(term(CUSTOM, 1)), LIMITS);
            require(refused.detail() == Detail.MEMORY_LIMIT && refused.failure().isEmpty() &&
                        calls[0] == 0,
                    "callback descriptor cap");
        }
        try (var registry = registry()) {
            require(registry.share(0).report().status() == Status.MEMORY_LIMIT, "share cap");
            var noEntry = registry.evaluate(input(), List.of(term("rgn.seek", 1)),
                                            new NativeRegistry.Limits(16, 4096, BYTES, BYTES, 0));
            require(noEntry.detail() == Detail.WORK_LIMIT && noEntry.statistics().isEmpty(),
                    "work cap");
            require(registry.evaluate(input(), List.of(term("rgn.seek", 1)),
                                      new NativeRegistry.Limits(16, 4096, 0, BYTES, WORK))
                            .detail() == Detail.MEMORY_LIMIT,
                    "conversion cap");
            registry.add("host.work", Axis.LINEAR, (in, s, c) -> {
                require(!c.consume(c.remainingWork() + 1), "real overdraw");
                return SteeringAlgorithm.Result.velocity(X);
            }, null);
            var work = registry.evaluate(input(), List.of(term("host.work", 1)), LIMITS);
            require(work.detail() == Detail.WORK_LIMIT && work.failure().isEmpty(),
                    "ignored overdraw latched " + work);
            registry.add("host.memory", Axis.LINEAR, (in, s, c) -> {
                c.allocate(BYTES * 2, 8);
                return SteeringAlgorithm.Result.velocity(X);
            }, null);
            var memory = registry.evaluate(input(), List.of(term("host.memory", 1)), LIMITS);
            require(memory.detail() == Detail.MEMORY_LIMIT && memory.failure().isEmpty(),
                    "technical refusal not fake host cause " + memory);
            var original = new IllegalArgumentException("host failure after scratch refusal");
            registry.add("host.both", Axis.LINEAR, (in, s, c) -> {
                expect(IllegalStateException.class, () -> c.allocate(BYTES * 2, 8));
                throw original;
            }, null);
            var both = registry.evaluate(input(), List.of(term("host.both", 1)), LIMITS);
            require(
                both.detail() == Detail.MEMORY_LIMIT && both.failure().orElseThrow() == original,
                "actual host exception is preserved independently of the resource refusal " + both);
        }
    }
    private static NativeChoice recipe(String key) {
        return NativeChoice
            .builtinRecipe(new Axes(Optional.empty(), Optional.empty(), Optional.of(key),
                                    Optional.empty(), Optional.empty(), Optional.empty(), false),
                           new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    private static NativeProfile profile(Optional<NativeChoice> choice) {
        var settings = new NativeProfile.Settings(
            "rgn.astar", new NavigationRequest.Search(16, 32, BYTES),
            new NavigationSections.Checks(BYTES, 1e-6, 1e-6),
            new NavigationSections.Sequence(8, BYTES, BYTES),
            new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.empty()), BYTES,
            Optional.empty(), Optional.of(settings()), Optional.empty(), Optional.empty(),
            Optional.empty(), choice, NativeProfile.Domains.GROUND_AND_VOLUME);
        var policy = new NativeProfile.Policy(true, true, true, true, true, true, true, true, true,
                                              true, true, true);
        var input = new NativeProfile.Input(
            settings, NativeProfile.Overrides.none(),
            new ProfileComposition.Revisions(new Revision(10, 1), new Revision(11, 1),
                                             new Revision(12, 1)),
            Optional.empty(), Optional.empty(), policy, Optional.of(policy), Optional.empty(),
            Optional.empty());
        var limits = new NativeProfile.SetupLimits(
            WORK, BYTES, new NativeProfile.ConversionLimits(BYTES, 4096, 16, 16),
            new ProfileComposition.CaptureLimits(4096, 16, 16, 16, 16, BYTES),
            new ProfileComposition.StagingLimits(4096, 16, BYTES, 16),
            new NativeProfile.ResolutionLimits(4096, 16, 4096, 16, BYTES, 16, BYTES));
        var result = NativeProfile.create(input, limits);
        require(result.report().status() == Status.READY, "profile " + result);
        return result.profile().orElseThrow();
    }
    private static void consumers() {
        richInputs();
        try (var registry = registry(); var profile = profile(Optional.empty())) {
            var result = registry.steer(profile, BODY, .1, Optional.of(EPOCH),
                                        List.of(term("rgn.seek", 1)), LIMITS);
            ready(result);
            require(result.configuration().orElseThrow().equals(new Revision(12, 1)),
                    "actual configured builder provenance");
            for (var axis :
                 List.of(Axis.RADIAL, Axis.TANGENTIAL, Axis.NORMAL, Axis.ANGULAR, Axis.DRIVE)) {
                String key = "host." + axis.name();
                registry.add(key, axis, (in, s, c) -> {
                    c.consume(1);
                    if (axis == Axis.NORMAL)
                        require(in.plane() != null && in.plane().normal().equals(Y),
                                "normalized plane");
                    if (axis == Axis.ANGULAR)
                        require(in.facing() != null && in.facing().epoch().equals(EPOCH),
                                "facing epoch");
                    if (axis == Axis.DRIVE) {
                        require(in.drive() instanceof Steering.Coast, "drive variant");
                        return SteeringAlgorithm.Result.passive();
                    }
                    return SteeringAlgorithm.Result.velocity(axis == Axis.RADIAL       ? X
                                                             : axis == Axis.TANGENTIAL ? Z
                                                                                       : Y);
                }, null);
                Steering.ExtendedComposition composition;
                if (axis == Axis.TANGENTIAL)
                    composition = new Steering.ExtendedComposition(
                        new Steering.Composition(target(), null, key, Y, null), "rgn.seek", null,
                        null, OptionalDouble.empty(), null, null, null, null, COMPOSITION);
                else
                    composition = composition(
                        axis == Axis.RADIAL ? key : null, null,
                        axis == Axis.ANGULAR
                            ? new Steering.Facing(key,
                                                  new Steering.FacingObservation(X, ZERO, EPOCH, Y),
                                                  null, null, target(), null)
                            : null,
                        axis == Axis.NORMAL
                            ? new Steering.PlaneCorrection(key, ZERO, new Vec3(0, 3, 0), 1, EPOCH)
                            : null,
                        axis == Axis.DRIVE ? new Steering.Drive(key, EPOCH, new Steering.Coast())
                                           : null);
                var value = registry.compose(input(), composition, LIMITS);
                require(value.status() == Status.READY && value.failure().isEmpty(),
                        "axis " + axis + " " + value);
                if (axis == Axis.ANGULAR)
                    require(value.angularVelocity().orElseThrow().y() == 1, "angular result");
                if (axis == Axis.DRIVE)
                    require(value.passiveTranslation(), "passive drive");
            }
        }
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop");
             var program =
                 NativeChoice
                     .program(List.of(new NativeChoice.Branch(
                                  SteeringGuard.test(new Steering.Condition(
                                      Steering.SupportCondition.ABSENT, OptionalDouble.empty())),
                                  active)),
                              fallback,
                              new NativeChoice.ProgramLimits(8, 16, 8, BYTES, 8, BYTES, BYTES, WORK,
                                                             BYTES))
                     .choice()
                     .orElseThrow();
             var profile = profile(Optional.of(program))) {
            active.close();
            fallback.close();
            program.close();
            var observations = new AbstractList<Steering.ExtendedComposition>() {
                @Override
                public int size() {
                    return 2;
                }
                @Override
                public Steering.ExtendedComposition get(int index) {
                    require(index == 0, "inactive branch must not be read");
                    return composition(null, null, null, null, null);
                }
            };
            var result = registry.composeSteering(profile, BODY, .1, Optional.of(EPOCH),
                                                  observations, LIMITS);
            ready(result);
            require(result.branch().orElseThrow() == 0 && result.velocity().orElseThrow().x() == 4,
                    "native selected program");
            require(registry.steer(profile, BODY, .1, Optional.of(EPOCH),
                                   List.of(term("rgn.seek", 1)), LIMITS)
                            .status() != Status.READY,
                    "weighted terms cannot bypass configured program");
        }
    }
    private static void richInputs() {
        try (var registry = registry()) {
            var last = new AtomicReference<SteeringAlgorithm.Input>();
            for (var axis : List.of(Axis.LINEAR, Axis.ANGULAR, Axis.DRIVE))
                registry.add("rich." + axis, axis, (in, s, c) -> {
                    last.set(in);
                    c.consume(1);
                    return SteeringAlgorithm.Result.velocity(axis == Axis.ANGULAR ? Y : X);
                }, null);
            var motion =
                new Steering.TargetMotion(X, EPOCH.frame(), new Revision(Long.MIN_VALUE + 8, 3), 4,
                                          6, Steering.TimeModel.LINEAR);
            var target = new Steering.Target(new Vec3(8, 0, 0), motion);
            var lead = new Steering.Lead(new Vec3(.1, 0, 0), .25, 6);
            var radius = new Steering.RadiusProgram(EPOCH, 5, 2, 3);
            var ellipse = new Steering.Ellipse(X, 2, 3);
            var orbit = new Steering.Orbit(new Vec3(0, 2, 0), radius, ellipse, null);
            ready(registry.compose(input(),
                                   new Steering.ExtendedComposition(
                                       new Steering.Composition(target, null, null, null, null),
                                       "rich.LINEAR", null, null, OptionalDouble.empty(), null,
                                       orbit, lead, null, COMPOSITION),
                                   LIMITS));
            require(last.get().target().equals(target) &&
                        last.get().linearPlaneNormal().equals(Y) &&
                        last.get().radiusProgram().equals(radius) &&
                        last.get().ellipse().equals(ellipse) && last.get().lead().equals(lead),
                    "motion/orbit/lead complete native snapshot");
            var frame =
                new Steering.Frame(new Vec3(2, 0, 0), X, Y, ZERO, ZERO, EPOCH, new Revision(81, 2));
            ready(registry.compose(input(),
                                   new Steering.ExtendedComposition(
                                       new Steering.Composition(null, null, null, null, null),
                                       "rich.LINEAR", null, null, OptionalDouble.empty(), null,
                                       new Steering.Orbit(Y, null, null, frame), null, null,
                                       COMPOSITION),
                                   LIMITS));
            require(last.get().orbitFrame().equals(frame) &&
                        last.get().target().position().equals(frame.origin()) &&
                        last.get().target().motion() != null,
                    "frame-derived canonical target");
            var facing = new Steering.FacingObservation(X, ZERO, EPOCH, Y);
            var attitude = new Steering.FacingObservation(Z, ZERO, EPOCH, Y);
            var prediction = new Steering.Displacement(X, .1, EPOCH);
            var request = new Steering.Facing("rich.ANGULAR", facing, null, new Vec3(0, 2, 0), null,
                                              prediction);
            ready(registry.compose(input(),
                                   new Steering.ExtendedComposition(
                                       new Steering.Composition(null, null, null, null, request),
                                       null, null, null, OptionalDouble.empty(), null, null, null,
                                       new Steering.AttitudeTarget(attitude), COMPOSITION),
                                   LIMITS));
            require(last.get().facing().equals(facing) &&
                        last.get().attitudeTarget().equals(attitude) &&
                        last.get().displacementPrediction().equals(prediction) &&
                        last.get().reversalAxis().equals(Y),
                    "full angular observations");
            var angular = new Steering.AngularVelocityTarget(new Vec3(0, .2, 0), EPOCH);
            ready(registry.compose(
                input(),
                new Steering.ExtendedComposition(
                    new Steering.Composition(
                        null, null, null, null,
                        new Steering.Facing("rich.ANGULAR", facing, null, null, null, null)),
                    null, null, null, OptionalDouble.empty(), null, null, null, angular,
                    COMPOSITION),
                LIMITS));
            require(last.get().angularVelocityTarget().equals(angular), "angular rate variant");
            for (Steering.DriveTarget drive :
                 List.of(new Steering.Direction(X, 2), new Steering.Velocity(Y),
                         new Steering.DirectedAcceleration(X, 2), new Steering.Acceleration(Y),
                         new Steering.Brake(2), new Steering.Coast())) {
                ready(registry.compose(input(),
                                       composition(null, null, null, null,
                                                   new Steering.Drive("rich.DRIVE", EPOCH, drive)),
                                       LIMITS));
                require(last.get().drive().equals(drive), "drive variant " + drive);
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
        System.out.println("JNI steering " + args[1] + " passed");
    }
}
