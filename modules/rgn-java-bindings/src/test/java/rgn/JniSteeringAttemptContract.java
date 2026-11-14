// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.Optional;
import java.util.concurrent.atomic.AtomicReference;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry.Axis;
import rgn.movement.MovementStatus;
import rgn.movement.MovementRefusal;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.support.Revision;
import rgn.support.Status;

/** Per-attempt borrowing, bound by the actual recipe, with existing host physics and receipts. */
public final class JniSteeringAttemptContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final String KEY = "host.attempt", OTHER = "host.next";
    private static final Revision EXECUTION = new Revision(500, 1), PERMIT = new Revision(800, 1);
    private static final NativeInputs.Limits INPUTS =
        new NativeInputs.Limits(16, 4096, BYTES, BYTES);
    private static void require(boolean value, String message) {
        if (!value)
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
    private static final class Algorithm {
        double speed;
        int calls;
        boolean overdraw;
        RuntimeException error;
        SteeringAlgorithm.Context context;
        Algorithm(double speed) { this.speed = speed; }
        SteeringAlgorithm.Result calculate(SteeringAlgorithm.Input input,
                                           SteeringAlgorithm.Settings settings,
                                           SteeringAlgorithm.Context current) {
            context = current;
            calls++;
            current.consume(2);
            if (error != null)
                throw error;
            if (overdraw)
                require(!current.consume(current.remainingWork() + 1), "actual grant overdraw");
            return SteeringAlgorithm.Result.velocity(new Vec3(speed, 0, 0));
        }
    }
    private static NativeRegistry registry(String key, Algorithm algorithm) {
        var registry = JniSteeringExecutionContract.registry();
        require(registry.add(key, Axis.LINEAR, algorithm::calculate,
                             (i, s, c) -> SteeringAlgorithm.Validation.ready())
                        .status() == Status.READY,
                "custom registry setup");
        return registry;
    }
    private static NativeChoice recipe(String key, NativeRegistry registry) {
        var axes =
            new SteeringRecipe.Axes(Optional.empty(), Optional.empty(), Optional.of(key),
                                    Optional.empty(), Optional.empty(), Optional.empty(), false);
        return NativeChoice
            .recipe(axes, new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES), registry)
            .choice()
            .orElseThrow();
    }
    private static NativeInputs.Request bound(NativeChoice recipe, Observation current) {
        return new NativeInputs.BoundComposition(
            recipe, JniSteeringExecutionContract.direct(null, current).value());
    }
    private static void refused(NativeSteeringExecution.Continued value, Status status) {
        require(value.report().status() == status && !value.report().committed() &&
                    value.outcome().command().isEmpty(),
                "attempt refused " + status + " " + value.report());
    }
    private static final class Fixture implements AutoCloseable {
        final Algorithm original = new Algorithm(.5);
        final NativeRegistry registry = registry(KEY, original);
        final NativeChoice recipe = recipe(KEY, registry);
        final NativeModel model = JniSteeringExecutionContract.model();
        final ExecutionDriver driver = JniSteeringExecutionContract.driver(false);
        final JniSteeringExecutionContract.World world = new JniSteeringExecutionContract.World();
        final NativeSteeringExecution execution;
        Fixture() { this(WORK, false); }
        Fixture(long work, boolean profile) {
            var attempt = new NativeSteeringExecution.Attempt(
                driver.current, 1, EXECUTION, Optional.of(PERMIT), bound(recipe, driver.current));
            var limits = new NativeSteeringExecution.Limits(work, BYTES, BYTES);
            if (profile) {
                try (var values = JniSteeringExecutionContract.profile(Optional.empty(), false)) {
                    execution = JniSteeringExecutionContract.owner(NativeSteeringExecution.create(
                        values, registry, model, world, attempt, limits, INPUTS));
                }
            } else
                execution = JniSteeringExecutionContract.owner(NativeSteeringExecution.createLocal(
                    JniStandaloneSteeringContract.configuration(Optional.empty()), registry, model,
                    world, attempt, limits, INPUTS));
        }
        Observation start() {
            JniExecutionContract.begin(execution, driver);
            return frontier();
        }
        Observation frontier() {
            for (int i = 0; execution.frontier().isEmpty() && i < 8; ++i) {
                var command = JniExecutionContract.command(execution.propose(driver.current, .25));
                execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
            }
            var value = execution.frontier().orElseThrow();
            require(value.equals(driver.current), "confirmed frontier");
            return value;
        }
        NativeSteeringExecution.Continued next(NativeInputs.Request request,
                                               NativeRegistry selected, Optional<Revision> boundary,
                                               NativeInputs.Limits limits) {
            var next = new NativeSteeringExecution.Next(driver.current, 1, boundary, request);
            if (selected != null)
                next = next.usingRegistry(selected);
            return execution.continueWith(model, next, limits);
        }
        void apply(NativeSteeringExecution.Continued result) {
            var command = JniExecutionContract.command(result.outcome());
            require(command.execution().equals(EXECUTION), "one original authority");
            execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
        }
        @Override
        public void close() {
            if (execution.pending().command().isPresent()) {
                var command = execution.pending().command().orElseThrow();
                execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
            }
            if (driver.current.owner().isPresent())
                JniExecutionContract.stop(execution, driver);
            execution.close();
            recipe.close();
            model.close();
            registry.close();
        }
    }
    private static void composition() {
        for (int mode = 0; mode < 3; ++mode) {
            var alternative = new Algorithm(.75);
            var key = mode == 0 ? KEY : OTHER;
            try (var f = new Fixture(WORK, mode == 2); var registry = registry(key, alternative);
                 var recipe = recipe(key, registry)) {
                var before = f.start();
                var input = mode == 0 ? JniSteeringExecutionContract.direct(key, before)
                                      : bound(recipe, before);
                var next = f.next(input, registry, Optional.of(new Revision(800, 2)), INPUTS);
                require(next.report().committed() && f.driver.current.equals(before) &&
                            f.original.calls == 1 && alternative.calls == 1,
                        "selected registry/recipe calculate without mutation or effects");
                f.apply(next);
                f.frontier();
                require(Math.abs(f.driver.current.state().velocity().x() - .75) <= 1e-6,
                        "actual next registry controls physical velocity");
                var last = f.next(JniSteeringExecutionContract.direct(KEY, f.driver.current), null,
                                  Optional.empty(), INPUTS);
                require(last.report().committed() && f.original.calls == 2 &&
                            alternative.calls == 1,
                        "per-attempt registry and recipe never replace retained settings");
                f.apply(last);
                JniExecutionContract.finish(f.execution, f.driver);
                require(f.driver.current.owner().isEmpty() &&
                            Math.abs(f.driver.current.state().velocity().x() - .5) <= 1e-6,
                        "retained registry used on following phase " + f.driver.current);
            }
        }
    }
    @SuppressWarnings({"rawtypes", "unchecked"})
    private static Optional<NativeRegistry> forgedRegistry() {
        return (Optional)Optional.of("not a native registry");
    }
    private static void contracts() {
        try (var f = new Fixture(); var active = JniStandaloneSteeringContract.recipe("rgn.seek");
             var fallback = JniStandaloneSteeringContract.recipe("rgn.stop");
             var program = JniStandaloneSteeringContract.program(active, fallback)) {
            var at = f.start();
            var resolves = f.world.resolves;
            expect(NullPointerException.class,
                   ()
                       -> new NativeSteeringExecution.Next(at, 1, Optional.empty(),
                                                           bound(f.recipe, at), null));
            expect(IllegalArgumentException.class,
                   ()
                       -> f.execution.continueWith(
                           f.model,
                           new NativeSteeringExecution.Next(at, 1, Optional.empty(),
                                                            bound(f.recipe, at), forgedRegistry()),
                           INPUTS));
            refused(f.next(bound(program, at), null, Optional.empty(), INPUTS), Status.INVALID);
            refused(
                f.next(new NativeInputs.BoundComposition(
                           f.recipe, JniSteeringExecutionContract.direct("rgn.stop", at).value()),
                       null, Optional.empty(), INPUTS),
                Status.INVALID);
            require(f.world.resolves == resolves && f.driver.current.equals(at),
                    "incompatible kind/axis refused before endpoint or effect");
            for (boolean useProfile : new boolean[] {false, true}) {
                var attempt = new NativeSteeringExecution.Attempt(
                    JniSteeringExecutionContract.driver(false).current, 1, EXECUTION,
                    Optional.empty(),
                    bound(f.recipe, JniSteeringExecutionContract.driver(false).current));
                var world = new JniSteeringExecutionContract.World();
                NativeSteeringExecution.Build bad;
                if (useProfile) {
                    try (var profile =
                             JniSteeringExecutionContract.profile(Optional.of(active), false)) {
                        bad = NativeSteeringExecution.create(
                            profile, f.registry, f.model, world, attempt,
                            new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS);
                    }
                } else
                    bad = NativeSteeringExecution.createLocal(
                        JniStandaloneSteeringContract.configuration(Optional.of(active)),
                        f.registry, f.model, world, attempt,
                        new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS);
                require(bad.report().status() == Status.INVALID && bad.execution().isEmpty() &&
                            world.resolves == 0,
                        "explicit recipe cannot replace configured choice");
            }
            var accepted = f.next(bound(f.recipe, at), null, Optional.empty(), INPUTS);
            require(accepted.report().committed(), "refused attempts preserve original frontier");
            f.apply(accepted);
            JniExecutionContract.finish(f.execution, f.driver);
        }
        try (var f = new Fixture(); var missing = JniSteeringExecutionContract.registry()) {
            var at = f.start();
            refused(f.next(JniSteeringExecutionContract.direct(KEY, at), missing, Optional.empty(),
                           INPUTS),
                    Status.UNSUPPORTED);
            require(
                f.driver.current.equals(at) && f.original.calls == 1 &&
                    JniExecutionContract.snapshot(f.execution.execution()).interruptionRequested(),
                "unknown key has no fallback and requires an explicit settled interruption");
            var blocked = f.next(bound(f.recipe, at), null, Optional.empty(), INPUTS);
            require(!blocked.report().committed() && f.original.calls == 1,
                    "failed physical preparation cannot silently retry");
        }
    }
    private static void ownership() throws Exception {
        var algorithm = new Algorithm(.75);
        try (var f = new Fixture(); var registry = registry(OTHER, algorithm);
             var recipe = recipe(OTHER, registry)) {
            var at = f.start();
            var threadFailure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    f.next(bound(recipe, at), registry, Optional.empty(), INPUTS);
                    threadFailure.set(new AssertionError("foreign thread accepted"));
                } catch (WrongThreadException expected) {
                } catch (Throwable error) {
                    threadFailure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(threadFailure.get() == null, "owner thread confinement");
            var foreign = new AtomicReference<NativeRegistry>();
            var ready = new CountDownLatch(1);
            var release = new CountDownLatch(1);
            var sourceThread = new Thread(() -> {
                try (var owned = registry(OTHER, new Algorithm(.75))) {
                    foreign.set(owned);
                    ready.countDown();
                    if (!release.await(10, TimeUnit.SECONDS))
                        throw new AssertionError("source owner cleanup timeout");
                } catch (Throwable error) {
                    threadFailure.set(error);
                    ready.countDown();
                }
            });
            sourceThread.start();
            try {
                require(ready.await(10, TimeUnit.SECONDS) && foreign.get() != null,
                        "foreign source initialized");
                expect(WrongThreadException.class,
                       () -> f.next(bound(recipe, at), foreign.get(), Optional.empty(), INPUTS));
            } finally {
                release.countDown();
                sourceThread.join();
            }
            require(threadFailure.get() == null && f.driver.current.equals(at),
                    "borrowed source preserves its own thread confinement");
            var next = f.next(bound(recipe, at), registry, Optional.empty(), INPUTS);
            require(next.report().committed(), "borrowed inputs admitted");
            expect(IllegalStateException.class, algorithm.context::remainingWork);
            registry.close();
            recipe.close();
            f.apply(next);
            JniExecutionContract.finish(f.execution, f.driver);
            require(f.driver.current.owner().isEmpty() &&
                        Math.abs(f.driver.current.state().velocity().x() - .75) <= 1e-6,
                    "borrowed registry/recipe need not remain open during effects");
        }
        try (var f = new Fixture(); var closed = registry(OTHER, new Algorithm(.75))) {
            var at = f.start();
            closed.close();
            expect(IllegalStateException.class,
                   ()
                       -> f.next(JniSteeringExecutionContract.direct(OTHER, at), closed,
                                 Optional.empty(), INPUTS));
            require(f.driver.current.equals(at) && f.execution.pending().command().isEmpty(),
                    "closed override cannot change authority");
        }
    }
    private static void resources() {
        long needed;
        try (var f = new Fixture()) {
            f.start();
            var next = f.next(bound(f.recipe, f.driver.current), null, Optional.empty(), INPUTS);
            require(next.report().committed(), "resource baseline");
            needed = next.report().totalWork();
            f.apply(next);
            JniExecutionContract.finish(f.execution, f.driver);
        }
        for (boolean exact : new boolean[] {true, false}) {
            try (var f = new Fixture(needed - (exact ? 0 : 1), false)) {
                var at = f.start();
                var next = f.next(bound(f.recipe, at), null, Optional.empty(), INPUTS);
                require(next.report().totalWork() <= needed - (exact ? 0 : 1) &&
                            (!exact || next.report().totalWork() == needed) &&
                            f.driver.current.equals(at),
                        "actual cumulative grant, no renewed credits or effects");
                if (exact) {
                    require(next.report().committed(), "exact native grant");
                    f.apply(next);
                } else
                    refused(next, Status.WORK_LIMIT);
            }
        }
        try (var f = new Fixture()) {
            var at = f.start();
            var explicit = new NativeInputs.BoundComposition(
                f.recipe, JniSteeringExecutionContract.direct(KEY, at).value());
            for (var limits : new NativeInputs.Limits[] {
                     new NativeInputs.Limits(0, 4096, BYTES, BYTES),
                     new NativeInputs.Limits(16, KEY.length() - 1, BYTES, BYTES),
                     new NativeInputs.Limits(16, 4096, 0, BYTES)}) {
                var before = f.world.resolves;
                var value = f.next(explicit, null, Optional.empty(), limits);
                require(!value.report().committed() && value.report().status() != Status.READY &&
                            f.world.resolves == before && f.driver.current.equals(at),
                        "bounded conversion refusal before endpoint/effect");
            }
            var next = f.next(explicit, null, Optional.empty(),
                              new NativeInputs.Limits(16, KEY.length(), BYTES, BYTES));
            require(next.report().committed(), "exact aggregate key bytes");
            f.apply(next);
            JniExecutionContract.finish(f.execution, f.driver);
        }
        var algorithm = new Algorithm(.75);
        algorithm.overdraw = true;
        try (var f = new Fixture(); var registry = registry(KEY, algorithm)) {
            var at = f.start();
            var before = f.world.resolves;
            refused(f.next(JniSteeringExecutionContract.direct(KEY, at), registry, Optional.empty(),
                           INPUTS),
                    Status.WORK_LIMIT);
            require(f.world.resolves == before && f.driver.current.equals(at),
                    "ignored callback overdraw cannot acquire endpoint");
        }
    }
    private static Observation frontier(NativeSteeringExecution execution, ExecutionDriver driver) {
        for (int i = 0; execution.frontier().isEmpty() && i < 8; ++i) {
            var command = JniExecutionContract.command(execution.propose(driver.current, .25));
            execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
        }
        var observed = execution.frontier().orElseThrow();
        require(observed.equals(driver.current), "confirmed retained frontier");
        return observed;
    }
    private static void consumers() {
        var algorithm = new Algorithm(.75);
        var cause = new IllegalStateException("attempt callback failure");
        algorithm.error = cause;
        try (var f = new Fixture(); var registry = registry(OTHER, algorithm);
             var recipe = recipe(OTHER, registry)) {
            var at = f.start();
            var failed = f.next(bound(recipe, at), registry, Optional.empty(), INPUTS);
            refused(failed, Status.CALLBACK_FAILURE);
            require(failed.report().failure().orElseThrow() == cause &&
                        f.driver.current.equals(at) && f.execution.pending().command().isEmpty(),
                    "first callback cause before adoption, no effects");
            require(JniExecutionContract.snapshot(f.execution.execution()).interruptionRequested(),
                    "native preparation failure requires interruption");
            var calls = algorithm.calls;
            algorithm.error = null;
            var refusedRetry = f.next(bound(recipe, at), registry, Optional.empty(), INPUTS);
            require(!refusedRetry.report().committed() && algorithm.calls == calls,
                    "failed authority cannot silently retry or release");
            JniExecutionContract.stop(f.execution, f.driver);
            require(f.driver.current.owner().isEmpty(),
                    "confirmed stop before an explicit new grant");
            long oldWork = f.execution.resources().work();
            var renewedId = new Revision(EXECUTION.identity(), 2);
            var initial = new NativeSteeringExecution.Attempt(f.driver.current, 1, renewedId,
                                                              Optional.of(PERMIT),
                                                              bound(f.recipe, f.driver.current));
            try (var renewed =
                     JniSteeringExecutionContract.owner(NativeSteeringExecution.createLocal(
                         JniStandaloneSteeringContract.configuration(Optional.empty()), f.registry,
                         f.model, f.world, initial,
                         new NativeSteeringExecution.Limits(WORK, BYTES, BYTES), INPUTS))) {
                JniExecutionContract.begin(renewed, f.driver);
                at = frontier(renewed, f.driver);
                var next = renewed.continueWith(
                    f.model,
                    new NativeSteeringExecution
                        .Next(at, 1, Optional.of(new Revision(800, 2)), bound(recipe, at))
                        .usingRegistry(registry),
                    INPUTS);
                require(next.report().committed(),
                        "explicit new authority can use a borrowed continuation");
                var command = JniExecutionContract.command(next.outcome());
                require(command.execution().equals(renewedId), "new explicit grant identity");
                renewed.acknowledge(new NativeExecution.Receipt(
                    command.execution(), command.sequence(), Disposition.UNKNOWN, Issue.NONE,
                    MovementStatus.READY, MovementRefusal.NONE, Optional.empty(),
                    command.regionalRevision(), command.regionalContinuation(),
                    command.coordination(), command.steeringBoundary()));
                calls = algorithm.calls;
                var blocked = renewed.continueWith(
                    f.model,
                    new NativeSteeringExecution.Next(at, 1, Optional.empty(), bound(recipe, at))
                        .usingRegistry(registry),
                    INPUTS);
                require(!blocked.report().committed() && blocked.outcome().command().isEmpty() &&
                            algorithm.calls == calls && f.driver.current.equals(at),
                        "unknown receipt prevents another calculation/adoption");
                expect(IllegalStateException.class, renewed::close);
                require(JniExecutionContract.snapshot(renewed.pending()).authority() ==
                            Authority.UNKNOWN,
                        "original unresolved authority retained");
                renewed.acknowledge(JniExecutionContract.apply(renewed, f.driver, command));
                at = frontier(renewed, f.driver);
                var last = renewed.continueWith(
                    f.model,
                    new NativeSteeringExecution.Next(at, 1, Optional.empty(),
                                                     JniSteeringExecutionContract.direct(KEY, at)),
                    INPUTS);
                require(last.report().committed(),
                        "confirmed receipt allows same-grant continuation");
                renewed.acknowledge(JniExecutionContract.apply(
                    renewed, f.driver, JniExecutionContract.command(last.outcome())));
                JniExecutionContract.finish(renewed, f.driver);
                require(failed.report().failure().orElseThrow() == cause &&
                            f.driver.current.owner().isEmpty() &&
                            f.execution.resources().work() == oldWork,
                        "historical cause and old grant stay unchanged after explicit recovery");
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
        System.out.println("JNI steering attempt " + args[1] + " passed");
    }
}
