// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.geometry.volume.NativeVolume;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.catalogue.NativeCatalogue;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.internal.jni.navigation.NavigationValues.Issue;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeAgentRequest.Domain;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.search.FactoryValues.Selection;
import rgn.internal.jni.navigation.search.NativeRegistries;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.runtime.NativeLibrary;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel;
import rgn.movement.MovementDescription;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.movement.State;
import rgn.movement.catalogue.MovementCatalogue;
import rgn.navigation.configuration.MovementRequest;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.IncrementalResources;
import rgn.navigation.configuration.NavigationSections.Sequence;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.profile.ProfileComposition;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairSelection;
import rgn.navigation.volume.VolumeHost.Classification;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest;
import rgn.navigation.volume.VolumeRequest.Variant;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.JniModelOwnersContract.description;

/** Real captured profile/volume/registry -> request -> static search -> physical sequence. */
public final class JniContextContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Vec3 ZERO = new Vec3(0, 0, 0), VELOCITY = new Vec3(1, 0, 0);
    private static final Revision WORLD = new Revision(7, 2),
                                  MODEL = new Revision(Long.MIN_VALUE + 3, 9),
                                  REQUEST = new Revision(17, 1);
    private static final State START = state(0), GOAL = state(2);
    private static final List<Variant> VARIANTS = List.of(new Variant(VELOCITY, 8));
    private static final VolumeSource SOURCE = new VolumeSource(BYTES, BYTES, 1000);
    private static final NativeContext.Limits CAPTURE =
        new NativeContext.Limits(8, 16, 16, BYTES, BYTES, WORK, BYTES);
    private static final NativePlan.Limits PLAN = new NativePlan.Limits(WORK, BYTES, BYTES);
    private static final NativeProfile.Policy POLICY = new NativeProfile.Policy(
        true, true, true, true, true, true, true, true, true, true, true, true);
    private static State state(double x) {
        return new State(new Vec3(x, 0, 0), VELOCITY, OptionalLong.empty(), 8);
    }
    private static void require(boolean condition, String message) {
        if (!condition)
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
    private static NativeVolume volume() {
        return NativeVolume
            .build(WORLD,
                   new VolumeRequest.Domain(ZERO,
                                            new Bounds(new Vec3(-4, -4, -4), new Vec3(4, 4, 4)), 2),
                   (bounds, available)
                       -> new Classification(Status.READY, Region.FREE, 0),
                   new NativeVolume.Limits(WORK, BYTES, BYTES, 1000, BYTES))
            .volume()
            .orElseThrow();
    }
    static NativeContext context() {
        try (var volume = volume();
             var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow()) {
            var result = NativeContext.volume(volume, VARIANTS, SOURCE, registries, CAPTURE);
            require(result.report().status() == Status.READY, "context capture " + result.report());
            return result.context().orElseThrow();
        }
    }
    static NativeProfile profile(String strategy) { return profile(strategy, description(false)); }
    static NativeProfile profile(String strategy, MovementDescription movement) {
        return profile(strategy, movement, Optional.empty());
    }
    static NativeProfile profile(String strategy, MovementDescription movement,
                                 Optional<RepairSelection> repair) {
        return profile(strategy, movement, repair, new MovementCatalogue.Generation(100, List.of(2.0)));
    }
    static NativeProfile profile(String strategy, MovementDescription movement,
                                 Optional<RepairSelection> repair, MovementCatalogue.Generation generation) {
        try (var catalogue =
                 NativeCatalogue
                     .create(new Revision(90, 1),
                             List.of(new MovementCatalogue.Entry(
                                 "host.motion", new MovementCatalogue.Declared(MODEL, movement),
                                 generation)),
                             new NativeCatalogue.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .catalogue()
                     .orElseThrow();
             var selection =
                 catalogue
                     .select(List.of("host.motion"), List.of(),
                             new NativeSelection.Limits(16, 4096, 16, BYTES, BYTES, WORK, BYTES))
                     .selection()
                     .orElseThrow()) {
            var result = NativeProfile.create(
                new NativeProfile.Input(
                    settings(strategy, Optional.empty()), NativeProfile.Overrides.none(),
                    new ProfileComposition.Revisions(new Revision(10, 1), new Revision(11, 1),
                                                     new Revision(12, 1)),
                    Optional.of(selection),
                    Optional.of(new MovementRequest.Policy(true, true, true)), POLICY,
                    Optional.of(POLICY), repair, Optional.empty()),
                new NativeProfile.SetupLimits(
                    WORK, BYTES, new NativeProfile.ConversionLimits(BYTES, 4096, 16, 16),
                    new ProfileComposition.CaptureLimits(4096, 16, 16, 16, 16, BYTES),
                    new ProfileComposition.StagingLimits(4096, 16, BYTES, 16),
                    new NativeProfile.ResolutionLimits(4096, 16, 4096, 16, BYTES, 16, BYTES)));
            require(result.report().status() == Status.READY, "profile " + result.report());
            return result.profile().orElseThrow();
        }
    }
    private static NativeProfile.Settings settings(String strategy,
                                                   Optional<IncrementalResources> incremental) {
        return new NativeProfile.Settings(
            strategy, new NavigationRequest.Search(64, 128, BYTES), new Checks(BYTES, 1e-6, 1e-6),
            new Sequence(16, BYTES, BYTES),
            new Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.empty()), BYTES, incremental,
            Optional.empty(), Optional.empty(), Optional.empty(), Optional.empty(),
            Optional.empty(), NativeProfile.Domains.GROUND_AND_VOLUME);
    }
    static NativeContext.ConfigurationBuild standaloneConfiguration(boolean incremental) {
        var key = incremental ? "rgn.lpastar" : "rgn.dijkstra";
        var repair = incremental ? Optional.of(new IncrementalResources(BYTES, 32))
                                 : Optional.<IncrementalResources>empty();
        var prepared = NativeContext.prepareConfiguration(
            new NativeContext.ConfigurationSetup(
                REQUEST, settings(key, repair), 4096, 16, 16,
                new NativeProfile.ResolutionLimits(4096, 0, 0, 0, 0, 16, BYTES)),
            key.length(), WORK);
        require(prepared.status() == Status.READY, "standalone configuration " + prepared);
        return prepared;
    }
    static NativeModel standaloneModel(Revision revision, MovementDescription description) {
        return (NativeModel)NativeModel
            .declared(revision, description, null,
                      new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
            .model()
            .orElseThrow();
    }
    static class World implements MovementWorld {
        Revision revision = WORLD;
        MovementRefusal refusal = MovementRefusal.NONE;
        RuntimeException error;
        Runnable nested;
        MovementTrajectory borrowed;
        int validates;
        @Override
        public Metadata metadata() {
            return new Metadata(revision, ZERO);
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory trajectory) {
            validates++;
            if (error != null)
                throw error;
            if (nested != null)
                nested.run();
            borrowed = trajectory;
            require(candidate.body() == BODY && trajectory.body() == BODY &&
                        trajectory.model().equals(MODEL),
                    "real body/model");
            var sampled = trajectory.sample(trajectory.duration() / 2);
            require(sampled.status() == Status.READY && sampled.value().isPresent(),
                    "real trajectory sample");
            require(trajectory.bounds(0, trajectory.duration()).status() == Status.READY,
                    "real interval envelope");
            return new Check(refusal == MovementRefusal.NONE ? MovementStatus.READY
                                                             : MovementStatus.REFUSED,
                             refusal, MovementCoverage.WHOLE_MOVEMENT, revision);
        }
    }
    private static NativeAgentRequest request(NativeContext context, NativeProfile profile,
                                              World world) {
        return context.agent(BODY, BYTES)
            .request()
            .orElseThrow()
            .usingProfile(profile)
            .in(world)
            .from(START)
            .goal(GOAL);
    }
    private static NativePlan open(NativeAgentRequest request) {
        var built = request.open(REQUEST, PLAN);
        require(built.report().status() == Status.READY, "open " + built.report());
        return built.plan().orElseThrow();
    }
    private static NativePlan.Report finish(NativePlan plan) {
        var result = plan.advance(1000);
        require(result.status() == Status.READY, "finish " + result);
        return result;
    }
    private static void composition() {
        for (var strategy : List.of("rgn.astar", "rgn.dijkstra")) {
            var world = new World();
            try (var context = context(); var profile = profile(strategy);
                 var request = request(context, profile, world); var plan = open(request)) {
                require(plan.report().status() == Status.PLANNING && plan.sequence().isEmpty(),
                        "no implicit advance");
                var result = finish(plan);
                var sequence = plan.sequence().orElseThrow();
                require(sequence.initial().equals(START) && sequence.terminal().equals(GOAL) &&
                            sequence.body() == BODY && sequence.source().equals(WORLD) &&
                            sequence.phases() > 0,
                        "prepared sequence");
                require(result.snapshot().orElseThrow().sequence().phases() == sequence.phases() &&
                            result.snapshot().orElseThrow().search().cost() == sequence.cost(),
                        "native cost and counts");
                var phase = plan.phase(0).orElseThrow();
                require(phase.candidate().phase().model().equals(MODEL) &&
                            phase.candidate().body() == BODY && phase.begin() == 0 &&
                            phase.end() > phase.begin() && world.validates > 0,
                        "physical phase");
                require(plan.phase(sequence.phases()).isEmpty(), "phase bounds");
                expect(IllegalStateException.class, () -> world.borrowed.sample(0));
                require(plan.report().work() == result.work(),
                        "inspection never renews/consumes search work");
            }
        }
        try (var context = context(); var profile = profile("rgn.astar");
             var request = request(context, profile, new World()).goal(START);
             var plan = open(request)) {
            finish(plan);
            require(plan.sequence().orElseThrow().phases() == 0 && plan.phase(0).isEmpty(),
                    "exact equal full-state path");
        }
    }
    private static void contracts() {
        try (var context = context(); var profile = profile("rgn.astar");
             var request = context.agent(BODY, BYTES).request().orElseThrow()) {
            require(request.open(REQUEST, PLAN).plan().isEmpty(),
                    "missing endpoints/profile/world");
            request.usingProfile(profile).from(START).goal(GOAL);
            require(request.open(REQUEST, PLAN).plan().isEmpty(), "world is explicit");
            request.in(new World()).from(Domain.GROUND, START);
            require(request.open(REQUEST, PLAN).plan().isEmpty(),
                    "wrong endpoint domain is refused");
            request.from(Domain.VOLUME, START).goal(Domain.VOLUME, GOAL);
            try (var plan = open(request)) {
                finish(plan);
            }
            request.from(new State(new Vec3(Double.NaN, 0, 0), VELOCITY, OptionalLong.empty(), 8));
            require(request.open(REQUEST, PLAN).plan().isEmpty(), "invalid state");
            request.from(START);
            try (var unsupported = profile("host.missing")) {
                request.usingProfile(unsupported);
                var result = request.open(REQUEST, PLAN);
                require(result.report().status() == Status.UNSUPPORTED && result.plan().isEmpty() &&
                            result.report().problem().issue() == Issue.STRATEGY,
                        "unknown key is not fallback");
            }
            request.usingProfile(profile);
            // SourceRevision equality is provenance, not a universal nonzero validity rule.
            try (var zero = request.open(new Revision(0, 0), PLAN).plan().orElseThrow()) {
                finish(zero);
                require(zero.sequence().orElseThrow().revision().equals(new Revision(0, 0)),
                        "native request revision preserves zero bits");
            }
        }
        expect(IllegalArgumentException.class, () -> new NativePlan.Limits(-1, 0, 0));
        try (var volume = volume();
             var registries = NativeRegistries.integrated(BYTES).registries().orElseThrow()) {
            var bomb = new AbstractList<Variant>() {
                @Override
                public int size() {
                    return 100;
                }
                @Override
                public Variant get(int index) {
                    throw new AssertionError("variant cap before get");
                }
            };
            require(
                NativeContext.volume(volume, bomb, SOURCE, registries, CAPTURE).report().status() ==
                    Status.MEMORY_LIMIT,
                "variant preflight");
        }
    }
    private static void ownership() throws Exception {
        var context = context();
        var shared = context.share(BYTES).context().orElseThrow();
        context.close();
        var profile = profile("rgn.astar");
        var world = new World();
        var request = request(shared, profile, world);
        shared.close();
        profile.close();
        expect(IllegalStateException.class, () -> request.usingProfile(profile));
        expect(IllegalStateException.class, () -> shared.agent(BODY, BYTES));
        var plan = open(request);
        request.goal(state(3));
        var next = open(request);
        request.close();
        try (plan; next) {
            finish(plan);
            finish(next);
            require(plan.sequence().orElseThrow().terminal().equals(GOAL) &&
                        next.sequence().orElseThrow().terminal().equals(state(3)),
                    "isolated captured requests");
            var copied = plan.phase(0).orElseThrow();
            AtomicReference<Throwable> error = new AtomicReference<>();
            var thread = Thread.ofPlatform().start(() -> {
                try {
                    plan.report();
                } catch (Throwable failure) {
                    error.set(failure);
                }
            });
            thread.join();
            require(error.get() instanceof WrongThreadException, "wrong thread");
            require(plan.cancel().status() == Status.CANCELLED && copied.candidate().body() == BODY,
                    "copied facts after cancel");
        }
        expect(IllegalStateException.class, plan::report);
        AtomicReference<Throwable> error = new AtomicReference<>();
        var thread = Thread.ofVirtual().start(() -> {
            try (var source = context(); var config = profile("rgn.astar");
                 var input = request(source, config, new World()); var result = open(input)) {
                Thread.sleep(1);
                finish(result);
            } catch (Throwable failure) {
                error.set(failure);
            }
        });
        thread.join();
        require(error.get() == null, "virtual owner " + error.get());
    }
    private static void resources() {
        standaloneVolume();
        var registryBuild = NativeRegistries.integrated(BYTES);
        var registryBytes = registryBuild.handleBytes();
        try (var registries = registryBuild.registries().orElseThrow(); var volume = volume()) {
            require(NativeRegistries.integrated(registryBytes - 1).registries().isEmpty(),
                    "registry peer cap");
            var capture = NativeContext.volume(volume, VARIANTS, SOURCE, registries, CAPTURE);
            var report = capture.report();
            var variantBytes = NativeContext.controls().variantBytes();
            var inputs =
                new NativeContext.Limits(0, 0, 1, variantBytes, report.conversionPeakBytes(),
                                         report.work(), report.handleBytes(), true);
            var split = NativeContext.volume(volume, VARIANTS, SOURCE, registries, inputs);
            try (var owner = split.context().orElseThrow()) {
                var stats = split.report().statistics();
                require(stats.residentBytes() == variantBytes &&
                            stats.peakBytes() == variantBytes && stats.contextControlBytes() > 0 &&
                            report.statistics().contextControlBytes() == 0,
                        "copied input quota excludes the fixed context");
            }
            var shortInputs =
                new NativeContext.Limits(0, 0, 1, variantBytes - 1, report.conversionPeakBytes(),
                                         report.work(), report.handleBytes(), true);
            var denied = NativeContext.volume(volume, VARIANTS, SOURCE, registries, shortInputs);
            require(denied.report().status() == Status.MEMORY_LIMIT && denied.context().isEmpty(),
                    "reduced copied input cap publishes no context");
            try (var context = capture.context().orElseThrow()) {
                var exact = new NativeContext.Limits(8, 16, 1, report.statistics().peakBytes(),
                                                     report.conversionPeakBytes(), report.work(),
                                                     report.handleBytes());
                try (var admitted =
                         NativeContext.volume(volume, VARIANTS, SOURCE, registries, exact)
                             .context()
                             .orElseThrow()) {
                    var share = admitted.share(report.handleBytes());
                    require(share.report().status() == Status.READY, "exact capture/share");
                    share.context().orElseThrow().close();
                }
                for (var cap : List.of(
                         new NativeContext.Limits(8, 16, 1, BYTES, BYTES, report.work() - 1, BYTES),
                         new NativeContext.Limits(8, 16, 1, report.statistics().peakBytes() - 1,
                                                  BYTES, WORK, BYTES),
                         new NativeContext.Limits(8, 16, 1, BYTES, report.conversionPeakBytes() - 1,
                                                  WORK, BYTES),
                         new NativeContext.Limits(8, 16, 1, BYTES, BYTES, WORK,
                                                  report.handleBytes() - 1))) {
                    require(NativeContext.volume(volume, VARIANTS, SOURCE, registries, cap)
                                .context()
                                .isEmpty(),
                            "reduced context cap");
                }
                var agent = context.agent(BODY, BYTES);
                try (var request = agent.request().orElseThrow();
                     var profile = profile("rgn.astar")) {
                    require(context.agent(BODY, agent.handleBytes() - 1).request().isEmpty(),
                            "request peer cap");
                    request.usingProfile(profile).in(new World()).from(START).goal(GOAL);
                    long work, peak, handle;
                    try (var baseline = open(request)) {
                        var done = finish(baseline);
                        work = done.work();
                        peak = done.peakBytes();
                        handle = done.handleBytes();
                    }
                    try (var exactPlan =
                             request.open(REQUEST, new NativePlan.Limits(work, peak, handle))
                                 .plan()
                                 .orElseThrow()) {
                        require(finish(exactPlan).work() == work,
                                "exact plan cumulative grant/PMR");
                    }
                    require(request.open(REQUEST, new NativePlan.Limits(WORK, BYTES, handle - 1))
                                .plan()
                                .isEmpty(),
                            "plan peer cap");
                    for (var limits : List.of(new NativePlan.Limits(work - 1, BYTES, handle),
                                              new NativePlan.Limits(WORK, peak - 1, handle))) {
                        var limited = request.open(REQUEST, limits);
                        if (limited.plan().isPresent()) {
                            try (var plan = limited.plan().orElseThrow()) {
                                var result = plan.advance(1000);
                                require(result.status() == (limits.work() < work
                                                                ? Status.WORK_LIMIT
                                                                : Status.MEMORY_LIMIT),
                                        "plan resource refusal");
                            }
                        } else
                            require(limited.report().status() != Status.READY, "opening refusal");
                    }
                    try (var sliced = open(request)) {
                        var zero = sliced.advance(0);
                        var first = sliced.advance(1);
                        var second = sliced.advance(1);
                        require(zero.status() == Status.PLANNING && first.work() >= zero.work() &&
                                    second.work() >= first.work(),
                                "slicing preserves cumulative work");
                    }
                }
            }
        }
    }
    private static void standaloneVolume() {
        var first = new Revision(91, 2);
        var second = new Revision(90, 2);
        var prepared = standaloneConfiguration(true);
        try (var configuration = prepared.configuration().orElseThrow();
             var a = standaloneModel(first, description(false));
             var b = standaloneModel(second, description(false)); var volume = volume()) {
            var registries = new Selection(Optional.empty(), Optional.empty());
            var choices = new ArrayList<>(
                List.of(new NativeContext.Choice(a, 100, 2), new NativeContext.Choice(b, 100, 2)));
            var setup = new NativeContext.Standalone(configuration, choices);
            var baseline =
                NativeContext.volume(volume, VARIANTS, SOURCE, registries, CAPTURE, setup);
            var report = baseline.report();
            require(report.status() == Status.READY && report.statistics().choices() == 2 &&
                        report.statistics().durations() == 2,
                    "standalone inputs captured with no catalogue " + report);
            baseline.context().orElseThrow().close();
            var exact = new NativeContext.Limits(2, 2, 1, report.statistics().peakBytes(),
                                                 report.conversionPeakBytes(), report.work(),
                                                 report.handleBytes());
            var shortInput =
                new NativeContext.Limits(2, 2, 1, exact.maximumBytes(), exact.inputBytes() - 1,
                                         exact.work(), exact.maximumHandleBytes());
            var refused =
                NativeContext.volume(volume, VARIANTS, SOURCE, registries, shortInput, setup);
            require(refused.report().status() == Status.MEMORY_LIMIT && refused.context().isEmpty(),
                    "short conversion quota publishes no standalone context");
            var shortWork =
                new NativeContext.Limits(2, 2, 1, exact.maximumBytes(), exact.inputBytes(),
                                         exact.work() - 1, exact.maximumHandleBytes());
            var unready =
                NativeContext.volume(volume, VARIANTS, SOURCE, registries, shortWork, setup);
            require(unready.report().status() == Status.WORK_LIMIT && unready.context().isEmpty(),
                    "conversion, resolution and capture spend one grant");
            try (var context =
                     NativeContext.volume(volume, VARIANTS, SOURCE, registries, exact, setup)
                         .context()
                         .orElseThrow();
                 var request = context.agent(BODY, BYTES).request().orElseThrow()) {
                choices.clear();
                a.close();
                b.close();
                configuration.close();
                var world = new World() {
                    @Override
                    public Check validate(MovementModel.Candidate candidate,
                                          MovementTrajectory trajectory) {
                        require(candidate.body() == BODY, "standalone body");
                        ++validates;
                        return new Check(MovementStatus.READY, MovementRefusal.NONE,
                                         MovementCoverage.WHOLE_MOVEMENT, WORLD);
                    }
                };
                request.in(world).planning(world).from(START).goal(GOAL);
                var opened = request.openSession(
                    new NativeSession.Revisions(new Revision(20, 1), new Revision(21, 1), REQUEST),
                    new NativeSession.Limits(WORK, BYTES, BYTES, prepared.work() + report.work()));
                require(opened.session().isPresent(),
                        "standalone Volume repair " + opened.report());
                try (var session = opened.session().orElseThrow()) {
                    var done = session.advance(1024);
                    require(done.status() == Status.READY && done.work() >= report.work() &&
                                world.validates > 0,
                            "real incremental standalone Volume route " + done);
                    var phase = session.phase(0).orElseThrow().candidate().phase();
                    require(phase.model().equals(first) && phase.duration() == 2,
                            "equal-cost native choices preserve their offer order " + phase);
                }
            }
        }
    }
    private static void consumers() {
        try (var context = context(); var profile = profile("rgn.astar")) {
            var world = new World();
            world.error = new IllegalArgumentException("original world failure");
            try (var request = request(context, profile, world)) {
                var failed = request.open(REQUEST, PLAN);
                if (failed.plan().isPresent()) {
                    try (var plan = failed.plan().orElseThrow()) {
                        var result = plan.advance(1000);
                        require(result.status() == Status.CALLBACK_FAILURE &&
                                    result.failure().orElseThrow() == world.error,
                                "original callback cause");
                    }
                } else
                    require(failed.report().status() == Status.CALLBACK_FAILURE &&
                                failed.report().failure().orElseThrow() == world.error,
                            "original opening cause");
                world.error = null;
                var setupFailure = new IllegalArgumentException("world capture failed");
                var invalidWorld = new World() {
                    @Override
                    public PoseSampler poseSampler() {
                        throw setupFailure;
                    }
                };
                try {
                    request.in(invalidWorld);
                    throw new AssertionError("Expected setup failure");
                } catch (IllegalArgumentException error) {
                    require(error == setupFailure, "original setter cause");
                }
                int before = world.validates;
                try (var plan = open(request)) {
                    finish(plan);
                }
                require(world.validates > before, "failed setter preserves previous World");
                world.nested = () -> context.share(BYTES);
                try (var plan = open(request)) {
                    var result = plan.advance(1000);
                    require(result.status() == Status.CALLBACK_FAILURE &&
                                result.failure().orElseThrow() instanceof IllegalStateException,
                            "cross-owner callback reentry");
                }
                world.nested = null;
                try (var plan = open(request)) {
                    finish(plan);
                }
                world.refusal = MovementRefusal.COLLISION;
                try (var plan = open(request)) {
                    require(plan.advance(1000).status() == Status.NO_PATH &&
                                plan.sequence().isEmpty(),
                            "physical refusal is not a route");
                }
                world.refusal = MovementRefusal.NONE;
                try (var plan = open(request)) {
                    world.revision = new Revision(7, 3);
                    require(plan.advance(1000).status() == Status.STALE,
                            "world revision invalidates pending route");
                }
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
        default -> throw new IllegalArgumentException("Unknown context category");
        }
        System.out.println("JNI context " + args[1] + ": passed");
    }
}
