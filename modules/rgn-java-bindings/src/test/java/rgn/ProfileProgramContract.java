// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.following.PathFollowing.AdaptiveSettings;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Following;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;
import rgn.support.Status;

/** Real native profile/choice resolution, bounded inspection and unchanged consumers. */
public final class ProfileProgramContract {
    private static final NavigationProfile.ConfigurationLimits COMMON_LIMITS =
        new NavigationProfile.ConfigurationLimits(128, 0, 0);
    private static NavigationSections commonSections(SteeringChoice choice) {
        return NavigationSections.builder()
            .steering(ProfileCompositionContract.steeringSettings())
            .steeringChoice(choice)
            .build();
    }

    private static final Revision CATALOGUE = new Revision(201, 1);
    private static final NavigationProfile.ConfigurationLimits CONFIG =
        new NavigationProfile.ConfigurationLimits(128, 0, 0);
    private ProfileProgramContract() {}
    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        GroundPlanner.load(Path.of(args[0]));
        layers();
        followingLayers();
        permissions();
        ownership();
        resources();
        consumers();
        System.out.println(
            "PASS profile program: layers/order, permissions/revisions, ownership, resources, consumers");
    }
    private static SteeringRecipe recipe(String key) {
        return SteeringRecipe.builder(new SteeringRecipe.Limits(128, 8192, 4096, 2048))
            .linear(key)
            .build()
            .recipe()
            .orElseThrow();
    }
    private static SteeringProgram program(String first) {
        var limits = new SteeringProgram.Limits(new SteeringGuard.Limits(4, 32, 16), 8192, 5, 8192,
                                                8192, 8192, 4096);
        var present = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty()));
        var slow = SteeringGuard.test(
            new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(.5)));
        try (var builder = SteeringProgram.builder(limits); var a = recipe(first);
             var b = recipe("rgn.arrive")) {
            return builder.when(SteeringGuard.any(present, SteeringGuard.not(slow)), a)
                .otherwise(b)
                .build()
                .program()
                .orElseThrow();
        }
    }
    private static NavigationProfile.Builder composed() {
        return composed(ProfileCompositionContract.settings());
    }
    private static NavigationProfile.Builder composed(ProfileComposition.Settings settings) {
        return ProfileCompositionContract.builder(settings)
            .repair(new NavigationProfile.RepairSettings(
                new Revision(203, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024))
            .requestPolicy(NavigationSections.Policy.allow(Section.STEERING_CHOICE));
    }
    private static NavigationRequest query(boolean repair) {
        return new NavigationRequest(new Revision(204, 1),
                                     repair ? Optional.of(new Revision(205, 1)) : Optional.empty(),
                                     Optional.empty(), OptionalLong.empty());
    }
    private static NavigationSections empty() {
        return NavigationSections.builder().build();
    }
    private static NavigationSections sections(SteeringChoice choice) {
        return NavigationSections.builder()
            .steering(ProfileCompositionContract.steeringSettings())
            .steeringChoice(choice)
            .build();
    }
    private static SteeringProgram.Snapshot snapshot(NavigationSections.Configuration config) {
        return ((SteeringChoice.Program)config.steeringChoice().orElseThrow()).snapshot();
    }
    private static NavigationSections.Report inspect(NavigationProfile root, boolean repair) {
        try (var child = root.forRequest(query(repair), empty(), SectionRequestContract.LIMITS)) {
            return child.sectionRequestReport().orElseThrow();
        }
    }
    private static void checkSnapshot(SteeringProgram.Snapshot value, String first) {
        require(value.nodes() == 4 && value.choices() == 2 &&
                    value.choice(0).linear().orElseThrow().equals(first) &&
                    value.fallback().linear().orElseThrow().equals("rgn.arrive"),
                "whole native program snapshot");
        var guard = value.branches().getFirst().guard();
        require(guard.kind() == SteeringGuard.Kind.ANY &&
                    guard.left().kind() == SteeringGuard.Kind.PREDICATE &&
                    guard.right().kind() == SteeringGuard.Kind.NOT &&
                    guard.right().left().predicate().maximumSpeed().orElseThrow() == .5,
                "guard structure retained");
    }
    private static void layers() {
        for (int layer = 0; layer < 3; ++layer) {
            try (var value = program("rgn.seek"); var builder = composed()) {
                if (layer == 0)
                    builder.common(commonSections(value), COMMON_LIMITS);
                else if (layer == 1)
                    builder.configuration(sections(value), CONFIG);
                else
                    builder.steering(ProfileCompositionContract.steeringSettings())
                        .program(value)
                        .end();
                value.close();
                try (var root = builder.resolve(CATALOGUE)) {
                    var report = inspect(root, true);
                    var config = report.configuration().orElseThrow();
                    checkSnapshot(snapshot(config), "rgn.seek");
                    checkSnapshot(snapshot(report.repair().orElseThrow()), "rgn.seek");
                    require(config.origins().profile().contains(Section.STEERING_CHOICE) ==
                                    (layer != 0) &&
                                !config.origins().request().contains(Section.STEERING_CHOICE),
                            "native common/profile origins");
                    var inspected = snapshot(config);
                    long singleInspection = 1 + 3L * inspected.choices() + 2L * inspected.nodes() +
                                            "rgn.seek".length() + "rgn.arrive".length();
                    require(report.steeringInspectionWork() == 2 * singleInspection,
                            "one shared inspection grant accounts for both native snapshots");
                }
            }
        }
        try (var value = program("rgn.seek"); var replacement = recipe("rgn.arrive");
             var builder = composed()) {
            builder.common(commonSections(value), COMMON_LIMITS)
                .steering(ProfileCompositionContract.steeringSettings())
                .program(value)
                .recipe(replacement)
                .end();
            value.close();
            replacement.close();
            try (var root = builder.resolve(CATALOGUE)) {
                var fixed = (SteeringChoice.Recipe)inspect(root, true)
                                .configuration()
                                .orElseThrow()
                                .steeringChoice()
                                .orElseThrow();
                require(fixed.axes().linear().orElseThrow().equals("rgn.arrive"),
                        "whole fixed choice replaces program");
            }
        }
        // Configured terminal has no fabricated composition revisions, capture or staging budgets.
        try (var value = program("rgn.seek"); var builder = ProfileRequestContract.builder()) {
            builder.configuration(sections(value), CONFIG)
                .requestPolicy(SectionRequestContract.ALL)
                .repair(new NavigationProfile.RepairSettings(
                    new Revision(203, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024));
            value.close();
            try (var root = ProfileRequestContract.root(builder)) {
                checkSnapshot(snapshot(inspect(root, true).configuration().orElseThrow()),
                              "rgn.seek");
                require(root.compositionReport().isEmpty(), "configured terminal stays configured");
            }
        }
    }
    private static Following conditionalFollowing(Optional<String> strategy, List<Double> weights) {
        return new Following(strategy, weights, 1, 64, 2, 4, 8, 3, 32, 65536, 65536, 0,
                             Optional.empty(), Optional.empty(), true);
    }
    private static void followingLayers() {
        var weights = List.of(1., .5, 0.);
        var adaptive = new AdaptiveSettings(.125, .25, 2);
        var following = conditionalFollowing(Optional.empty(), weights);
        var limits = new NavigationProfile.ConfigurationLimits(128, 8, 65536);
        var base = ProfileCompositionContract.settings();
        var staging = base.staging();
        var settings = new ProfileComposition.Settings(
            base.revisions(), base.setup(), base.capture(),
            new ProfileComposition.StagingLimits(staging.maximumKeyBytes(), staging.maximumPasses(),
                                                 staging.maximumBytes(), weights.size()),
            base.maximumStrategyKeyBytes(), base.maximumWireBytes(),
            base.maximumFollowingCandidates(), base.maximumFollowingBytes());
        for (int layer = 0; layer < 3; ++layer) {
            try (var value = program("rgn.seek"); var builder = composed(settings)) {
                builder.requestPolicy(NavigationSections.Policy.allow(Section.FOLLOWING));
                var sections = NavigationSections.builder()
                                   .steering(ProfileCompositionContract.steeringSettings())
                                   .steeringProgram(value)
                                   .following(following)
                                   .build();
                if (layer == 0)
                    builder.common(sections, limits);
                else if (layer == 1)
                    builder.configuration(sections, limits);
                else {
                    builder.steering(ProfileCompositionContract.steeringSettings())
                        .program(value)
                        .end();
                    var nativeLimits = new ProfileFollowing.Limits(2, 4, 8, 3, 32, 65536, 65536);
                    builder
                        .following(
                            new ProfileFollowing.Parameters(1, 64, nativeLimits, Optional.empty()))
                        .useSteeringProgram()
                        .weights(weights)
                        .adaptive(adaptive)
                        .end();
                }
                value.close();
                try (var root = builder.resolve(CATALOGUE)) {
                    var inspected = inspect(root, true);
                    for (var config : List.of(inspected.configuration().orElseThrow(),
                                              inspected.repair().orElseThrow())) {
                        var policy = config.following().orElseThrow();
                        require(policy.useSteeringProgram() && policy.weights().equals(weights),
                                "both native snapshots keep the layer's following selection");
                        require(
                            policy.adaptive().equals(layer == 2 ? Optional.of(adaptive)
                                                                : Optional.empty()),
                            "the native profile reports an explicit opt-in and an absent default");
                        checkSnapshot(snapshot(config), "rgn.seek");
                    }
                    var patch = NavigationSections.builder()
                                    .following(conditionalFollowing(Optional.empty(), List.of(1.)))
                                    .build();
                    try (var child =
                             root.forRequest(query(true), patch, SectionRequestContract.LIMITS)) {
                        var config = child.sectionRequestReport()
                                         .orElseThrow()
                                         .configuration()
                                         .orElseThrow();
                        require(config.origins().request().contains(Section.FOLLOWING) &&
                                    config.following().orElseThrow().useSteeringProgram(),
                                "request replaces following and inherits the program");
                        checkSnapshot(snapshot(config), "rgn.seek");
                    }
                    var mixed =
                        NavigationSections.builder()
                            .following(conditionalFollowing(Optional.of("rgn.seek"), weights))
                            .build();
                    try (var ignored =
                             root.forRequest(query(true), mixed, SectionRequestContract.LIMITS)) {
                        throw new AssertionError("fixed following strategy mixed with the program");
                    } catch (PlanningException refused) {
                        require(refused.report().status() == Status.INVALID, "exclusive selection");
                    }
                }
            }
        }
    }
    private static void permissions() {
        try (var value = program("rgn.seek"); var replacement = recipe("rgn.arrive");
             var builder = composed()) {
            builder.common(commonSections(value), COMMON_LIMITS);
            try (var root = builder.resolve(CATALOGUE);
                 var changed = root.forRequest(
                     query(true), NavigationSections.builder().steeringRecipe(replacement).build(),
                     SectionRequestContract.LIMITS)) {
                try {
                    root.forRequest(query(false), empty(), SectionRequestContract.LIMITS);
                    throw new AssertionError("missing repair revision");
                } catch (PlanningException refused) {
                    require(refused.report().status() == Status.INVALID,
                            "repair revision remains mandatory");
                }
                var report = changed.sectionRequestReport().orElseThrow();
                require(report.configuration().orElseThrow().steeringChoice().orElseThrow()
                                    instanceof SteeringChoice.Recipe &&
                            report.repair().orElseThrow().steeringChoice().orElseThrow() instanceof
                                SteeringChoice.Recipe &&
                            report.configuration().orElseThrow().origins().request().contains(
                                Section.STEERING_CHOICE),
                        "native request replacement and repair");
                try {
                    root.forRequest(query(true), sections(value), SectionRequestContract.LIMITS);
                    throw new AssertionError("physics permission bypass");
                } catch (PlanningException refused) {
                    require(refused.report().status() == Status.REFUSED,
                            "choice grant cannot change physics");
                }
            }
        }
        try (var value = program("rgn.seek"); var other = program("rgn.arrive");
             var builder = composed()) {
            builder.common(commonSections(value), COMMON_LIMITS)
                .requestPolicy(NavigationSections.Policy.allow());
            try (var root = builder.resolve(CATALOGUE)) {
                try {
                    root.forRequest(query(true),
                                    NavigationSections.builder().steeringProgram(other).build(),
                                    SectionRequestContract.LIMITS);
                    throw new AssertionError("ungranted program");
                } catch (PlanningException refused) {
                    require(refused.report().status() == Status.REFUSED, "same choice permission");
                }
            }
        }
        try (var value = program("rgn.seek"); var other = program("rgn.arrive");
             var builder = composed()) {
            builder.common(commonSections(value), COMMON_LIMITS);
            try (var root = builder.resolve(CATALOGUE);
                 var changed = root.forRequest(
                     query(true), NavigationSections.builder().steeringProgram(other).build(),
                     SectionRequestContract.LIMITS)) {
                checkSnapshot(
                    snapshot(
                        changed.sectionRequestReport().orElseThrow().configuration().orElseThrow()),
                    "rgn.arrive");
                require(changed.requestReport().orElseThrow().configuration().effective().equals(
                            query(true).revision()),
                        "native request revision");
            }
        }
    }
    private static void ownership() throws Exception {
        var value = program("rgn.seek");
        var builder = composed().common(commonSections(value), COMMON_LIMITS);
        value.close();
        var error = new AtomicReference<Throwable>();
        var foreign = new Thread(() -> {
            try {
                try {
                    builder.close();
                    throw new AssertionError("foreign builder close");
                } catch (IllegalStateException expected) {
                }
            } catch (Throwable thrown) {
                error.set(thrown);
            }
        });
        foreign.start();
        foreign.join();
        if (error.get() != null)
            throw new AssertionError(error.get());
        NavigationSections.Report saved;
        try (builder; var root = builder.resolve(CATALOGUE);
             var child = root.forRequest(query(true), empty(), SectionRequestContract.LIMITS)) {
            root.close();
            saved = child.sectionRequestReport().orElseThrow();
            checkSnapshot(snapshot(saved.configuration().orElseThrow()), "rgn.seek");
        }
        checkSnapshot(snapshot(saved.repair().orElseThrow()), "rgn.seek");
        try {
            snapshot(saved.configuration().orElseThrow()).branches().clear();
            throw new AssertionError("mutable native snapshot");
        } catch (UnsupportedOperationException expected) {
        }
        try (var source = program("rgn.seek"); var setup = composed()) {
            setup.common(commonSections(source), COMMON_LIMITS);
            var use = new Steering.Limits(3, 64, 8192, 8192, 8192, 4096);
            var outcome =
                source.compose(SteeringProgramContract.input(0, true, use), acquisition -> {
                    try {
                        setup.close();
                        throw new AssertionError("reentrant captured program retirement");
                    } catch (ExecutionException refused) {
                        require(refused.status() == Status.REENTRANT,
                                "capture retained outside callback");
                    }
                    return SteeringProgram.Observation.ready(SteeringProgramContract.intent(null));
                });
            require(outcome.preference().preference().status() == Status.READY,
                    "outer program unaffected by refused retirement");
            setup.close();
        }
        try (var setup = composed()) {
            try {
                setup.common(commonSections(new ForeignProgram()), COMMON_LIMITS);
                throw new AssertionError("foreign capability");
            } catch (IllegalArgumentException expected) {
            }
        }
    }
    private static final class ForeignProgram implements SteeringProgram {
        private AssertionError invoked() {
            return new AssertionError("Foreign program callback invoked");
        }
        @Override
        public Snapshot snapshot() {
            throw invoked();
        }
        @Override
        public Report report() {
            throw invoked();
        }
        @Override
        public SteeringProgram share(long bytes) {
            throw invoked();
        }
        @Override
        public Evaluation compose(Steering.Input input, ObservationSource source) {
            throw invoked();
        }
        @Override
        public Evaluation compose(Steering.Input input, ObservationSource source,
                                  Steering.SpringSettings spring) {
            throw invoked();
        }
        @Override
        public void close() {
            throw invoked();
        }
    }
    private static NavigationSections.Limits reporting(long bytes, long work) {
        var old = SectionRequestContract.LIMITS;
        return new NavigationSections.Limits(old.movement(), old.followingBytes(),
                                             old.maximumSmoothingPasses(), bytes, work);
    }
    private static void resources() {
        try (var value = program("rgn.seek"); var builder = composed()) {
            builder.common(commonSections(value), COMMON_LIMITS);
            try (var root = builder.resolve(CATALOGUE)) {
                var measured = inspect(root, true);
                try (var exact = root.forRequest(query(true), empty(),
                                                 reporting(measured.copiedReportBytes(),
                                                           measured.steeringInspectionWork()))) {
                    require(exact.sectionRequestReport().orElseThrow().copiedReportBytes() ==
                                measured.copiedReportBytes(),
                            "exact combined report cap");
                }
                for (boolean work : List.of(false, true)) {
                    try {
                        root.forRequest(
                            query(true), empty(),
                            reporting(measured.copiedReportBytes() - (work ? 0 : 1),
                                      measured.steeringInspectionWork() - (work ? 1 : 0)));
                        throw new AssertionError("inspection cap ignored");
                    } catch (PlanningException refused) {
                        require(refused.report().status() ==
                                        (work ? Status.WORK_LIMIT : Status.MEMORY_LIMIT) &&
                                    refused.report().work() ==
                                        measured.movement().navigation().orElseThrow().work(),
                                "refused report retains native debit");
                    }
                }
                checkSnapshot(snapshot(inspect(root, true).configuration().orElseThrow()),
                              "rgn.seek");
                System.out.println(
                    "profile program report bytes=" + measured.copiedReportBytes() +
                    " inspection work=" + measured.steeringInspectionWork() +
                    " native work=" + measured.movement().navigation().orElseThrow().work());
            }
        }
    }
    private static void consumers() {
        try (var value = program("rgn.seek"); var builder = composed()) {
            builder.configuration(sections(value), CONFIG);
            try (var root = builder.resolve(CATALOGUE)) {
                var old =
                    ProfileSteeringContract.request(ProfileSteeringContract.initial(true),
                                                    ProfileSteeringContract.LIMITS, null, null);
                var request = new SteeringPhase.ProfileRequest(
                    old.world(), old.execution(), old.observed(), "surface", old.duration(),
                    old.limits(), old.composition(), old.selection(), old.guards(), old.pose(),
                    old.avoidance());
                var host = new ProfileSteeringContract.Host();
                var refused = root.prepareSteeringPhase(request, host);
                require(refused.diagnostics().status() != Status.READY &&
                            refused.phase().isEmpty() && host.resolves == 0 &&
                            host.validations == 0,
                        "plain intent cannot bypass the configured native program");
            }
        }
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
