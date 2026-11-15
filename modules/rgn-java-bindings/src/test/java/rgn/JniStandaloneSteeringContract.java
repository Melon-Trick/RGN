// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.motion.avoidance.NativeAvoidance;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.jni.navigation.steering.SteeringConfiguration;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.HostMovementModel;
import rgn.movement.MovementModel;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.navigation.configuration.NavigationSections;
import rgn.movement.Observation;
import rgn.support.Revision;
import rgn.support.Status;

/** Same real host physics/authority, with no NativeProfile or search settings input. */
public final class JniStandaloneSteeringContract {
    private static final long BYTES = 1048576, WORK = 1000000;
    private static final Revision CONFIGURATION = new Revision(12, 1),
                                  EXECUTION = new Revision(500, 1), PERMIT = new Revision(800, 1);
    private static final NativeInputs.Limits INPUTS =
        new NativeInputs.Limits(16, 4096, BYTES, BYTES);
    private static final NativeSteeringExecution.Limits LIMITS =
        new NativeSteeringExecution.Limits(WORK, BYTES, BYTES);
    static SteeringConfiguration configuration(Optional<NativeChoice> choice) {
        return new SteeringConfiguration(
            CONFIGURATION, new NavigationSections.Checks(BYTES, 1e-6, 1e-6),
            new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.empty()),
            JniSteeringExecutionContract.steeringSettings(), choice, Optional.empty());
    }
    static NativeChoice recipe(String key) {
        var axes =
            new SteeringRecipe.Axes(Optional.empty(), Optional.empty(), Optional.of(key),
                                    Optional.empty(), Optional.empty(), Optional.empty(), false);
        return NativeChoice
            .builtinRecipe(axes, new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    static NativeChoice program(NativeChoice active, NativeChoice fallback) {
        var guard = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ABSENT, OptionalDouble.empty()));
        return NativeChoice
            .program(List.of(new NativeChoice.Branch(guard, active)), fallback,
                     new NativeChoice.ProgramLimits(8, 16, 16, BYTES, 8, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    private static NativeSteeringExecution.Build
    create(SteeringConfiguration config, NativeRegistry registry, MovementModel model,
           JniSteeringExecutionContract.World world, Observation observed,
           NativeInputs.Request input, Optional<Revision> boundary,
           NativeSteeringExecution.Limits limits) {
        return NativeSteeringExecution.createLocal(
            config, registry, model, world,
            new NativeSteeringExecution.Attempt(observed, 1, EXECUTION, boundary, input), limits,
            INPUTS);
    }
    private static NativeSteeringExecution owner(NativeSteeringExecution.Build value) {
        return JniSteeringExecutionContract.owner(value);
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable operation) {
        try {
            operation.run();
        } catch (Throwable error) {
            if (type.isInstance(error))
                return;
            throw error;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static void refused(NativeSteeringExecution.Build value, Status expected) {
        require(value.report().status() == expected && !value.report().committed() &&
                    value.execution().isEmpty(),
                "refusal " + expected + " " + value.report());
    }
    private static void composition() {
        try (var registry = JniSteeringExecutionContract.registry();
             var model = JniSteeringExecutionContract.model(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback)) {
            for (int mode = 0; mode < 3; ++mode) {
                var driver = JniSteeringExecutionContract.driver(false);
                var world = new JniSteeringExecutionContract.World();
                var before = driver.current;
                var selected = mode == 0 ? Optional.<NativeChoice>empty()
                                         : Optional.of(mode == 1 ? active : program);
                NativeInputs.Request request =
                    JniSteeringExecutionContract.direct(mode == 0 ? "rgn.seek" : null, before);
                if (mode == 2)
                    request = new NativeInputs.Acquired(a -> {
                        require(a.branch() == 0 &&
                                    a.recipe().linear().orElseThrow().equals("rgn.seek"),
                                "only selected physical acquisition");
                        return SteeringProgram.Observation.ready(
                            JniSteeringExecutionContract.direct(null, before).value());
                    });
                var base = configuration(selected);
                var executionSettings = base.execution();
                long samplingBytes = BYTES - mode;
                var configured = new SteeringConfiguration(
                    base.revision(), base.checks(),
                    new NavigationSections.Execution(
                        executionSettings.positionError(), executionSettings.velocityError(),
                        executionSettings.timeError(), executionSettings.maximumStep(),
                        samplingBytes, executionSettings.recovery()),
                    base.steering(), base.choice(), base.avoidance());
                var build = create(configured, registry, model, world, before, request,
                                   Optional.empty(), LIMITS);
                try (var execution = owner(build)) {
                    require(execution.maximumSamplingBytes() == samplingBytes &&
                                execution.regionalFrontier().isEmpty() &&
                                execution.regionalStop().isEmpty() &&
                                execution.regionalResidentBytes() == 0,
                            "standalone owner reads its own configured cap and regional facts");
                    require(driver.current.equals(before) && driver.current.owner().isEmpty(),
                            "no effect before explicit commands");
                    require(build.report()
                                .preparation()
                                .orElseThrow()
                                .preference()
                                .orElseThrow()
                                .configuration()
                                .orElseThrow()
                                .equals(CONFIGURATION),
                            "local revision propagated without profile");
                    JniExecutionContract.begin(execution, driver);
                    JniExecutionContract.finish(execution, driver);
                    require(driver.current.owner().isEmpty() &&
                                driver.current.time() == before.time() + 1 &&
                                driver.current.state().position().x() >
                                    before.state().position().x(),
                            "actual body travels and releases");
                }
            }
        }
    }
    private static void physicalVariants() {
        var driver = JniSteeringExecutionContract.driver(false);
        var initial = configuration(Optional.empty());
        var avoided = new SteeringConfiguration(
            initial.revision(), initial.checks(), initial.execution(), initial.steering(),
            initial.choice(),
            Optional.of(new NavigationSections.Avoidance(
                new Revision(99, 1), new OrientedFollowing.Avoidance(0, 8, 8))));
        try (var population = JniPopulationContract.refreshed(driver.current);
             var registry = JniSteeringExecutionContract.registry();
             var model = JniSteeringExecutionContract.model()) {
            var world = new JniSteeringExecutionContract.World();
            var built = NativeSteeringExecution.createLocal(
                avoided, registry, model, world,
                new NativeSteeringExecution.Attempt(
                    driver.current, 1, EXECUTION, Optional.empty(),
                    JniSteeringExecutionContract.direct("rgn.seek", driver.current)),
                LIMITS, INPUTS,
                new NativeAvoidance.Independent(population, 0, true, Optional.empty()));
            try (var execution = owner(built)) {
                require(built.report().preparation().orElseThrow().avoidedVelocity().isPresent(),
                        "local ORCA uses the real population");
                population.close();
                JniExecutionContract.begin(execution, driver);
                JniExecutionContract.finish(execution, driver);
                require(driver.effects > 1 && driver.current.owner().isEmpty(),
                        "avoided commands execute after population borrow ends");
            }
        }
        var passiveDriver = JniSteeringExecutionContract.driver(true);
        var host = new JniSteeringExecutionContract.Passive();
        var world = new JniSteeringExecutionContract.World();
        world.hostModel = host;
        try (var registry = JniSteeringExecutionContract.registry();
             var model = NativeModel.hosted(new Revision(13, 1), true, BYTES, host,
                                            HostMovementModel.Capabilities.NONE)) {
            var input = new NativeInputs.Composition(JniSteeringExecutionContract.composition(
                null, new Steering.Epoch(new Revision(99, 1), 0), true));
            try (var execution =
                     owner(create(initial, registry, model, world, passiveDriver.current, input,
                                  Optional.empty(), LIMITS))) {
                require(world.coasts == 1 && world.resolves == 0 && host.maskedAdvance > 0 &&
                            host.maskedPredict > 0,
                        "local passive phase uses existing host scopes");
                expect(IllegalStateException.class, world.modelView::inspect);
                expect(IllegalStateException.class, host.child::remainingWork);
                model.close();
                JniExecutionContract.begin(execution, passiveDriver);
                JniExecutionContract.finish(execution, passiveDriver);
                require(passiveDriver.current.owner().isEmpty(),
                        "passive local commands release only after receipts");
            }
        }
    }
    private static void contracts() {
        try (var registry = JniSteeringExecutionContract.registry();
             var model = JniSteeringExecutionContract.model()) {
            var driver = JniSteeringExecutionContract.driver(false);
            var observed = driver.current;
            var config = configuration(Optional.empty());
            expect(IllegalArgumentException.class,
                   () -> new NavigationSections.Checks(-1, 1e-6, 1e-6));
            for (int invalid = 0; invalid < 3; ++invalid) {
                var world = new JniSteeringExecutionContract.World();
                var bad =
                    invalid == 0 ? new SteeringConfiguration(new Revision(0, 0), config.checks(),
                                                             config.execution(), config.steering(),
                                                             config.choice(), config.avoidance())
                    : invalid == 1
                        ? new SteeringConfiguration(
                              config.revision(), config.checks(),
                              new NavigationSections.Execution(1e-6, 1e-6, 1e-6, 0, BYTES,
                                                               Optional.empty()),
                              config.steering(), config.choice(), config.avoidance())
                        : new SteeringConfiguration(config.revision(),
                                                    new NavigationSections.Checks(BYTES, -1, 1e-6),
                                                    config.execution(), config.steering(),
                                                    config.choice(), config.avoidance());
                refused(create(bad, registry, model, world, observed,
                               JniSteeringExecutionContract.direct("rgn.seek", observed),
                               Optional.empty(), LIMITS),
                        Status.INVALID);
                require(world.resolves == 0 && driver.current.equals(observed),
                        "bad settings cannot reach endpoint or actuation");
            }
            var blocked = new JniSteeringExecutionContract.World();
            blocked.blocked = true;
            refused(create(config, registry, model, blocked, observed,
                           JniSteeringExecutionContract.direct("rgn.seek", observed),
                           Optional.empty(), LIMITS),
                    Status.REFUSED);
            var world = new JniSteeringExecutionContract.World();
            refused(create(config, registry, model, world, observed,
                           new NativeInputs.Acquired(
                               a -> { throw new AssertionError("acquire without program"); }),
                           Optional.empty(), LIMITS),
                    Status.INVALID);
        }
        fixedResponses();
    }
    private static void fixedResponses() {
        try (var registry = JniSteeringExecutionContract.registry();
             var model = JniSteeringExecutionContract.model(); var recipe = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(recipe, fallback)) {
            var base = configuration(Optional.of(program));
            var fixed =
                new Steering.CompositionSettings(OptionalDouble.of(.25), OptionalDouble.of(.5));
            var settings = base.steering();
            var configured = new NavigationSections.SteeringSettings(
                settings.settings(), settings.maximumTerms(), settings.scratchBytes(), fixed,
                Optional.empty());
            var config = new SteeringConfiguration(base.revision(), base.checks(), base.execution(),
                                                   configured, base.choice(), base.avoidance());
            var observations = List.of(
                new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()),
                fixed,
                new Steering.CompositionSettings(OptionalDouble.of(.75), OptionalDouble.empty()),
                new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.of(.75)));
            for (var response : observations) {
                var driver = JniSteeringExecutionContract.driver(false);
                var world = new JniSteeringExecutionContract.World();
                var observed = driver.current;
                var axes = JniSteeringExecutionContract.direct(null, observed).value().axes();
                var source = new NativeInputs.Acquired(
                    a
                    -> SteeringProgram.Observation.ready(new Steering.ExtendedComposition(
                        axes, null, null, null, OptionalDouble.empty(), null, null, null, null,
                        response)));
                var opened = create(config, registry, model, world, observed, source,
                                    Optional.empty(), LIMITS);
                if (response.equals(fixed) || (response.planeResponseTime().isEmpty() &&
                                               response.rendezvousResponseTime().isEmpty())) {
                    try (var execution = owner(opened)) {
                        require(world.resolves == 1 && driver.current.equals(observed),
                                "fixed responses inherited or confirmed before explicit actuation");
                    }
                } else {
                    refused(opened, Status.INVALID);
                    require(world.resolves == 0 && driver.current.equals(observed),
                            "conflicting response refused before physical work");
                }
            }
        }
    }
    private static void ownership() throws Exception {
        var registry = JniSteeringExecutionContract.registry();
        var model = JniSteeringExecutionContract.model();
        var active = recipe("rgn.seek");
        var fallback = recipe("rgn.stop");
        var program = program(active, fallback);
        var driver = JniSteeringExecutionContract.driver(false);
        var world = new JniSteeringExecutionContract.World();
        var borrowed = new AtomicReference<SteeringProgram.Acquisition>();
        var input = new NativeInputs.Acquired(a -> {
            borrowed.set(a);
            require(a.recipe().linear().orElseThrow().equals("rgn.seek"), "actual scoped axes");
            return SteeringProgram.Observation.ready(
                JniSteeringExecutionContract.direct(null, driver.current).value());
        });
        var built = create(configuration(Optional.of(program)), registry, model, world,
                           driver.current, input, Optional.empty(), LIMITS);
        try (var execution = owner(built)) {
            active.close();
            fallback.close();
            program.close();
            registry.close();
            model.close();
            expect(IllegalStateException.class, () -> borrowed.get().remainingWork());
            expect(IllegalStateException.class, () -> borrowed.get().recipe());
            JniExecutionContract.begin(execution, driver);
            expect(IllegalStateException.class, execution::close);
            JniExecutionContract.finish(execution, driver);
        }
    }
    private static void resources() {
        try (var registry = JniSteeringExecutionContract.registry();
             var model = JniSteeringExecutionContract.model(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback)) {
            var driver = JniSteeringExecutionContract.driver(false);
            var config = configuration(Optional.empty());
            var baseline = create(config, registry, model, new JniSteeringExecutionContract.World(),
                                  driver.current,
                                  JniSteeringExecutionContract.direct("rgn.seek", driver.current),
                                  Optional.empty(), LIMITS);
            long work = baseline.report().totalWork(), memory = baseline.report().peakBytes(),
                 handle = baseline.report().handleBytes();
            owner(baseline).close();
            try (
                var exact = owner(create(
                    config, registry, model, new JniSteeringExecutionContract.World(),
                    driver.current, JniSteeringExecutionContract.direct("rgn.seek", driver.current),
                    Optional.empty(), new NativeSteeringExecution.Limits(work, memory, handle)))) {
                require(exact.resources().work() == work,
                        "preparation exact grant has no replacement");
            }
            for (var limits :
                 List.of(new NativeSteeringExecution.Limits(0, BYTES, BYTES),
                         new NativeSteeringExecution.Limits(work - 1, BYTES, BYTES),
                         new NativeSteeringExecution.Limits(WORK, 0, BYTES),
                         new NativeSteeringExecution.Limits(WORK, BYTES, handle - 1))) {
                var result = create(config, registry, model,
                                    new JniSteeringExecutionContract.World(), driver.current,
                                    JniSteeringExecutionContract.direct("rgn.seek", driver.current),
                                    Optional.empty(), limits);
                require(result.report().status() != Status.READY && result.execution().isEmpty() &&
                            driver.current.owner().isEmpty(),
                        "bounded refusal before effects");
            }
            var exhausted = new NativeInputs.Acquired(a -> {
                require(!a.consume(Long.MAX_VALUE), "source exhausts the actual phase grant");
                return SteeringProgram.Observation.ready(
                    JniSteeringExecutionContract.direct(null, driver.current).value());
            });
            var world = new JniSteeringExecutionContract.World();
            refused(create(configuration(Optional.of(program)), registry, model, world,
                           driver.current, exhausted, Optional.empty(), LIMITS),
                    Status.WORK_LIMIT);
            require(world.resolves == 0, "ignored callback overdraw cannot prepare endpoint");
        }
    }
    private static void consumers() {
        try (var registry = JniSteeringExecutionContract.registry();
             var model = JniSteeringExecutionContract.model()) {
            var driver = JniSteeringExecutionContract.driver(false);
            var world = new JniSteeringExecutionContract.World();
            var opened =
                create(configuration(Optional.empty()), registry, model, world, driver.current,
                       JniSteeringExecutionContract.direct("rgn.seek", driver.current),
                       Optional.of(PERMIT), LIMITS);
            try (var execution = owner(opened)) {
                registry.close();
                JniExecutionContract.begin(execution, driver);
                for (int step = 0; execution.frontier().isEmpty() && step < 8; ++step) {
                    var command =
                        JniExecutionContract.command(execution.propose(driver.current, .25));
                    execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
                }
                var atBoundary = execution.frontier().orElseThrow();
                require(atBoundary.equals(driver.current), "confirmed frontier");
                var request = new NativeSteeringExecution.Next(
                    atBoundary, 1, Optional.empty(),
                    JniSteeringExecutionContract.direct("rgn.seek", atBoundary));
                long inputBytes = opened.report().inputBytes();
                require(inputBytes > 0, "opening reports the charged direct input");
                int resolved = world.resolves;
                var shortInput = execution.continueWith(
                    model, request,
                    new NativeInputs.Limits(16, 4096, BYTES, BYTES, inputBytes - 1));
                require(shortInput.report().status() == Status.MEMORY_LIMIT &&
                            !shortInput.report().committed() &&
                            shortInput.outcome().command().isEmpty() &&
                            world.resolves == resolved &&
                            execution.frontier().orElseThrow().equals(atBoundary),
                        "short transfer refuses before endpoint and keeps the frontier");
                var next = execution.continueWith(
                    model, request, new NativeInputs.Limits(16, 4096, BYTES, BYTES, inputBytes));
                require(next.report().committed() && next.report().inputBytes() == inputBytes &&
                            driver.current.equals(atBoundary),
                        "continuation proposes without applying or releasing");
                var command = JniExecutionContract.command(next.outcome());
                require(command.execution().equals(EXECUTION), "same authority for the transition");
                execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
                JniExecutionContract.finish(execution, driver);
                require(driver.current.owner().isEmpty(),
                        "same owner finally releases after receipts");
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        switch (args[1]) {
        case "composition" -> {
            composition();
            physicalVariants();
        }
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI standalone steering " + args[1] + " passed");
    }
}
