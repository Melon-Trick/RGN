// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.WrongThreadException;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringPhase.Acquired;
import rgn.motion.steering.SteeringPhase.Boundary;
import rgn.motion.steering.SteeringPhase.Direct;
import rgn.motion.steering.SteeringPhase.Guarded;
import rgn.motion.steering.SteeringPhase.Intent;
import rgn.motion.steering.SteeringPhase.NextPhase;
import rgn.motion.steering.SteeringPhase.ProfileLimits;
import rgn.motion.steering.SteeringPhase.ProfileNextPhase;
import rgn.motion.steering.SteeringPhase.Selected;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.motion.steering.SteeringRegistry.RegistryException;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.SteeringRecipePhaseContract.apply;
import static rgn.SteeringRecipePhaseContract.arrival;
import static rgn.SteeringRecipePhaseContract.drive;
import static rgn.SteeringRecipePhaseContract.ready;
import static rgn.SteeringRecipePhaseContract.request;

/** Custom calculations through the existing physical phase, independent integration and receipts. */
public final class SteeringPhaseRegistryContract {
    private static final ProfileLimits LIMITS = new ProfileLimits(65536, 64, 64, 65536, 32768);
    private SteeringPhaseRegistryContract() {}
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static final class Algorithm implements SteeringAlgorithm {
        int calls;
        boolean workFailure, memoryFailure;
        RuntimeException error;
        Runnable reenter;
        Context expired;
        MemorySegment scratch;
        public Result calculate(Input input, Settings settings, Context context) {
            ++calls;
            expired = context;
            require(context.consume(1) && settings.maximumSpeed() == 3,
                    "resolved native settings and original work grant");
            if (reenter != null) {
                var action = reenter;
                reenter = null;
                action.run();
            }
            if (error != null)
                throw error;
            if (workFailure)
                context.consume(Long.MAX_VALUE);
            if (memoryFailure) {
                try {
                    context.allocate(1 << 20, 8);
                } catch (RegistryException ignored) {
                }
            } else
                scratch = context.allocate(16, 8);
            // Canned preference for this fixture, not a duplicate native steering algorithm.
            boolean ground = input.observed().support().isPresent();
            return Result.velocity(new Vec3(2, ground ? 0 : 1, ground ? 0 : .5));
        }
    }
    private static SteeringRegistry registry(Algorithm algorithm) {
        var selected =
            SteeringRegistry.create(new SteeringRegistry.Limits(2, 128, 4096, 8192, 8192))
                .registry()
                .orElseThrow();
        try {
            for (var key : List.of("host.first", "host.second"))
                require(selected.add(key, SteeringRegistry.Axis.LINEAR, algorithm).status() ==
                            Status.READY,
                        "register phase calculation");
            return selected;
        } catch (RuntimeException | Error failure) {
            selected.close();
            throw failure;
        }
    }
    private static SteeringRecipe recipe(SteeringRegistry registry, String key) {
        return SteeringRecipe.builder(new SteeringRecipe.Limits(128, 8192, 4096, 2048))
            .linear(key)
            .build(registry)
            .recipe()
            .orElseThrow();
    }
    private static Steering.Condition condition() {
        return new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(.5));
    }
    private static SteeringProgram program(SteeringRegistry registry) {
        try (var first = recipe(registry, "host.first");
             var second = recipe(registry, "host.second");
             var builder = SteeringProgram.builder(new SteeringProgram.Limits(
                 new SteeringGuard.Limits(4, 8, 4), 8192, 4, 8192, 8192, 8192, 32768))) {
            return builder.when(SteeringGuard.test(condition()), first)
                .otherwise(second)
                .build()
                .program()
                .orElseThrow();
        }
    }
    private static NavigationProfile profile(boolean ground, SteeringProgram program) {
        var sections = NavigationSections.builder()
                           .checks(new NavigationSections.Checks(65536, .001, .002))
                           .execution(new NavigationSections.Execution(.01, .02, .003, .125, 65536))
                           .steering(new NavigationSections.SteeringSettings(
                               ProfileSteeringContract.steeringSettings(false), 4, 65536,
                               new Steering.CompositionSettings(OptionalDouble.empty(),
                                                                OptionalDouble.empty()),
                               Optional.empty()));
        if (program != null)
            sections.steeringProgram(program);
        var key = request(ground, LIMITS).movement();
        return ProfileRequestContract.root(
            ProfileRequestContract.builder()
                .movements(List.of(new NavigationProfile.NamedMove(
                               key, ProfileSteeringContract.model(ground), OptionalDouble.empty())),
                           List.of(key))
                .configuration(sections.build(),
                               new NavigationProfile.ConfigurationLimits(128, 0, 0)));
    }
    private static Steering.ExtendedComposition observations(boolean ground, String key) {
        var base = request(ground, LIMITS).composition();
        return new Steering.ExtendedComposition(base.axes(), key, null, null,
                                                OptionalDouble.empty(), null, null, null, null,
                                                base.settings());
    }
    private static final class Source implements SteeringProgram.ObservationSource {
        final boolean ground;
        int calls;
        RuntimeException error;
        Source(boolean ground) {
            this.ground = ground;
        }
        public SteeringProgram.Observation acquire(SteeringProgram.Acquisition selected) {
            ++calls;
            if (error != null)
                throw error;
            require(selected.recipe().linear().orElseThrow().equals(
                        selected.branch() == 0 ? "host.first" : "host.second") &&
                        selected.consume(1),
                    "actual native conditional recipe, data only");
            return SteeringProgram.Observation.ready(observations(ground, null));
        }
    }
    private static Intent intent(boolean ground, int kind) {
        var first = observations(ground, "host.first");
        var second = observations(ground, "host.second");
        return switch (kind) {
            case 0 -> new Direct(first);
            case 1 -> new Direct(observations(ground, null));
            case 2 ->
                new Selected(new Steering.Selection(
                    List.of(new Steering.Branch(condition(), first)), second, 1));
            case 3 ->
                new Guarded(SteeringGuard.selection(new SteeringGuard.Limits(4, 8, 4))
                                .when(SteeringGuard.test(condition()), first)
                                .otherwise(second));
            case 4 -> new Acquired(new Source(ground));
            default -> throw new AssertionError("fixture kind");
        };
    }
    private static SteeringPhase.Preparation
    prepare(boolean ground, NavigationProfile profile, SteeringRegistry registry,
            SteeringRecipe recipe, SteeringProgram program, Intent intent,
            ProfileSteeringContract.Host host, Boundary boundary) {
        if (profile != null) {
            var input = request(ground, LIMITS).usingRegistry(registry).withIntent(intent);
            return recipe != null ? profile.prepareSteeringPhase(recipe, input, host, boundary)
                                  : profile.prepareSteeringPhase(input, host, boundary);
        }
        var input = standalone(ground).usingRegistry(registry).withIntent(intent);
        return program != null ? program.preparePhase(input, host, boundary)
        : recipe != null       ? recipe.preparePhase(input, host, boundary)
                               : SteeringPhase.prepare(input, host, boundary);
    }
    private static SteeringPhase.Request standalone(boolean ground) {
        var input = SteeringRecipePhaseContract.standalone(ground);
        var limits = input.limits();
        // This host calculation explicitly allocates scratch; the integrated-only
        // fixture intentionally declares zero. No runtime grant is enlarged.
        var configured = new Steering.Limits(limits.maximumTerms(), limits.maximumKeyBytes(),
                                             limits.maximumWireBytes(),
                                             limits.maximumConversionBytes(), 4096, limits.work());
        return new SteeringPhase.Request(input.world(), input.body(), input.execution(),
                                         input.configuration(), input.observed(), input.duration(),
                                         input.steering(), configured, input.physical(),
                                         input.model(), input.intent(), input.responses());
    }
    private static ExecutionDriver driver(boolean ground) {
        var input = request(ground, LIMITS);
        return new ExecutionDriver(input.observed().body(), input.world().source(),
                                   input.observed().state());
    }
    private static Boundary boundary(long version) {
        return new Boundary(new Revision(19001, version),
                            (permit, body, movement, trajectory, work)
                                -> new SteeringPhase.BoundaryProof(
                                    trajectory.bounds(0, movement.duration()).status(), 1));
    }
    private static void realization() {
        for (boolean ground : List.of(true, false))
            for (boolean profiled : List.of(true, false))
                for (int kind = 0; kind < 5; ++kind) {
                    var algorithm = new Algorithm();
                    try (var registry = registry(algorithm);
                         var program = kind == 4 ? program(registry) : null;
                         var recipe = kind == 1 ? recipe(registry, "host.first") : null;
                         var profile = profiled ? profile(ground, program) : null;
                         var phase = ready(prepare(ground, profile, registry, recipe, program,
                                                   intent(ground, kind),
                                                   new ProfileSteeringContract.Host(), null))) {
                        require(algorithm.calls == 1, "one selected calculation for each intent");
                        require(!algorithm.scratch.scope().isAlive(),
                                "native scratch expires on return");
                        try {
                            algorithm.expired.remainingWork();
                            throw new AssertionError("callback credit context survived its scope");
                        } catch (IllegalStateException expected) {
                        }
                        if (recipe != null)
                            recipe.close();
                        if (program != null)
                            program.close();
                        if (profile != null)
                            profile.close();
                        registry.close();
                        var driver = driver(ground);
                        drive(phase, driver, false);
                        arrival(phase, driver, ground);
                    }
                }
    }
    private static void validity() {
        var algorithm = new Algorithm();
        try (var registry = registry(algorithm)) {
            var host = new ProfileSteeringContract.Host();
            host.blocked = true;
            var refused = SteeringPhase.prepare(
                standalone(true).usingRegistry(registry).withIntent(intent(true, 0)), host);
            require(refused.diagnostics().status() == Status.COLLISION &&
                        refused.phase().isEmpty() && algorithm.calls == 1 && host.validations == 1,
                    "preference does not bypass physical refusal");
            var legacy = SteeringPhase.prepare(standalone(true).withIntent(intent(true, 0)), host);
            require(legacy.diagnostics().status() != Status.READY && algorithm.calls == 1,
                    "custom key never selects an ambient registry");
            var input = standalone(true)
                            .usingRegistry(registry)
                            .withIntent(intent(true, 0))
                            .withResponses(new SteeringPhase.ResponseSettings(
                                null, OptionalDouble.empty(), OptionalDouble.empty()));
            require(input.registry().orElseThrow() == registry,
                    "transforms preserve explicit choice");
            registry.close();
            try {
                SteeringPhase.prepare(input, host);
                throw new AssertionError("closed explicit registry ignored");
            } catch (IllegalStateException expected) {
                require(algorithm.calls == 1, "closed owner refused before calculation");
            }
        }
    }
    private static void callbacks() {
        var algorithm = new Algorithm();
        try (var registry = registry(algorithm); var program = program(registry)) {
            var host = new ProfileSteeringContract.Host();
            var input = standalone(true).usingRegistry(registry).withIntent(intent(true, 0));
            algorithm.reenter = () -> {
                try {
                    registry.close();
                    throw new AssertionError("closed active callback");
                } catch (RegistryException expected) {
                    require(expected.status() == Status.REENTRANT, "close in calculation");
                }
                require(SteeringPhase.prepare(input, host).diagnostics().status() ==
                            Status.REENTRANT,
                        "recursive preparation cannot clear the active failure sink");
            };
            try (var phase = ready(SteeringPhase.prepare(input, host))) {
            }
            var cause = new IllegalArgumentException("phase calculation failure");
            algorithm.error = cause;
            try {
                SteeringPhase.prepare(input, host);
                throw new AssertionError("calculation exception swallowed");
            } catch (ExecutionException expected) {
                require(expected.status() == Status.CALLBACK_FAILURE &&
                            expected.getCause() == cause,
                        "original calculation cause");
            }
            algorithm.error = null;
            var source = new Source(true);
            source.error = cause;
            try {
                program.preparePhase(input.withIntent(new Acquired(source)), host);
                throw new AssertionError("data exception swallowed");
            } catch (ExecutionException expected) {
                require(expected.status() == Status.CALLBACK_FAILURE &&
                            expected.getCause() == cause,
                        "original acquisition cause");
            }
            try (var phase = ready(SteeringPhase.prepare(input, host))) {
            }
        }
    }
    private static void resources() {
        for (boolean memory : List.of(true, false)) {
            var algorithm = new Algorithm();
            algorithm.memoryFailure = memory;
            algorithm.workFailure = !memory;
            try (var registry = registry(algorithm)) {
                var host = new ProfileSteeringContract.Host();
                var refused = SteeringPhase.prepare(
                    standalone(true).usingRegistry(registry).withIntent(intent(true, 0)), host);
                require(refused.diagnostics().status() ==
                                (memory ? Status.MEMORY_LIMIT : Status.WORK_LIMIT) &&
                            refused.phase().isEmpty() && host.resolves == 0,
                        "ignored native quota refusal cannot publish a movement");
                algorithm.memoryFailure = algorithm.workFailure = false;
                try (var phase = ready(SteeringPhase.prepare(
                         standalone(true).usingRegistry(registry).withIntent(intent(true, 0)),
                         host))) {
                }
            }
        }
    }
    private static void continuation() throws Exception {
        for (boolean ground : List.of(true, false))
            for (boolean profiled : List.of(true, false))
                for (int fault = 0; fault < 3; ++fault) {
                    var algorithm = new Algorithm();
                    var host = new ProfileSteeringContract.Host();
                    try (var registry = registry(algorithm); var program = program(registry);
                         var profile = profiled ? profile(ground, program) : null;
                         var phase = ready(prepare(ground, profile, registry, null, program,
                                                   intent(ground, 4), host, boundary(1)))) {
                        registry.close();
                        program.close();
                        if (profile != null)
                            profile.close();
                        var driver = driver(ground);
                        drive(phase, driver, true);
                        var frontier = phase.frontier().value().orElseThrow();
                        try (var nextRegistry = registry(algorithm)) {
                            var source = new Source(ground);
                            var next =
                                new NextPhase(.5, standalone(ground).model(), new Acquired(source))
                                    .usingRegistry(nextRegistry);
                            var profileNext =
                                new ProfileNextPhase(request(ground, LIMITS).movement(), .5,
                                                     new Acquired(source), null)
                                    .usingRegistry(nextRegistry);
                            var other = new AtomicReference<Throwable>();
                            var thread = new Thread(() -> {
                                try {
                                    if (profiled)
                                        phase.continueProfilePhase(frontier, profileNext, host);
                                    else
                                        phase.continuePhase(frontier, next, host);
                                } catch (Throwable failure) {
                                    other.set(failure);
                                }
                            });
                            thread.start();
                            thread.join();
                            require(other.get() instanceof ExecutionException failure &&
                                        failure.status() == Status.WRONG_THREAD &&
                                        failure.getCause() instanceof WrongThreadException &&
                                        source.calls == 0 && algorithm.calls == 1,
                                    "foreign-thread continuation refused before either callback");
                            var continued =
                                profiled ? phase.continueProfilePhase(frontier, profileNext, host,
                                                                      boundary(2))
                                         : phase.continuePhase(frontier, next, host, boundary(2));
                            require(
                                continued.diagnostics().status() == Status.READY &&
                                    continued.diagnostics().branch().orElseThrow() == 1 &&
                                    source.calls == 1 && algorithm.calls == 2,
                                "fresh branch and explicit replacement registry ground=" + ground +
                                    " profile=" + profiled + " report=" + continued.diagnostics() +
                                    " source=" + source.calls + " calculations=" + algorithm.calls);
                            nextRegistry.close();
                            apply(phase, driver, continued.proposal().command().orElseThrow());
                            drive(phase, driver, true);
                            require(phase.frontier().value().orElseThrow().remainingWork() <
                                        frontier.remainingWork(),
                                    "same original work grant");
                            try (var failingRegistry = registry(algorithm)) {
                                algorithm.workFailure = fault == 0;
                                var cause = new IllegalArgumentException(
                                    "continuation calculation failure");
                                algorithm.error = fault == 1 ? cause : null;
                                host.blocked = fault == 2;
                                var current = phase.frontier().value().orElseThrow();
                                try {
                                    var refused =
                                        profiled
                                            ? phase.continueProfilePhase(
                                                  current,
                                                  profileNext.usingRegistry(failingRegistry), host)
                                            : phase.continuePhase(
                                                  current, next.usingRegistry(failingRegistry),
                                                  host);
                                    require(fault != 1 &&
                                                refused.diagnostics().status() ==
                                                    (fault == 0 ? Status.WORK_LIMIT
                                                                : Status.COLLISION) &&
                                                refused.proposal().command().isEmpty(),
                                            "refused continuation has no implicit effect");
                                } catch (ExecutionException expected) {
                                    require(fault == 1 &&
                                                expected.status() == Status.CALLBACK_FAILURE &&
                                                expected.getCause() == cause,
                                            "continuation keeps original calculation cause");
                                }
                                require(
                                    phase.execution().report().interruptionRequested(),
                                    "failed continuation requests stop without releasing authority");
                            }
                            var stop = phase.execution()
                                           .propose(driver.current, .125)
                                           .command()
                                           .orElseThrow();
                            require(stop.kind() == CommandKind.INTERRUPT,
                                    "explicit stop after refusal");
                            apply(phase, driver, stop);
                            require(phase.execution().report().authority() == Authority.FREE,
                                    "release only after observed stop");
                        }
                    }
                }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        GroundPlanner.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "realization" -> realization();
        case "validity" -> validity();
        case "callbacks" -> callbacks();
        case "resources" -> resources();
        case "continuation" -> continuation();
        default -> throw new IllegalArgumentException("Unknown phase registry category");
        }
        System.out.println("PASS registered Java phase " + category);
    }
}
