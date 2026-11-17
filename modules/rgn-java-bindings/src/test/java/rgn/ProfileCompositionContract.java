// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import com.sun.management.ThreadMXBean;
import java.lang.management.ManagementFactory;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.dsl.VolumeNavigation;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringChoice;
import rgn.movement.CorridorClearance;
import rgn.movement.MovementModel;
import rgn.movement.MovementPhase;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.preparation.PreparationSettings;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.CorridorObjective;
import rgn.navigation.search.CorridorPreference;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.search.SearchStrategy;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

/** Physical consumers of the fluent native constructor, rather than a second resolver. */
public final class ProfileCompositionContract {
    private static final Revision CATALOGUE = new Revision(201, 1);
    private static final PlanSmoothing.Parameters SMOOTHING = new PlanSmoothing.Parameters(
        new PlanSmoothing.Limits(4, 4096, 64, 8, 4, 8, 1 << 18, 1 << 18), Optional.empty(),
        Optional.of(new PlanSmoothing.Natural(1, 1e-5)));
    private ProfileCompositionContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length > 1 && args[1].equals("profile-corridor")) {
            require(args.length == 5, "profile-corridor warmup series plans");
            profileCorridor(GroundPlanner.load(Path.of(args[0])), Integer.parseInt(args[2]),
                            Integer.parseInt(args[3]), Integer.parseInt(args[4]));
            return;
        }
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = GroundPlanner.load(Path.of(args[0]));
        values();
        ownership();
        permissions(planner);
        corridorPreference(planner);
        corridorHost(planner);
        corridorObjective(planner);
        resources();
        physics(planner);
        System.out.println(
            "PASS profile composition: values/layers, ownership, permissions, resources, Ground/Volume physics");
    }
    static ProfileComposition.Settings settings(long work, long input, long wire) {
        return new ProfileComposition.Settings(
            new ProfileComposition.Revisions(new Revision(190, 1), new Revision(200, 1),
                                             new Revision(202, 1)),
            new NavigationProfile.SetupLimits(work, input, 4, 64, 8192, 8192),
            new ProfileComposition.CaptureLimits(8192, 16, 32, 32, 64, 65536),
            new ProfileComposition.StagingLimits(4096, 8, 65536), 128, wire, 32, 65536);
    }
    static ProfileComposition.Settings settings() { return settings(100000, 262144, 65536); }
    static NavigationProfile.Builder builder(ProfileComposition.Settings settings) {
        return builder(NavigationProfile.profile(settings));
    }
    static NavigationProfile.Builder builder(NavigationProfile.Builder builder) {
        var fixture = ProfileRequestContract.FIXTURE;
        var values = fixture.settings();
        var caps = fixture.limits();
        return builder.routing(values.strategy())
            .execution(new PreparationSettings(values.positionError(), values.velocityError(),
                                               values.timeError(), values.maximumStep()))
            .limits(new NavigationProfile.Limits(
                caps.searchStates(), caps.queueEntries(), caps.searchBytes(), caps.pathBytes(),
                caps.checkBytes(), caps.sequencePhases(), caps.sequenceScratchBytes(),
                caps.sequenceBytes(), caps.samplingBytes()))
            .movements(List.of(new NavigationProfile.NamedMove(
                           "surface", fixture.moves().getFirst(), OptionalDouble.empty())),
                       List.of("surface"));
    }
    private static NavigationProfile.Builder chain(ProfileComposition.Settings settings) {
        var caps = ProfileRequestContract.FIXTURE.limits();
        return builder(settings)
            .routing()
            .search(SearchStrategy.DIJKSTRA,
                    new NavigationRequest.Search(caps.searchStates(), caps.queueEntries(),
                                                 caps.searchBytes()))
            .repair(new NavigationProfile.RepairSettings(
                new Revision(203, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024))
            .end()
            .smoothing(SMOOTHING)
            .then(PlanSmoothing.Strategy.GREEDY_SHORTCUT)
            .then(PlanSmoothing.Strategy.NATURAL_CUBIC)
            .end();
    }
    private static NavigationRequest query(boolean repair) {
        return new NavigationRequest(new Revision(204, 1),
                                     repair ? Optional.of(new Revision(205, 1)) : Optional.empty(),
                                     Optional.empty(), OptionalLong.empty());
    }
    private static NavigationProfile.Builder resourceChain(ProfileComposition.Settings settings) {
        return chain(settings)
            .steering(steeringSettings())
            .avoidance(new NavigationSections.Avoidance(
                new Revision(191, 1), new OrientedFollowing.Avoidance(.01, 4, 24)))
            .end();
    }
    static NavigationSections.SteeringSettings steeringSettings() {
        return new NavigationSections.SteeringSettings(
            ProfileSteeringContract.steeringSettings(false), 4, 65536,
            new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()),
            Optional.empty());
    }
    private static SteeringRecipe recipe(String key) {
        return SteeringRecipe.builder(new SteeringRecipe.Limits(128, 65536, 4096, 8192))
            .linear(key)
            .build()
            .recipe()
            .orElseThrow();
    }
    private static void values() {
        var baseline = settings();
        var revisions = baseline.revisions();
        var absent = new Revision(0, 0);
        var withoutCommon = new ProfileComposition.Settings(
            new ProfileComposition.Revisions(absent, revisions.profile(), revisions.effective()),
            baseline.setup(), baseline.capture(), baseline.staging(),
            baseline.maximumStrategyKeyBytes(), baseline.maximumWireBytes(),
            baseline.maximumFollowingCandidates(), baseline.maximumFollowingBytes());
        var request = query(true);
        try (var builder = chain(withoutCommon); var root = builder.resolve(CATALOGUE);
             var child = root.forRequest(request, ProfileRequestContract.RESOLUTION)) {
            var report = child.requestReport().orElseThrow();
            require(
                report.configuration().common().equals(absent) &&
                    report.configuration().profile().orElseThrow().equals(revisions.profile()) &&
                    report.configuration().effective().equals(request.revision()) &&
                    report.repair().orElseThrow().common().equals(absent),
                "both request reports preserve unspecified common provenance");
        }
        try (var first = recipe("rgn.seek"); var second = recipe("rgn.arrive");
             var builder = chain(settings())) {
            var steering =
                builder.steering(steeringSettings())
                    .recipe(first)
                    .recipe(second)
                    .avoidance(new NavigationSections.Avoidance(
                        new Revision(191, 1), new OrientedFollowing.Avoidance(.01, 0, 24)));
            require(steering.end() == builder, "steering subchain returns the same parent");
            first.close();
            second.close();
            try (var root = builder.resolve(CATALOGUE);
                 var child = root.forRequest(query(true), NavigationSections.builder().build(),
                                             SectionRequestContract.LIMITS)) {
                var config =
                    child.sectionRequestReport().orElseThrow().configuration().orElseThrow();
                require(
                    config.steering().orElseThrow().settings().maximumSpeed() == 3 &&
                        config.steeringChoice()
                            .map(SteeringChoice.Recipe.class ::cast)
                            .map(SteeringChoice.Recipe::axes)
                            .orElseThrow()
                            .linear()
                            .orElseThrow()
                            .equals("rgn.arrive") &&
                        config.steeringAvoidance().orElseThrow().settings().maximumNeighbors() ==
                            0 &&
                        config.origins().profile().containsAll(List.of(
                            Section.STEERING, Section.STEERING_CHOICE, Section.STEERING_AVOIDANCE)),
                    "native replacements, explicit zero and three profile origins");
            }
            illegal(steering::end);
        }
        try (var builder = chain(settings())) {
            var routing = builder.routing();
            require(routing.end() == builder, "subchain returns the same parent");
            try (var root = builder.resolve(CATALOGUE);
                 var child = root.forRequest(query(true), NavigationSections.builder().build(),
                                             SectionRequestContract.LIMITS)) {
                var report = root.compositionReport().orElseThrow();
                var resolved = child.sectionRequestReport().orElseThrow();
                var configuration = resolved.configuration().orElseThrow();
                var provenance = resolved.movement().navigation().orElseThrow().configuration();
                require(report.status() == Status.READY && report.work() > 0 &&
                            report.capture().work() > 0 && report.staging().passes() == 2,
                        "native phase counters exposed");
                require(configuration.strategy().equals("rgn.dijkstra") &&
                            resolved.repair().orElseThrow().strategy().equals("rgn.dstarlite") &&
                            configuration.smoothing().orElseThrow().strategies().equals(
                                List.of("rgn.greedy-shortcut", "rgn.natural-cubic")) &&
                            configuration.origins().profile().containsAll(
                                List.of(Section.STRATEGY, Section.SMOOTHING)),
                        "native selection order and profile origins");
                require(provenance.common().equals(new Revision(190, 1)) &&
                            provenance.profile().orElseThrow().equals(new Revision(200, 1)),
                        "common/profile revisions remain distinct");
                root.close();
                require(resolved.configuration().orElseThrow().equals(configuration),
                        "owned inspection values");
            }
            illegal(routing::end);
        }
        try (var builder = chain(settings())) {
            illegal(() -> builder.smoothing(SMOOTHING));
            illegal(() -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(settings())) {
            builder.smoothing(SMOOTHING).then("rgn.greedy-shortcut").then("rgn.greedy-shortcut");
            try (var root = builder.resolve(CATALOGUE);
                 var child = root.forRequest(query(false), NavigationSections.builder().build(),
                                             SectionRequestContract.LIMITS)) {
                require(child.sectionRequestReport()
                            .orElseThrow()
                            .configuration()
                            .orElseThrow()
                            .smoothing()
                            .orElseThrow()
                            .strategies()
                            .equals(List.of("rgn.greedy-shortcut", "rgn.greedy-shortcut")),
                        "literal keys retain duplicate passes in order");
            }
        }
    }
    private static void ownership() throws InterruptedException {
        try (var selected =
                 SteeringRecipe.builder(new SteeringRecipe.Limits(128, 65536, 4096, 8192))
                     .linear("rgn.seek")
                     .build()
                     .recipe()
                     .orElseThrow();
             var builder = builder(settings())) {
            selected.close();
            illegal(()
                        -> builder.configuration(
                            NavigationSections.builder().steeringRecipe(selected).build(),
                            new NavigationProfile.ConfigurationLimits(128, 0, 0)));
            illegal(() -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(settings())) {
            var entries = new ArrayList<>(List.of(new NavigationProfile.NamedMove(
                "surface", ProfileRequestContract.FIXTURE.moves().getFirst(),
                OptionalDouble.empty())));
            var selected = new ArrayList<>(List.of("surface"));
            builder.movements(entries, selected);
            entries.clear();
            selected.clear();
            var routing = builder.routing();
            var wrong = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    routing.end();
                } catch (Throwable error) {
                    wrong.set(error);
                }
            });
            thread.start();
            thread.join();
            require(wrong.get() instanceof IllegalStateException, "thread confinement");
            try (var profile = builder.resolve(CATALOGUE)) {
                require(profile.compositionReport().orElseThrow().capture().movementItems() == 1,
                        "bounded list snapshot survives host mutation");
            }
            illegal(routing::end);
            illegal(() -> builder.resolve(CATALOGUE));
        }
        for (boolean ground : List.of(true, false)) {
            for (boolean avoiding : List.of(false, true)) {
                var selected =
                    SteeringRecipe.builder(new SteeringRecipe.Limits(128, 65536, 4096, 8192))
                        .linear("rgn.seek")
                        .build()
                        .recipe()
                        .orElseThrow();
                var input =
                    ProfileSteeringContract.request(ProfileSteeringContract.initial(ground),
                                                    ProfileSteeringContract.LIMITS, null, null);
                var key = input.movement();
                var sections =
                    NavigationSections.builder()
                        .checks(new NavigationSections.Checks(65536, .001, .002))
                        .execution(new NavigationSections.Execution(.01, .02, .003, .125, 65536))
                        .build();
                try (selected; var builder = builder(settings())) {
                    builder
                        .movements(List.of(new NavigationProfile.NamedMove(
                                       key, ProfileSteeringContract.model(ground),
                                       OptionalDouble.empty())),
                                   List.of(key))
                        .configuration(sections,
                                       new NavigationProfile.ConfigurationLimits(128, 0, 0));
                    var steering = builder.steering(steeringSettings()).recipe(selected);
                    if (avoiding)
                        steering.avoidance(new NavigationSections.Avoidance(
                            input.world().frame(), new OrientedFollowing.Avoidance(.01, 4, 24)));
                    selected.close();
                    try (var profile = builder.resolve(CATALOGUE);
                         var population =
                             avoiding ? ProfileSteeringContract.snapshot(input.observed(), true,
                                                                         input.world().source())
                                      : null) {
                        var observations = input.composition();
                        var inherited = new Steering.ExtendedComposition(
                            observations.axes(), null, null, null, OptionalDouble.empty(), null,
                            null, null, null, observations.settings());
                        var request = new SteeringPhase.ProfileRequest(
                            input.world(), input.execution(), input.observed(), key,
                            input.duration(), input.limits(), inherited, null, null, null, null);
                        var host = new ProfileSteeringContract.Host();
                        if (avoiding) {
                            require(
                                profile.prepareSteeringPhase(request, host)
                                            .diagnostics()
                                            .status() == Status.MISSING_DATA &&
                                    host.resolves == 0,
                                "fluent avoidance requires current observations before effects");
                            request = new SteeringPhase.ProfileRequest(
                                request.world(), request.execution(), request.observed(),
                                request.movement(), request.duration(), request.limits(), inherited,
                                null, null, null,
                                new SteeringPhase.LocalAvoidance(population, 0, true, null));
                        }
                        var prepared = profile.prepareSteeringPhase(request, host);
                        require(prepared.diagnostics().status() == Status.READY,
                                "independent native recipe acquisition: " + prepared.diagnostics());
                        require(
                            avoiding ? host.speed > 0 && host.speed < 3 : host.speed == 3,
                            "native avoidance modifies the physical velocity selected by the fluent profile");
                        try (var phase = prepared.phase().orElseThrow()) {
                            profile.close();
                            builder.close();
                            var driver =
                                new ExecutionDriver(input.observed().body(), input.world().source(),
                                                    input.observed().state());
                            for (int step = 0;
                                 step < 16 && phase.execution().report().arrival().isEmpty();
                                 ++step) {
                                var command = phase.execution()
                                                  .propose(driver.current, .125)
                                                  .command()
                                                  .orElseThrow();
                                var receipt = driver.apply(
                                    command,
                                    ExecutionDriver.references(phase.execution(), command));
                                phase.execution().acknowledge(new Receipt(
                                    receipt.execution(), receipt.sequence(), receipt.disposition(),
                                    receipt.issue(), receipt.movement(), receipt.observation(),
                                    receipt.regionalRevision(), receipt.regionalContinuation(),
                                    command.coordination(), command.steeringBoundary()));
                            }
                            require(driver.effects > 1 &&
                                        driver.current.state().position().x() > 0 &&
                                        phase.execution().report().arrival().orElseThrow().equals(
                                            driver.current) &&
                                        phase.execution().report().authority() == Authority.FREE,
                                    "observed physical execution outlives all setup owners");
                        }
                    }
                }
            }
        }
    }
    private static void permissions(GroundPlanner planner) {
        for (int collision = 0; collision < 3; ++collision) {
            try (var selected = recipe("rgn.seek"); var builder = builder(settings())) {
                var existing = NavigationSections.builder();
                var avoiding = new NavigationSections.Avoidance(
                    new Revision(191, 1), new OrientedFollowing.Avoidance(.01, 4, 24));
                if (collision == 0)
                    existing.steering(steeringSettings());
                if (collision == 1)
                    existing.steeringRecipe(selected);
                if (collision == 2)
                    existing.steeringAvoidance(avoiding);
                builder.configuration(existing.build(),
                                      new NavigationProfile.ConfigurationLimits(128, 0, 0));
                var steering = builder.steering(steeringSettings());
                if (collision == 1)
                    steering.recipe(selected);
                if (collision == 2)
                    steering.avoidance(avoiding);
                selected.close();
                var failure = refused(() -> builder.resolve(CATALOGUE), Status.INVALID);
                require(failure.compositionReport().isPresent(),
                        "the native resolver refuses equal captured/additional fields");
                illegal(steering::end);
            }
        }
        try (var builder = builder(settings())) {
            var steering = builder.steering(steeringSettings());
            illegal(() -> builder.steering(steeringSettings()));
            illegal(steering::end);
        }
        try (var builder = chain(settings()); var root = builder.resolve(CATALOGUE)) {
            var override = new NavigationRequest(
                new Revision(206, 1), Optional.of(new Revision(207, 1)),
                Optional.of(new NavigationRequest.Search(1, 2, 4096)), OptionalLong.empty());
            refused(
                () -> root.forRequest(override, ProfileRequestContract.RESOLUTION), Status.REFUSED);
            var sameRevision =
                new NavigationRequest(new Revision(202, 1), Optional.of(new Revision(208, 1)),
                                      Optional.empty(), OptionalLong.empty());
            refused(()
                        -> root.forRequest(sameRevision, ProfileRequestContract.RESOLUTION),
                    Status.INVALID);
        }
        try (var builder =
                 chain(settings())
                     .configuration(
                         NavigationSections.builder().strategy(SearchStrategy.A_STAR).build(),
                         new NavigationProfile.ConfigurationLimits(128, 0, 0))) {
            var failure = refused(() -> builder.resolve(CATALOGUE), Status.INVALID);
            require(failure.compositionReport().orElseThrow().status() == Status.INVALID,
                    "native collision report retained on refusal");
            illegal(() -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(settings())) {
            builder.routing().search("host.unregistered",
                                     new NavigationRequest.Search(1024, 2048, 1 << 22));
            try (var profile = builder.resolve(CATALOGUE);
                 var plan =
                     ProfileRequestContract.chain(planner, profile)
                         .open(ProfileRequestContract.FIXTURE.request(),
                               new GroundContract.Host(.5),
                               AttemptLimits.from(ProfileRequestContract.FIXTURE.limits()))) {
                finish(plan, Status.UNSUPPORTED);
            } catch (PlanningException failure) {
                require(failure.report().status() == Status.UNSUPPORTED,
                        "unknown strategy is explicit");
            }
        }
    }
    private static void corridorPreference(GroundPlanner planner) {
        var fastest = CorridorPreference.fastest();
        var clearance = CorridorPreference.clearance(.75);
        var balanced = CorridorPreference.balanced(1.5, 2);
        var limits = new NavigationProfile.ConfigurationLimits(128, 0, 0);
        var common = NavigationSections.builder().preference(clearance).build();
        var empty = NavigationSections.builder().build();
        var override = NavigationSections.builder().preference(balanced).build();
        var replacementRequest = new NavigationRequest(
            new Revision(206, 1), Optional.of(new Revision(207, 1)), Optional.empty(),
            OptionalLong.empty());
        try (var builder = builder(settings()).common(common, limits);
             var root = builder.resolve(CATALOGUE);
             var child = root.forRequest(query(false), empty, SectionRequestContract.LIMITS)) {
            var config = child.sectionRequestReport().orElseThrow().configuration().orElseThrow();
            require(config.routePreference().orElseThrow().equals(clearance) &&
                        config.origins().present().contains(Section.ROUTE_PREFERENCE) &&
                        !config.origins().profile().contains(Section.ROUTE_PREFERENCE) &&
                        !config.origins().request().contains(Section.ROUTE_PREFERENCE),
                    "common corridor settings inherit as one native section");
            refused(() -> root.forRequest(query(false), override, SectionRequestContract.LIMITS),
                    Status.REFUSED);
        }
        try (var builder = chain(settings()).common(common, limits)
                               .requestPolicy(NavigationSections.Policy.allow(Section.ROUTE_PREFERENCE))) {
            builder.routing().preference(fastest).end();
            try (var root = builder.resolve(CATALOGUE);
                 var inherited = root.forRequest(query(true), empty, SectionRequestContract.LIMITS);
                 var replaced =
                     root.forRequest(replacementRequest, override, SectionRequestContract.LIMITS)) {
                var inheritedReport = inherited.sectionRequestReport().orElseThrow();
                var config = inheritedReport.configuration().orElseThrow();
                require(config.routePreference().orElseThrow().equals(fastest) &&
                            config.origins().profile().contains(Section.ROUTE_PREFERENCE) &&
                            inheritedReport.repair().orElseThrow().routePreference().orElseThrow()
                                .equals(fastest),
                        "profile selection reaches both native search owners");
                var replacement = replaced.sectionRequestReport().orElseThrow();
                var updated = replacement.configuration().orElseThrow();
                require(updated.routePreference().orElseThrow().equals(balanced) &&
                            updated.origins().request().contains(Section.ROUTE_PREFERENCE) &&
                            replacement.repair().orElseThrow().routePreference().orElseThrow()
                                .equals(balanced),
                        "authorized request atomically replaces the corridor preference");
                var fixture = ProfileRequestContract.FIXTURE;
                try (var plan = ProfileRequestContract.chain(planner, root)
                                    .open(fixture.request(), new GroundContract.Host(.5),
                                          AttemptLimits.from(fixture.limits()))) {
                    finish(plan, Status.READY);
                }
                try (var plan = ProfileRequestContract.chain(planner, replaced)
                                    .open(fixture.request(), new GroundContract.Host(.5),
                                          AttemptLimits.from(fixture.limits()))) {
                    finish(plan, Status.UNSUPPORTED);
                } catch (PlanningException failure) {
                    require(failure.report().status() == Status.UNSUPPORTED,
                            "native search requires the clearance capability of its host");
                }
            }
        }
        try (var builder = builder(settings())) {
            builder.routing().preference(CorridorPreference.balanced(1, -1));
            refused(() -> builder.resolve(CATALOGUE), Status.INVALID);
        }
        try (var builder = builder(settings()).configuration(common, limits)) {
            builder.routing().preference(fastest);
            refused(() -> builder.resolve(CATALOGUE), Status.INVALID);
        }
    }
    private record ClearanceHost(GroundContract.Host ground, CorridorClearance routeClearance)
        implements GroundHost {
        ClearanceHost(CorridorClearance clearance) { this(new GroundContract.Host(.5), clearance); }
        @Override
        public Sample sample(int polygon, Vec3 point, long availableWork) {
            return ground.sample(polygon, point, availableWork);
        }
        @Override
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long work) {
            return ground.validate(body, phase, bounds, work);
        }
    }

    private static NavigationPlan openCorridor(GroundPlanner planner, NavigationProfile profile,
                                               GroundHost host) {
        var fixture = ProfileRequestContract.FIXTURE;
        return ProfileRequestContract.chain(planner, profile)
            .open(fixture.request(), host, AttemptLimits.from(fixture.limits()));
    }

    private static void corridorHost(GroundPlanner planner) {
        var borrowed = new AtomicReference<MovementTrajectory>();
        var host = new ClearanceHost((candidate, trajectory) -> {
            borrowed.set(trajectory);
            require(trajectory.body() == candidate.body() &&
                        trajectory.source().equals(candidate.source()) &&
                        trajectory.model().equals(candidate.phase().model()),
                    "clearance observes the same prepared candidate");
            return new CorridorClearance.Measurement(MovementStatus.READY,
                                                     fixtureClearance(trajectory));
        });
        try (var fast = builder(settings()); var wide = builder(settings())) {
            fast.routing().preference(CorridorPreference.fastest());
            wide.routing().preference(CorridorPreference.clearance(.75));
            List<Vec3> direct;
            try (var root = fast.resolve(CATALOGUE); var plan = openCorridor(planner, root, host)) {
                finish(plan, Status.READY);
                require(borrowed.get() == null, "fastest never calls the clearance host");
                direct = corridorPoints(plan);
            }
            try (var root = wide.resolve(CATALOGUE); var plan = openCorridor(planner, root, host)) {
                finish(plan, Status.READY);
                var preferred = corridorPoints(plan);
                require(!preferred.equals(direct),
                        "native route changes with the host clearance: " + direct + " / " + preferred);
                var trajectory = borrowed.get();
                require(trajectory != null && host.ground().validations() > 0,
                        "the mode measures clearance after native physical preparation");
                illegal(() -> trajectory.bounds(0, .1));
            }
        }
        try (var builder = builder(settings())) {
            builder.routing().preference(CorridorPreference.balanced(.75, 1));
            try (var root = builder.resolve(CATALOGUE)) {
                clearanceRefused(planner, root, (candidate, trajectory) ->
                    new CorridorClearance.Measurement(MovementStatus.MISSING_DATA, 0),
                    Status.MISSING_DATA);
                clearanceRefused(planner, root, (candidate, trajectory) -> {
                    require(!trajectory.consume(trajectory.remainingWork() + 1),
                            "the host cannot renew native work");
                    return new CorridorClearance.Measurement(MovementStatus.READY, 1);
                }, Status.WORK_LIMIT);
                clearanceRefused(planner, root, (candidate, trajectory) ->
                    new CorridorClearance.Measurement(MovementStatus.READY, -1), Status.INVALID);
                var cause = new IllegalStateException("clearance callback failure");
                var error = clearanceRefused(planner, root, (candidate, trajectory) -> {
                    throw cause;
                }, Status.CALLBACK_FAILURE);
                require(error != null && error.getCause() == cause, "retain the Java exception");
            }
        }
    }

    private static double fixtureClearance(MovementTrajectory trajectory) {
        var reference = trajectory.bounds(0, trajectory.duration());
        require(reference.status() == Status.READY && trajectory.consume(1),
                "bound the whole phase and charge the host geometry query");
        var bounds = reference.value().orElseThrow();
        // Fixture obstacle centred at (4, 1.25, 0), with a clear underpass.
        double xGap = Math.max(4 - bounds.maximum().x(), bounds.minimum().x() - 4) - .125;
        double yGap = 1.25 - (bounds.maximum().y() + .5);
        double zGap = Math.max(-bounds.maximum().z(), bounds.minimum().z()) - .125;
        return Math.max(0, Math.nextDown(Math.max(xGap, Math.max(yGap, zGap))));
    }

    private static void corridorObjective(GroundPlanner planner) {
        var borrowed = new AtomicReference<MovementTrajectory>();
        var custom = new CorridorObjective((candidate, trajectory) -> {
            borrowed.set(trajectory);
            require(trajectory.source().equals(candidate.source()) &&
                        trajectory.body() == candidate.body(),
                    "score receives the original checked phase");
            return new CorridorObjective.Score(MovementStatus.READY,
                candidate.phase().duration() * Math.max(0, .75 - fixtureClearance(trajectory)));
        });
        var objective = NavigationSections.builder().preference(custom).build();
        var empty = NavigationSections.builder().build();
        var limits = new NavigationProfile.ConfigurationLimits(128, 0, 0);
        try (var builder = chain(settings()).common(objective, limits);
             var root = builder.resolve(CATALOGUE);
             var child = root.forRequest(query(true), empty, SectionRequestContract.LIMITS)) {
            var report = child.sectionRequestReport().orElseThrow();
            require(report.configuration().orElseThrow().routePreference().orElseThrow() == custom
                        && report.repair().orElseThrow().routePreference().orElseThrow() == custom,
                    "common objective identity survives in both native configurations");
            refused(() -> root.forRequest(query(true), objective, SectionRequestContract.LIMITS),
                    Status.REFUSED);
        }
        try (var builder = chain(settings())
                               .requestPolicy(NavigationSections.Policy.allow(Section.ROUTE_PREFERENCE))) {
            builder.routing().preference(CorridorPreference.fastest());
            try (var root = builder.resolve(CATALOGUE);
                 var child = root.forRequest(query(true), objective, SectionRequestContract.LIMITS);
                 var fastest = openCorridor(planner, root, new GroundContract.Host(.5));
                 var scored = openCorridor(planner, child, new GroundContract.Host(.5))) {
                var report = child.sectionRequestReport().orElseThrow();
                require(report.configuration().orElseThrow().routePreference().orElseThrow() == custom
                            && report.configuration().orElseThrow().origins().request()
                                   .contains(Section.ROUTE_PREFERENCE)
                            && report.repair().orElseThrow().routePreference().orElseThrow() == custom,
                        "authorized replacement shares the scorer with repair");
                var originalLimits = SectionRequestContract.LIMITS;
                var movement = originalLimits.movement();
                var noControls = new NavigationSections.Limits(
                    new MovementRequest.Limits(movement.navigation(), movement.wireBytes(), 0,
                                               movement.movementBytes()),
                    originalLimits.followingBytes(), originalLimits.maximumSmoothingPasses(),
                    originalLimits.maximumReportBytes(), originalLimits.maximumSteeringInspectionWork());
                refused(() -> root.forRequest(query(true), objective, noControls),
                        Status.MEMORY_LIMIT);
                child.close();
                root.close();
                builder.close();
                finish(fastest, Status.READY);
                require(borrowed.get() == null, "integrated objective never calls a host scorer");
                finish(scored, Status.READY);
                require(!corridorPoints(fastest).equals(corridorPoints(scored)) &&
                            borrowed.get() != null,
                        "the retained scorer changes the physical route after profile closure");
                illegal(() -> borrowed.get().remainingWork());
            }
        }

        objectiveRefused(planner, (candidate, trajectory) ->
            new CorridorObjective.Score(MovementStatus.READY, -1), Status.INVALID);
        objectiveRefused(planner, (candidate, trajectory) ->
            new CorridorObjective.Score(MovementStatus.READY, Double.POSITIVE_INFINITY),
            Status.NUMERIC_RANGE);
        objectiveRefused(planner, (candidate, trajectory) -> {
            require(!trajectory.consume(trajectory.remainingWork() + 1), "use the same grant");
            return new CorridorObjective.Score(MovementStatus.READY, 1);
        }, Status.WORK_LIMIT);
        var original = new IllegalStateException("custom objective failure");
        var failure = objectiveRefused(planner, (candidate, trajectory) -> {
            throw original;
        }, Status.CALLBACK_FAILURE);
        require(failure != null && failure.getCause() == original,
                "the original scoring exception is delivered to the plan's owner");
    }

    private static PlanningException objectiveRefused(GroundPlanner planner,
                                                       CorridorObjective.Scorer scorer,
                                                       Status expected) {
        try (var builder = builder(settings())) {
            builder.routing().preference(new CorridorObjective(scorer));
            try (var profile = builder.resolve(CATALOGUE);
                 var plan = openCorridor(planner, profile, new GroundContract.Host(.5))) {
                finish(plan, expected);
                require(plan.report().phases() == 0, "failed scores publish no route");
                return null;
            } catch (PlanningException failure) {
                require(failure.report().status() == expected, "score refusal: " + failure.report());
                return failure;
            }
        }
    }

    private static List<Vec3> corridorPoints(NavigationPlan plan) {
        var points = new ArrayList<Vec3>();
        long phases = plan.report().phases();
        for (long index = 0; index < phases; ++index)
            points.add(plan.phase(index).orElseThrow().terminal().position());
        return points;
    }

    private static final class DurationScorer implements CorridorObjective.Scorer {
        private long calls;

        @Override
        public CorridorObjective.Score score(MovementModel.Candidate candidate,
                                             MovementTrajectory trajectory) {
            ++calls;
            return new CorridorObjective.Score(MovementStatus.READY, candidate.phase().duration());
        }
    }

    private record CorridorRun(long nanos, long allocated, long credits, long callbacks) {}

    private static List<MovementPhase> preparedCorridor(NavigationPlan plan, long phases) {
        var prepared = new ArrayList<MovementPhase>();
        for (long position = 0; position < phases; ++position)
            prepared.add(plan.phase(position).orElseThrow());
        return prepared;
    }

    private static CorridorRun measureCorridor(GroundPlanner planner, NavigationProfile profile,
                                               int plans, ThreadMXBean memory,
                                               DurationScorer scorer,
                                               List<MovementPhase> expected) {
        var host = new GroundContract.Host(.5);
        long elapsed = 0, allocated = 0, credits = 0, callbacksBefore = scorer.calls;
        for (int index = 0; index < plans; ++index) {
            try (var plan = openCorridor(planner, profile, host)) {
                long bytesBefore = memory.getCurrentThreadAllocatedBytes();
                long start = System.nanoTime();
                var report = finish(plan, Status.READY);
                elapsed += System.nanoTime() - start;
                long bytesAfter = memory.getCurrentThreadAllocatedBytes();
                require(bytesBefore >= 0 && bytesAfter >= bytesBefore,
                        "thread allocation counter remains available");
                allocated += bytesAfter - bytesBefore;
                credits += report.work();
                require(expected.equals(preparedCorridor(plan, report.phases())),
                        "equivalent score preserves every realized phase");
            }
        }
        return new CorridorRun(elapsed, allocated, credits, scorer.calls - callbacksBefore);
    }

    private static void profileCorridor(GroundPlanner planner, int warmup, int series, int plans) {
        require(warmup > 0 && warmup <= 4096 && series >= 2 && series <= 256 && plans > 0 &&
                    plans <= 256, "bounded positive corridor measurement");
        var memory = ManagementFactory.getPlatformMXBean(ThreadMXBean.class);
        require(memory != null && memory.isThreadAllocatedMemorySupported(),
                "JVM thread allocation counter is required");
        if (!memory.isThreadAllocatedMemoryEnabled())
            memory.setThreadAllocatedMemoryEnabled(true);
        var scorer = new DurationScorer();
        try (var nativeBuilder = builder(settings()); var javaBuilder = builder(settings())) {
            nativeBuilder.routing().preference(CorridorPreference.fastest());
            javaBuilder.routing().preference(new CorridorObjective(scorer));
            try (var nativeProfile = nativeBuilder.resolve(CATALOGUE);
                 var javaProfile = javaBuilder.resolve(CATALOGUE)) {
                List<MovementPhase> expected;
                try (var first = openCorridor(planner, nativeProfile, new GroundContract.Host(.5))) {
                    expected = preparedCorridor(first, finish(first, Status.READY).phases());
                }
                measureCorridor(planner, nativeProfile, warmup, memory, scorer, expected);
                measureCorridor(planner, javaProfile, warmup, memory, scorer, expected);
                var nativeRuns = new CorridorRun[series];
                var javaRuns = new CorridorRun[series];
                for (int index = 0; index < series; ++index) {
                    if ((index & 1) == 0) {
                        nativeRuns[index] = measureCorridor(planner, nativeProfile, plans, memory,
                                                           scorer, expected);
                        javaRuns[index] = measureCorridor(planner, javaProfile, plans, memory,
                                                         scorer, expected);
                    } else {
                        javaRuns[index] = measureCorridor(planner, javaProfile, plans, memory,
                                                         scorer, expected);
                        nativeRuns[index] = measureCorridor(planner, nativeProfile, plans, memory,
                                                           scorer, expected);
                    }
                    require(nativeRuns[index].callbacks() == 0 && javaRuns[index].callbacks() > 0 &&
                                javaRuns[index].credits() - nativeRuns[index].credits() ==
                                    javaRuns[index].callbacks(),
                            "one extra native credit for each Java score");
                }
                var deltas = new CorridorRun[series];
                for (int index = 0; index < series; ++index) {
                    var baseline = nativeRuns[index];
                    var custom = javaRuns[index];
                    deltas[index] = new CorridorRun(custom.nanos() - baseline.nanos(),
                                                   custom.allocated() - baseline.allocated(),
                                                   custom.credits() - baseline.credits(),
                                                   custom.callbacks());
                }
                System.out.printf(Locale.ROOT, "corridor warmup=%d series=%d plans=%d phases=%d%n",
                                  warmup, series, plans, expected.size());
                printCorridorRuns("native", nativeRuns);
                printCorridorRuns("java", javaRuns);
                printCorridorRuns("paired_delta", deltas);
            }
        }
    }

    private static void printCorridorRuns(String mode, CorridorRun[] runs) {
        var time = Arrays.stream(runs).mapToLong(CorridorRun::nanos).sorted().toArray();
        var bytes = Arrays.stream(runs).mapToLong(CorridorRun::allocated).sorted().toArray();
        var work = Arrays.stream(runs).mapToLong(CorridorRun::credits).summaryStatistics();
        var calls = Arrays.stream(runs).mapToLong(CorridorRun::callbacks).summaryStatistics();
        int middle = runs.length / 2, p95 = (int)Math.ceil(.95 * runs.length) - 1;
        int lowerMiddle = (runs.length - 1) / 2;
        System.out.printf(Locale.ROOT,
            "%s median_ms=%.6f p95_ms=%.6f median_allocated=%.1f allocated_range=%d..%d "
                + "credits=%d..%d callbacks=%d..%d%n",
            mode, (time[middle] + time[lowerMiddle]) / 2e6, time[p95] / 1e6,
            (bytes[middle] + bytes[lowerMiddle]) / 2.0, bytes[0], bytes[bytes.length - 1],
            work.getMin(), work.getMax(), calls.getMin(), calls.getMax());
    }

    private static PlanningException clearanceRefused(GroundPlanner planner, NavigationProfile root,
                                                       CorridorClearance callback, Status expected) {
        try (var plan = openCorridor(planner, root, new ClearanceHost(callback))) {
            finish(plan, expected);
            require(plan.report().phases() == 0, "a failed clearance exposes no prepared route");
            return null;
        } catch (PlanningException failure) {
            require(failure.report().status() == expected, "clearance refusal: " + failure.report());
            return failure;
        }
    }
    private static void nestedCloseFailure() {
        var failure = new AtomicReference<Throwable>();
        try (var active = ProfileSteeringContract.profile(true, false, 0, false);
             var selected = recipe("rgn.seek"); var nested = builder(settings())) {
            nested
                .configuration(NavigationSections.builder().steeringRecipe(selected).build(),
                               new NavigationProfile.ConfigurationLimits(128, 0, 0))
                .steering(steeringSettings())
                .recipe(selected);
            selected.close();
            var host = new ProfileSteeringContract.Host();
            host.duringValidation = () -> {
                try (var unexpected = nested.resolve(CATALOGUE)) {
                    failure.set(new AssertionError("Nested native composition succeeded"));
                } catch (Throwable refused) {
                    failure.set(refused);
                }
            };
            var prepared = active.prepareSteeringPhase(
                ProfileSteeringContract.request(ProfileSteeringContract.initial(true),
                                                ProfileSteeringContract.LIMITS, null, null),
                host);
            require(prepared.diagnostics().status() == Status.READY,
                    "outer phase survives nested cleanup refusal");
            try (var phase = prepared.phase().orElseThrow()) {
                require(failure.get() instanceof PlanningException &&
                            ((PlanningException)failure.get()).report().status() ==
                                Status.REENTRANT,
                        "cleanup cannot mask the original native refusal: " + failure.get());
                var suppressed = failure.get().getSuppressed();
                require(
                    suppressed.length == 1 && suppressed[0].getSuppressed().length == 1,
                    "both setup acquisitions attempt retirement and retain their refusal causes");
                nested.close(); // Explicit retirement after the enclosing native callback returns.
                illegal(() -> nested.resolve(CATALOGUE));
            }
        }
    }
    private static void resources() {
        nestedCloseFailure();
        var callback = new AtomicReference<Throwable>();
        try (var active = ProfileSteeringContract.profile(true, false, 0, false)) {
            var host = new ProfileSteeringContract.Host();
            host.duringValidation = () -> {
                try (var nested = builder(settings()); var unexpected = nested.resolve(CATALOGUE)) {
                    callback.set(new AssertionError("Nested native composition succeeded"));
                } catch (Throwable failure) {
                    callback.set(failure);
                }
            };
            var prepared = active.prepareSteeringPhase(
                ProfileSteeringContract.request(ProfileSteeringContract.initial(true),
                                                ProfileSteeringContract.LIMITS, null, null),
                host);
            require(prepared.diagnostics().status() == Status.READY,
                    "outer native callback remains valid");
            try (var phase = prepared.phase().orElseThrow()) {
                require(
                    callback.get() instanceof PlanningException &&
                        ((PlanningException)callback.get()).report().status() == Status.REENTRANT,
                    "early native refusal must not decode an unwritten report: " + callback.get());
                var refused = (PlanningException)callback.get();
                require(refused.report().work() == 0 && refused.compositionReport().isEmpty(),
                        "an unwritten native report grants no invented counters");
            }
        }
        ProfileComposition.Report measured;
        try (var builder = resourceChain(settings()); var root = builder.resolve(CATALOGUE)) {
            measured = root.compositionReport().orElseThrow();
        }
        try (var builder = resourceChain(
                 settings(measured.work(), measured.conversionPeakBytes(), measured.wireBytes()));
             var root = builder.resolve(CATALOGUE)) {
            require(root.compositionReport().orElseThrow().equals(measured),
                    "exact explicit grants");
        }
        for (int bound = 0; bound < 3; ++bound) {
            var limits = settings(measured.work() - (bound == 0 ? 1 : 0),
                                  measured.conversionPeakBytes() - (bound == 1 ? 1 : 0),
                                  measured.wireBytes() - (bound == 2 ? 1 : 0));
            try (var builder = resourceChain(limits)) {
                var failure = refused(()
                                          -> builder.resolve(CATALOGUE),
                                      bound == 0 ? Status.WORK_LIMIT : Status.MEMORY_LIMIT);
                require(failure.compositionReport().isPresent() == (bound != 2),
                        "pre-native wire failure and native report distinguished");
                illegal(() -> builder.resolve(CATALOGUE));
            }
        }
        try (var builder = builder(settings())) {
            var smoothing = builder.smoothing(SMOOTHING);
            for (int i = 0; i < SMOOTHING.limits().maximumPasses(); ++i)
                smoothing.then(PlanSmoothing.Strategy.GREEDY_SHORTCUT);
            refused(
                () -> smoothing.then(PlanSmoothing.Strategy.GREEDY_SHORTCUT), Status.MEMORY_LIMIT);
            illegal(smoothing::end);
        }
        try (var builder = builder(settings())) {
            try {
                builder.routing().search((String)null, new NavigationRequest.Search(1, 2, 4096));
                throw new AssertionError("null key accepted");
            } catch (NullPointerException expected) {
            }
            illegal(() -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(settings())) {
            refused(
                ()
                    -> builder.routing().search("\uD800", new NavigationRequest.Search(1, 2, 4096)),
                Status.INVALID);
            illegal(() -> builder.resolve(CATALOGUE));
        }
        try (var selected =
                 SteeringRecipe.builder(new SteeringRecipe.Limits(128, 65536, 4096, 8192))
                     .linear("rgn.seek")
                     .build()
                     .recipe()
                     .orElseThrow();
             var builder = builder(settings(100000, 262144, 0))) {
            refused(()
                        -> builder.configuration(
                            NavigationSections.builder().steeringRecipe(selected).build(),
                            new NavigationProfile.ConfigurationLimits(128, 0, 0)),
                    Status.MEMORY_LIMIT);
            illegal(() -> builder.resolve(CATALOGUE));
        }
        try (var builder = builder(settings())) {
            var selected = new AbstractList<String>() {
                @Override
                public int size() {
                    return 1;
                }
                @Override
                public String get(int index) {
                    illegal(builder::close); // Host swallows the reentrant failure.
                    return "surface";
                }
            };
            illegal(()
                        -> builder.movements(
                            List.of(new NavigationProfile.NamedMove(
                                "surface", ProfileRequestContract.FIXTURE.moves().getFirst(),
                                OptionalDouble.empty())),
                            selected));
            illegal(() -> builder.resolve(CATALOGUE));
        }
        System.out.println("composition work=" + measured.work() + " nativePeak=" +
                           measured.conversionPeakBytes() + " wire=" + measured.wireBytes());
    }
    private static void physics(GroundPlanner planner) {
        var fixture = ProfileRequestContract.FIXTURE;
        var groundCaps = fixture.limits();
        var noStates =
            new NavigationRequest.Search(0, groundCaps.queueEntries(), groundCaps.searchBytes());
        try (var builder = builder(settings())) {
            builder.routing().search(SearchStrategy.DIJKSTRA, noStates).end();
            try (var root = builder.resolve(CATALOGUE)) {
                try (var plan = ProfileRequestContract.chain(planner, root)
                                    .open(fixture.request(), new GroundContract.Host(.5),
                                          AttemptLimits.from(groundCaps))) {
                    finish(plan, Status.MEMORY_LIMIT);
                } catch (PlanningException failure) {
                    require(failure.report().status() == Status.MEMORY_LIMIT,
                            "zero root search cap is enforced during Ground opening");
                }
            }
        }
        var groundSections =
            NavigationSections.builder()
                .checks(new NavigationSections.Checks(16384, .001, .002))
                .execution(new NavigationSections.Execution(.01, .02, .003, .0625, 32768))
                .build();
        try (var builder = chain(settings())
                               .configuration(groundSections,
                                              new NavigationProfile.ConfigurationLimits(128, 0, 0));
             var root = builder.resolve(CATALOGUE);
             var plan = ProfileRequestContract.chain(planner, root)
                            .open(fixture.request(), new GroundContract.Host(.5),
                                  AttemptLimits.from(groundCaps))) {
            root.close();
            finish(plan, Status.READY);
            SectionRequestContract.driveToObservedArrival(plan);
        }
        try (var builder = chain(settings()); var root = builder.resolve(CATALOGUE);
             var plan = ProfileRequestContract.chain(planner, root)
                            .open(fixture.request(), new GroundContract.Host(.5),
                                  AttemptLimits.from(fixture.limits()))) {
            root.close();
            finish(plan, Status.READY);
            smooth(plan);
        }
        var volume = VolumeContract.fixture(1024, 1 << 20, VolumeContract.GOAL);
        var caps = volume.limits();
        var preparation = caps.preparation();
        var move = volume.moves().getFirst();
        try (var builder =
                 chain(settings())
                     .execution(volume.settings().execution())
                     .limits(new NavigationProfile.Limits(
                         caps.searchStates(), caps.queueEntries(), caps.searchBytes(),
                         caps.pathBytes(), preparation.checkBytes(), preparation.sequencePhases(),
                         preparation.sequenceScratchBytes(), preparation.sequenceBytes(),
                         preparation.samplingBytes()))
                     .movements(List.of(new NavigationProfile.NamedMove(
                                    "volume", move.movement(),
                                    OptionalDouble.of(move.maximumControlAcceleration()))),
                                List.of("volume"));
             var root = builder.resolve(CATALOGUE);
             var plan = new VolumeNavigation()
                            .agent(volume.body())
                            .usingProfile(root)
                            .in(new VolumeNavigation.World(volume.world(), volume.domain(),
                                                           volume.gravity()))
                            .variants(volume.variants())
                            .from(volume.start())
                            .goal(volume.goal())
                            .open(volume.request(), new VolumeContract.Host(),
                                  new VolumeRequest.AttemptLimits(
                                      preparation.work(), preparation.inputBytes(),
                                      caps.volumeTemporaryBytes(), caps.volumeRetainedBytes(),
                                      caps.volumeCells(), caps.sourceBytes(),
                                      caps.sourceScratchBytes(), caps.proposalsPerState()))) {
            root.close();
            finish(plan, Status.READY);
            smooth(plan);
        }
    }
    private static void smooth(NavigationPlan plan) {
        var sequence = plan.smoothingRevision().orElseThrow();
        var input =
            new PlanSmoothing.Input(sequence, new Revision(209, 1),
                                    new Revision(sequence.identity(), sequence.revision() + 1),
                                    List.of(0L), List.of(), true, 1 << 20, 1024);
        var report = plan.smooth(input);
        require(report.status() == Status.READY && report.committed() &&
                    report.completedPasses() == 2,
                "native ordered smoothing reaches the physical plan: " + report);
    }
    private static NavigationPlan.Report finish(NavigationPlan plan, Status expected) {
        var report = plan.report();
        for (int step = 0; step < 128 && report.status() == Status.PLANNING; ++step)
            report = plan.advance(64);
        if (report.status() != expected)
            throw new AssertionError("bounded planning result: " + report);
        return report;
    }
    private static PlanningException refused(Runnable operation, Status expected) {
        try {
            operation.run();
        } catch (PlanningException failure) {
            require(failure.report().status() == expected, "refusal: " + failure.report());
            return failure;
        }
        throw new AssertionError("Expected refusal " + expected);
    }
    private static void illegal(Runnable operation) {
        try {
            operation.run();
        } catch (IllegalStateException expected) {
            return;
        }
        throw new AssertionError("Expected closed/reentrant/thread refusal");
    }
    private static void require(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
}
