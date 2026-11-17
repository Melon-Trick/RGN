// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.execution.NavigationRecovery.Continuation;
import rgn.navigation.execution.NavigationRecovery.Action;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.movement.preparation.PreparationSettings;
import rgn.support.Revision;
import rgn.support.Status;
import rgn.NavigationContextContract.Host;
import static rgn.NavigationContextContract.profileBuilder;
import static rgn.NavigationContextContract.context;
import static rgn.NavigationContextContract.world;
import static rgn.NavigationContextContract.initial;
import static rgn.NavigationContextContract.terminal;
import static rgn.NavigationContextContract.ready;
import static rgn.NavigationContextContract.recoverAndStop;

/** The common C++ value, then real profile/request resolver layers; no Java merge. */
public final class ProfileCommonContract {
    private static final long WORK = 10000000;
    private static final Revision CATALOGUE = new Revision(201, 1), REQUEST = new Revision(210, 1);
    private static final NavigationProfile.ConfigurationLimits COMMON =
        new NavigationProfile.ConfigurationLimits(128, 8, 65536);
    private static final NavigationContext.Limits CONTEXT =
        new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 8192);
    private static final NavigationRecovery RECOVERY =
        new NavigationRecovery(Optional.of(new NavigationRecovery.DeviationLimits(.2, .3)),
                               Continuation.REPLAN, Continuation.WAIT_FOR_OBSERVATION, false);
    private static final Execution EXECUTION =
        new Execution(1e-6, 1e-6, 1e-6, .125, 65536, Optional.of(RECOVERY));
    private static void require(boolean valid, String text) {
        if (!valid)
            throw new AssertionError(text);
    }
    private static PlanningException refused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Expected " + status);
        } catch (PlanningException failure) {
            require(failure.report().status() == status, "actual " + failure.report());
            return failure;
        }
    }
    private static ProfileComposition.Settings settings(long work, long wire, long candidates,
                                                        long bytes) {
        var base = ProfileCompositionContract.settings(work, 262144, wire);
        return new ProfileComposition.Settings(base.revisions(), base.setup(), base.capture(),
                                               base.staging(), base.maximumStrategyKeyBytes(),
                                               base.maximumWireBytes(), candidates, bytes);
    }
    private static ProfileComposition.Settings settings() {
        return settings(WORK, 65536, 8, 65536);
    }
    private static Following following(List<Double> weights) {
        return new Following(Optional.of("rgn.seek"), weights, 1, 64, 2, 4, 8, 3, 128, 65536, 65536,
                             4, Optional.empty(), Optional.empty());
    }
    private static NavigationSections common(List<Double> weights) {
        return NavigationSections.builder()
            .execution(EXECUTION)
            .steering(ProfileCompositionContract.steeringSettings())
            .following(following(weights))
            .build();
    }
    private static NavigationProfile.Builder
    builder(boolean flying, ProfileComposition.Settings settings, NavigationSections common) {
        return profileBuilder(flying, settings)
            .repair(new NavigationProfile.RepairSettings(
                new Revision(203, 1), IncrementalStrategy.LPA_STAR, 1 << 20, 128))
            .common(common, COMMON);
    }
    private static NavigationRequest query() {
        return new NavigationRequest(REQUEST, Optional.of(new Revision(211, 1)), Optional.empty(),
                                     OptionalLong.empty());
    }
    private static NavigationSections.Configuration inspect(NavigationProfile root) {
        try (var child = root.forRequest(query(), NavigationSections.builder().build(),
                                         SectionRequestContract.LIMITS)) {
            return child.sectionRequestReport().orElseThrow().configuration().orElseThrow();
        }
    }
    private static void values() {
        incrementalCommon();
        try (var builder = builder(false, settings(), common(List.of(1., .5, 0.)));
             var root = builder.resolve(CATALOGUE);
             var child = root.forRequest(query(), NavigationSections.builder().build(),
                                         SectionRequestContract.LIMITS)) {
            var report = child.sectionRequestReport().orElseThrow();
            for (var config :
                 List.of(report.configuration().orElseThrow(), report.repair().orElseThrow())) {
                require(config.execution().recovery().orElseThrow().equals(RECOVERY) &&
                            !config.origins().profile().contains(Section.EXECUTION) &&
                            !config.origins().request().contains(Section.EXECUTION),
                        "common recovery provenance in both views");
                var following = config.following().orElseThrow();
                require(following.weights().equals(List.of(1., .5, 0.)) &&
                            following.maximumRecoveryPhases() == 4 &&
                            !config.origins().profile().contains(Section.FOLLOWING),
                        "common following values/owned table");
            }
        }
        try (var builder = builder(false, settings(),
                                   NavigationSections.builder().execution(EXECUTION).build())) {
            builder.execution(new PreparationSettings(1e-6, 1e-6, 1e-6, Double.NaN));
            try (var root = builder.resolve(CATALOGUE)) {
                require(
                    inspect(root).execution().equals(EXECUTION),
                    "typed common block replaces inactive legacy block regardless of setter order");
            }
        }
        try (var builder = builder(false, settings(), common(List.of(1., .5, 0.)))) {
            builder.execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536)).end();
            try (var root = builder.resolve(CATALOGUE)) {
                var config = inspect(root);
                require(config.execution().recovery().isEmpty() &&
                            config.origins().profile().contains(Section.EXECUTION),
                        "profile whole block overrides common");
            }
        }
    }
    private static void incrementalCommon() {
        var common = NavigationSections.builder()
                         .execution(EXECUTION)
                         .incremental(new NavigationSections.Incremental(
                             IncrementalStrategy.LPA_STAR, 65536, 128))
                         .build();
        try (var builder = builder(false, settings(), common)) {
            builder.routing()
                .search(SearchStrategy.A_STAR, new NavigationRequest.Search(1024, 2048, 1 << 22))
                .end();
            try (var root = builder.resolve(CATALOGUE);
                 var child = root.forRequest(query(), NavigationSections.builder().build(),
                                             SectionRequestContract.LIMITS)) {
                var report = child.sectionRequestReport().orElseThrow();
                var main = report.configuration().orElseThrow();
                require(main.incremental().orElseThrow().scratchBytes() == 65536 &&
                            !main.origins().profile().contains(Section.INCREMENTAL) &&
                            !main.origins().request().contains(Section.INCREMENTAL) &&
                            main.origins().profile().contains(Section.STRATEGY),
                        "common resources and explicit static strategy remain distinct");
                require(report.repair().orElseThrow().incremental().orElseThrow().scratchBytes() ==
                            (1 << 20),
                        "repair retains its own explicit resources");
            }
        }
    }
    private static void permissions() {
        var replacement = NavigationSections.builder()
                              .execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536))
                              .build();
        for (boolean allowed : new boolean[] {false, true}) {
            try (var builder = builder(false, settings(), common(List.of(1., .5, 0.)))) {
                if (allowed)
                    builder.requestPolicy(NavigationSections.Policy.allow(Section.EXECUTION));
                try (var root = builder.resolve(CATALOGUE)) {
                    if (!allowed)
                        refused(Status.REFUSED,
                                ()
                                    -> root.forRequest(query(), replacement,
                                                       SectionRequestContract.LIMITS));
                    else
                        try (var child = root.forRequest(query(), replacement,
                                                         SectionRequestContract.LIMITS)) {
                            var config = child.sectionRequestReport()
                                             .orElseThrow()
                                             .configuration()
                                             .orElseThrow();
                            require(config.execution().recovery().isEmpty() &&
                                        config.origins().request().contains(Section.EXECUTION),
                                    "authorized request keeps actual origin");
                        }
                }
            }
        }
        try (var builder =
                 builder(false, settings(),
                         NavigationSections.builder()
                             .execution(new Execution(1e-6, 1e-6, 1e-6, Double.NaN, 65536))
                             .build())) {
            builder.execution(EXECUTION).end();
            refused(Status.INVALID, () -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(false, settings(),
                                   NavigationSections.builder()
                                       .strategy(SearchStrategy.A_STAR)
                                       .incremental(new NavigationSections.Incremental(
                                           IncrementalStrategy.LPA_STAR, 65536, 128))
                                       .build())) {
            refused(Status.INVALID, () -> builder.resolve(CATALOGUE));
        }
    }
    private static void ownership() {
        var weights = new ArrayList<>(List.of(1., .5, 0.));
        try (var builder = builder(false, settings(), common(weights))) {
            weights.set(0, 99.);
            System.gc();
            try (var root = builder.resolve(CATALOGUE)) {
                require(inspect(root).following().orElseThrow().weights().getFirst() == 1,
                        "setup owns immutable values");
            }
            try {
                builder.resolve(CATALOGUE);
                throw new AssertionError("consumed builder accepted");
            } catch (IllegalStateException expected) {
            }
        }
        try (var builder = builder(false, settings(), common(List.of(1., .5, 0.)))) {
            builder.common(NavigationSections.builder().build(),
                           new NavigationProfile.ConfigurationLimits(0, 0, 0));
            try (var root = builder.resolve(CATALOGUE)) {
                var config = inspect(root);
                require(config.execution().recovery().isEmpty() && config.following().isEmpty(),
                        "replacement retires preceding common selection");
            }
        }
    }
    private static ProfileComposition.Report compose(ProfileComposition.Settings settings) {
        try (var builder = builder(false, settings, common(List.of(1., .5, 0.)));
             var root = builder.resolve(CATALOGUE)) {
            return root.compositionReport().orElseThrow();
        }
    }
    private static void resources() {
        var report = compose(settings());
        long work = report.work(), wire = report.wireBytes(),
             bytes = report.tables().followingPeakBytes();
        compose(settings(work, wire, 8, bytes));
        refused(Status.WORK_LIMIT, () -> compose(settings(work - 1, wire, 8, bytes)));
        refused(Status.MEMORY_LIMIT, () -> compose(settings(work, wire - 1, 8, bytes)));
        refused(Status.MEMORY_LIMIT, () -> compose(settings(work, wire, 2, bytes)));
        refused(Status.MEMORY_LIMIT, () -> compose(settings(work, wire, 0, bytes)));
        refused(Status.MEMORY_LIMIT, () -> compose(settings(work, wire, 8, bytes - 1)));
        System.out.println("common work=" + work + " wire=" + wire + " followingPeak=" + bytes);
    }
    private static void physics() {
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true}) {
                var host = new Host();
                try (var context = context(flying, host, CONTEXT);
                     var builder =
                         builder(flying, settings(),
                                 NavigationSections.builder().execution(EXECUTION).build());
                     var root = builder.resolve(CATALOGUE);
                     var request = context.agent(42, new AgentPlanRequest.Limits(4096))
                                       .usingProfile(root)
                                       .in(world(flying, host))
                                       .from(initial(flying))
                                       .goal(terminal(flying))) {
                    root.close();
                    System.gc();
                    var physical = new ExecutionDriver(42, new Revision(7, 1), initial(flying));
                    if (repair) {
                        request.planning(world(flying, host));
                        try (var session = request.openSession(
                                 new AgentPlanRequest.SessionRevisions(
                                     new Revision(23, 1), new Revision(24, 1), REQUEST),
                                 WORK)) {
                            ready(session);
                            require(session.admit(new Revision(45, 1), WORK).committed(),
                                    "common recovery session admission");
                            recoverAndStop(session.execution(), physical, Action.STOP_THEN_REPLAN,
                                           false);
                        }
                    } else
                        try (var plan = request.open(REQUEST, WORK)) {
                            ready(plan);
                            recoverAndStop(plan.admit(new Revision(45, 1)), physical,
                                           Action.STOP_THEN_REPLAN, false);
                        }
                }
            }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "values" -> values();
        case "permissions" -> permissions();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "physics" -> physics();
        default -> throw new AssertionError("Unknown common category");
        }
        System.out.println("PASS common profile " + category);
    }
}
