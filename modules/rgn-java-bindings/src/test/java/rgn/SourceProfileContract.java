// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.MovementSourceContract.INITIAL;
import static rgn.MovementSourceContract.TERMINAL;
import static rgn.MovementSourceContract.WORLD;
import static rgn.MovementSourceContract.catalogue;
import static rgn.MovementSourceContract.context;
import static rgn.MovementSourceContract.ready;
import static rgn.MovementSourceContract.request;

/** Public profile terminal over the native physical-source fixture; no second generator. */
public final class SourceProfileContract {
    private static final long WORK = 10_000_000;
    private static final Revision PROFILE = new Revision(200, 1);
    private static final Revision PLAN = new Revision(30, 1);
    private static final NavigationProfile.SetupLimits SETUP =
        new NavigationProfile.SetupLimits(WORK, 262144, 0, 128, 0, 0);
    private SourceProfileContract() {}
    private static void require(boolean value, String text) {
        if (!value)
            throw new AssertionError(text);
    }
    private static NavigationProfile.Builder inputs(NavigationProfile.Builder builder) {
        return builder.routing(SearchStrategy.A_STAR)
            .execution(new PreparationSettings(1e-6, 1e-6, 1e-6, .125))
            .limits(new NavigationProfile.Limits(32, 64, 1 << 20, 65536, 65536, 16, 65536, 65536,
                                                 65536));
    }
    private static NavigationProfile.Builder simple() {
        return inputs(NavigationProfile.profile());
    }
    private static ProfileComposition.Settings settings(long work, long input, long wire) {
        var base = ProfileCompositionContract.settings(work, input, wire);
        return new ProfileComposition.Settings(
            base.revisions(), new NavigationProfile.SetupLimits(work, input, 0, 128, 0, 0),
            base.capture(), base.staging(), base.maximumStrategyKeyBytes(), wire,
            base.maximumFollowingCandidates(), base.maximumFollowingBytes());
    }
    private static ProfileComposition.Settings settings() { return settings(WORK, 262144, 65536); }
    private static NavigationProfile.Builder composed(ProfileComposition.Settings settings) {
        var builder = inputs(NavigationProfile.profile(settings));
        return builder.routing()
            .search(SearchStrategy.DIJKSTRA, new NavigationRequest.Search(32, 64, 1 << 20))
            .end();
    }
    private static void illegal(Runnable operation) {
        try {
            operation.run();
            throw new AssertionError("Illegal profile operation succeeded");
        } catch (IllegalStateException expected) {
            require(!(expected instanceof PlanningException), "Java setup refusal expected");
        }
    }
    private static PlanningException refused(Runnable operation, Status status) {
        try {
            operation.run();
            throw new AssertionError("Expected " + status);
        } catch (PlanningException failure) {
            require(failure.report().status() == status,
                    "Expected " + status + ", got " + failure.report().status());
            return failure;
        }
    }
    private static void emptyModels(NavigationProfile profile) {
        var absent = new Revision(0, 0);
        var expected = new MovementRequest.Configuration(absent, absent, absent, Optional.empty(),
                                                         NavigationRequest.Origin.COMMON, false, 0,
                                                         0, 0, 0, 0, 0);
        require(profile.movementConfiguration().equals(expected),
                "source profile invents neither catalogue nor selection");
        var owner = NativeProfile.nativeValue(profile);
        require(owner.movementConfiguration(false).isEmpty() &&
                    owner.movementConfiguration(true).isEmpty(),
                "request reports retain optional movement provenance");
    }
    private static void prepared(NavigationPlan plan) {
        var report = ready(plan);
        require(report.status() == Status.READY, "physical preparation: " + report);
    }
    private static void composition() {
        try (var simple = simple(); var plain = simple.resolveForSource(PROFILE, SETUP);
             var composed = composed(settings()); var chained = composed.resolveForSource()) {
            for (var profile : List.of(plain, chained)) {
                emptyModels(profile);
                var source = new MovementSourceContract.Host();
                try (var context = context(source);
                     var agent = request(context, source, profile, false);
                     var plan = agent.open(PLAN, WORK)) {
                    prepared(plan);
                    var phase = plan.phase(0).orElseThrow();
                    require(
                        phase.model().equals(new Revision(4, 1)) && phase.duration() == 2,
                        "host source selects sorted model and duration outside generation table");
                    require(
                        source.sawGoal && source.sawAction && source.validations > 0,
                        "zero/high IDs, opaque action and physical validator reach native search");
                }
            }
            require(plain.compositionReport().isEmpty() && chained.compositionReport().isPresent(),
                    "ordinary and composed diagnostics remain distinct");
        }
    }
    private static void contracts() {
        try (var builder = simple()) {
            illegal(() -> builder.resolve(PROFILE, new Revision(201, 1), SETUP));
            try (var profile = builder.resolveForSource(PROFILE, SETUP)) {
                emptyModels(profile);
            }
        }
        for (boolean chain : List.of(false, true)) {
            try (var builder = chain ? composed(settings()) : simple()) {
                builder.movements(List.of(), List.of());
                illegal(
                    () -> builder.resolveForSource(PROFILE, chain ? settings().setup() : SETUP));
            }
            try (var models = catalogue();
                 var selection =
                     models.select(new MovementCatalogue.SelectionLimits(0, 0, 0, 4096));
                 var builder = chain ? composed(settings()) : simple()) {
                builder.movements(selection);
                selection.close();
                illegal(
                    () -> builder.resolveForSource(PROFILE, chain ? settings().setup() : SETUP));
            }
        }
        for (var policy : List.of(new MovementRequest.Policy(true, false, false),
                                  new MovementRequest.Policy(false, true, false),
                                  new MovementRequest.Policy(false, false, true))) {
            try (var builder = simple()) {
                builder.movementRequestPolicy(policy);
                refused(() -> builder.resolveForSource(PROFILE, SETUP), Status.INVALID);
            }
        }
        for (var keys : List.of(List.<String>of(), List.of("beta"))) {
            var source = new MovementSourceContract.Host();
            var grants = new NavigationProfile.SetupLimits(WORK, 262144, 2, 128, 65536, 65536);
            try (var models = catalogue(); var builder = simple(); var context = context(source)) {
                try (var selection = models.select(keys, List.of(),
                         new MovementCatalogue.SelectionLimits(2, 64, 2, 4096))) {
                    builder.movements(selection);
                }
                try (var profile = builder.resolve(PROFILE, MovementSourceContract.CATALOGUE_REVISION,
                                                   grants);
                     var agent = request(context, source, profile, false)) {
                    try (var plan = agent.open(PLAN, WORK)) {
                        require(ready(plan).status() == Status.UNSUPPORTED,
                                "source rejects generated movement selection " + keys);
                    } catch (PlanningException refused) {
                        require(refused.report().status() == Status.UNSUPPORTED,
                                "source rejects generated movement selection " + keys);
                    }
                    require(source.calls == 0 && source.revisions == 0,
                            "selection refused before source callbacks");
                }
            }
        }
        try (var builder = composed(settings())) {
            try {
                builder.resolveForSource(new Revision(999, 1), settings().setup());
                throw new AssertionError("Composition revision replaced");
            } catch (IllegalArgumentException expected) {
            }
            illegal(builder::resolveForSource);
        }
        try (var builder = simple()) {
            illegal(builder::resolveForSource);
        }
    }
    private static NavigationProfile.Builder resourceProfile(ProfileComposition.Settings settings) {
        var parameters = new PlanSmoothing.Parameters(
            new PlanSmoothing.Limits(4, 4096, 32, 8, 8, 16, 4096, 4096), Optional.empty(),
            Optional.empty());
        return composed(settings).smoothing(parameters).then("rgn.greedy-shortcut").end();
    }
    private static void resources() {
        try (var builder = composed(settings()); var profile = builder.resolveForSource()) {
            require(profile.compositionReport().orElseThrow().conversionPeakBytes() == 0,
                    "scalar source profile requires no conversion scratch");
        }
        ProfileComposition.Report measured;
        try (var builder = resourceProfile(settings()); var profile = builder.resolveForSource()) {
            measured = profile.compositionReport().orElseThrow();
            require(measured.work() > 0 && measured.wireBytes() > 0 &&
                        measured.conversionPeakBytes() > 0,
                    "measure actual source-profile assembly: " + measured);
        }
        try (var builder = resourceProfile(
                 settings(measured.work(), measured.conversionPeakBytes(), measured.wireBytes()));
             var profile = builder.resolveForSource()) {
            require(profile.compositionReport().orElseThrow().equals(measured),
                    "exact source-profile grants reproduce native report");
        }
        for (int bound = 0; bound < 3; ++bound) {
            var caps = settings(measured.work() - (bound == 0 ? 1 : 0),
                                measured.conversionPeakBytes() - (bound == 1 ? 1 : 0),
                                measured.wireBytes() - (bound == 2 ? 1 : 0));
            try (var builder = resourceProfile(caps)) {
                var failure = refused(builder::resolveForSource,
                                      bound == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT);
                require(failure.compositionReport().isPresent() == (bound != 2),
                        "pre-native wire failure differs from native grant refusal");
                illegal(builder::resolveForSource);
            }
        }
    }
    private static void ownership() throws Exception {
        try (var builder = simple()) {
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    builder.resolveForSource(PROFILE, SETUP);
                } catch (Throwable error) {
                    failure.set(error);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof IllegalStateException, "owner-thread enforced");
            try (var profile = builder.resolveForSource(PROFILE, SETUP)) {
                illegal(() -> builder.resolveForSource(PROFILE, SETUP));
                emptyModels(profile);
            }
        }
        var source = new MovementSourceContract.Host();
        try (var context = context(source); var builder = simple();
             var profile = builder.resolveForSource(PROFILE, SETUP);
             var agent = request(context, source, profile, false); var nested = simple()) {
            source.duringValidation = () -> {
                source.duringValidation = null;
                var failure =
                    refused(() -> nested.resolveForSource(PROFILE, SETUP), Status.REENTRANT);
                require(failure.compositionReport().isEmpty() && failure.report().work() == 0,
                        "unwritten reentrant report is not READY");
            };
            profile.close();
            builder.close();
            try (var plan = agent.open(PLAN, WORK)) {
                prepared(plan);
                require(source.validations > 0,
                        "request snapshot outlives profile and rejects nested assembly");
            }
        }
    }
    private static void publication() {
        var repair = new NavigationProfile.RepairSettings(
            new Revision(800, 1), IncrementalStrategy.D_STAR_LITE, 1 << 20, 16);
        try (var builder = composed(settings())) {
            builder.routing().repair(repair).end();
            builder.requestPolicy(new NavigationRequest.Policy(true, true));
            try (var profile = builder.resolveForSource()) {
                require(profile.repairChoice().orElseThrow().revision().equals(repair.revision()),
                        "native repair declaration retains provenance");
                var override = new NavigationRequest(
                    new Revision(810, 1), Optional.of(new Revision(811, 1)),
                    Optional.of(new NavigationRequest.Search(16, 32, 1 << 20)),
                    OptionalLong.of(65536));
                var source = new MovementSourceContract.Host();
                try (var child = profile.forRequest(
                         override, new NavigationRequest.Limits(WORK, 128, 0, 0, 0, 0));
                     var context = context(source);
                     var agent = request(context, source, child, false)) {
                    require(child.requestReport().orElseThrow().configuration().searchOrigin() ==
                                NavigationRequest.Origin.REQUEST,
                            "source profile uses common request resolver");
                    emptyModels(child);
                    child.close();
                    profile.close();
                    try (var plan = agent.open(PLAN, WORK)) {
                        prepared(plan);
                        var execution = plan.admit(new Revision(820, 1));
                        var driver = new ExecutionDriver(42, WORLD, INITIAL);
                        for (int step = 0; step < 32 && execution.report().arrival().isEmpty();
                             ++step) {
                            var command =
                                execution.propose(driver.current, .125).command().orElseThrow();
                            execution.acknowledge(driver.apply(
                                command, ExecutionDriver.references(execution, command)));
                        }
                        require(
                            driver.effects > 1 &&
                                execution.report().arrival().orElseThrow().equals(driver.current) &&
                                execution.report().authority() == Authority.FREE,
                            "physical effects and receipts finish with released owner");
                        require(Math.abs(driver.current.state().position().x() - 2) < 1e-6 &&
                                    driver.current.state().velocity().equals(TERMINAL.velocity()),
                                "observed arrival respects host endpoint");
                    }
                }
            }
        }
    }
    public static void main(String[] args) throws Exception {
        NativeLibrary.load(Path.of(args[0]));
        String category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "resources" -> resources();
        case "ownership" -> ownership();
        case "publication" -> publication();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("PASS source profile " + category);
    }
}
