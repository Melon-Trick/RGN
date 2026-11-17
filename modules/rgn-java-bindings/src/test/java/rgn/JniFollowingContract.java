// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeChoiceCallbacks;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.movement.NativeWorldBindings;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.internal.jni.navigation.context.NativeContext;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.following.NativeFollowing;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.movement.catalogue.NativeSelection;
import rgn.navigation.configuration.MovementRequest;
import rgn.internal.jni.navigation.session.NativeSession;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.motion.following.PathFollowing;
import rgn.motion.steering.SteeringProgram;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.following.OrientedFollowing.FacingTarget;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.motion.steering.SteeringRegistry.Axis;
import rgn.movement.MovementCoverage;
import rgn.movement.MovementModel;
import rgn.movement.MovementRefusal;
import rgn.movement.MovementStatus;
import rgn.movement.MovementTrajectory;
import rgn.movement.MovementWorld;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.configuration.NavigationRequest;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.internal.jni.navigation.profile.NativeProfile.RepairSelection;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.search.SearchSpace.Availability;
import rgn.navigation.search.SearchSpace.Context;
import rgn.navigation.source.MovementSource;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Real following ownership and host physics; no Java path/steering algorithm. */
public final class JniFollowingContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), FRAME = new Revision(99, 1),
                                  EXECUTION = new Revision(500, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), X = new Vec3(1, 0, 0),
                              Y = new Vec3(0, 1, 0);
    private static final NativeFollowing.Limits LIMITS =
        new NativeFollowing.Limits(WORK, BYTES, BYTES, BYTES);
    private static final Steering.CompositionSettings COMPOSITION =
        new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty());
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
    private static NativeRegistry registry() {
        return NativeRegistry
            .create(new NativeRegistry.Setup(16, 4096, BYTES, BYTES, BYTES, WORK, BYTES))
            .registry()
            .orElseThrow();
    }
    private static NavigationSections.SteeringSettings settings() {
        return new NavigationSections.SteeringSettings(
            new Steering.Settings(1, 100, 0, 2, OptionalDouble.empty(),
                                  new Steering.PredictionSettings(2, OptionalDouble.of(10)),
                                  new Steering.RangeSettings(1, 2, 4, 1), OptionalDouble.of(1),
                                  new Steering.FacingSettings(1, 4, 100)),
            16, BYTES, COMPOSITION, Optional.empty());
    }
    static NativeProfile profile(String strategy, boolean oriented,
                                 Optional<NativeChoice> program) {
        return profile(strategy, oriented, program, Optional.empty());
    }
    static NativeProfile profile(String strategy, boolean oriented, Optional<NativeChoice> program,
                                 Optional<NavigationSections.Avoidance> avoidance) {
        return profile(strategy, oriented, program, avoidance, Optional.empty());
    }
    static NativeProfile profile(String strategy, boolean oriented, Optional<NativeChoice> program,
                                 Optional<NavigationSections.Avoidance> avoidance,
                                 Optional<NativeSelection> movements) {
        return profile(strategy, oriented, program, avoidance, movements, Optional.empty());
    }
    static NativeProfile profile(String strategy, boolean oriented, Optional<NativeChoice> program,
                                 Optional<NavigationSections.Avoidance> avoidance,
                                 Optional<NativeSelection> movements, Optional<Revision> frame) {
        var axes = new NavigationSections.Axes(
            Optional.empty(), Optional.empty(), "rgn.face-target", FacingTarget.INDEPENDENT,
            Optional.empty(), Optional.empty(), Optional.empty(), frame);
        var following = new NavigationSections.Following(
            Optional.of(strategy), List.of(1., 0.), 0, 100, 8, 8, 8, 8, 4096, BYTES, BYTES, 0,
            oriented ? Optional.of(axes) : Optional.empty(), avoidance, program.isPresent());
        var common = new NativeProfile.Settings(
            "rgn.astar", new NavigationRequest.Search(64, 128, BYTES),
            new NavigationSections.Checks(BYTES, 1e-6, 1e-6),
            new NavigationSections.Sequence(16, BYTES, BYTES),
            new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.empty()), BYTES,
            Optional.empty(), Optional.of(settings()), Optional.empty(), Optional.of(following),
            Optional.empty(), program, NativeProfile.Domains.GROUND_AND_VOLUME);
        var policy = new NativeProfile.Policy(true, true, true, true, true, true, true, true, true,
                                              true, true, true);
        var input = new NativeProfile.Input(
            common, NativeProfile.Overrides.none(),
            new ProfileComposition.Revisions(new Revision(10, 1), new Revision(11, 1),
                                             new Revision(12, 1)),
            movements, movements.map(v -> new MovementRequest.Policy(true, true, true)), policy,
            Optional.of(policy),
            Optional.of(new RepairSelection("rgn.lpastar", BYTES, 64, new Revision(14, 1))),
            Optional.empty());
        var result = NativeProfile.create(
            input, new NativeProfile.SetupLimits(
                       WORK, BYTES, new NativeProfile.ConversionLimits(BYTES, 4096, 16, 16),
                       new ProfileComposition.CaptureLimits(4096, 16, 16, 16, 16, BYTES),
                       new ProfileComposition.StagingLimits(4096, 16, BYTES, 16),
                       new NativeProfile.ResolutionLimits(4096, 16, 4096, 16, BYTES, 16, BYTES)));
        require(result.report().status() == Status.READY, "following profile " + result);
        return result.profile().orElseThrow();
    }
    /** Axis-aligned cuboid in a static corridor. Rotation is explicitly unsupported.
     * Bounds cover the continuous translation; padding checks the entire body. */
    static final class World
        implements NativeWorldBindings.Provider, NativeWorldBindings.SteeringHost {
        Revision frame = FRAME;
        int observations, resolves, checks, definitions;
        boolean following = true, blocked, overdraw, stale;
        RuntimeException error;
        Runnable nested;
        QueryContext borrowed;
        MovementTrajectory trajectory;
        MemorySegment memory;
        @Override
        public Metadata metadata() {
            return new Metadata(WORLD, ZERO);
        }
        @Override
        public NativeWorldBindings.Definition capabilities() {
            definitions++;
            return new NativeWorldBindings.Definition(this, following ? this::observe : null, null,
                                                      null);
        }
        @Override
        public Revision frame() {
            return frame;
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory path) {
            require(candidate.body() == BODY, "body geometry selected by actual ID");
            var bounds = path.bounds(0, path.duration()).value().orElseThrow();
            require(bounds.minimum().y() == 0 && bounds.maximum().y() == 0,
                    "fixture continuous horizontal envelope");
            boolean collision =
                blocked && bounds.maximum().x() + .25 >= 1.5 && bounds.minimum().x() - .25 <= 1.5;
            return new Check(collision ? MovementStatus.REFUSED : MovementStatus.READY,
                             collision ? MovementRefusal.COLLISION : MovementRefusal.NONE,
                             MovementCoverage.WHOLE_MOVEMENT, WORLD);
        }
        private NativeWorldBindings.Observed observe(Observation observed, QueryContext context) {
            observations++;
            borrowed = context;
            context.consume(2);
            memory = context.allocate(32, 8);
            if (nested != null)
                nested.run();
            if (error != null)
                throw error;
            if (overdraw) {
                context.consume(context.remainingWork() + 1);
                return null;
            }
            var epoch = new Steering.Epoch(frame, observed.time());
            var snapshot = new NativeWorldBindings.Snapshot(
                observed.body(), observed.source(), observed.version() + (stale ? 1 : 0),
                new Steering.FacingObservation(X, ZERO, epoch, Y),
                new Steering.Target(new Vec3(10, 0, 0), null),
                Optional.of(new Steering.Displacement(ZERO, 1, epoch)),
                Optional.of(new Steering.Target(new Vec3(10, 0, 0), null)));
            return new NativeWorldBindings.Observed(MovementStatus.READY, Optional.of(snapshot));
        }
        @Override
        public NativeWorldBindings.Endpoint resolve(NativeWorldBindings.Locomotion input,
                                                    QueryContext context) {
            resolves++;
            borrowed = context;
            context.consume(2);
            require(input.settings().settings().maximumSpeed() == 1 && input.facing().isPresent() &&
                        input.angularVelocity().orElseThrow().equals(ZERO),
                    "native facing/settings; no invented rotating sweep");
            return new NativeWorldBindings.Endpoint(MovementStatus.READY, MovementRefusal.NONE,
                                                    input.guide());
        }
        @Override
        public Check validate(NativeWorldBindings.Locomotion input,
                              MovementModel.Candidate candidate, MovementTrajectory path) {
            checks++;
            trajectory = path;
            require(input.facing().orElseThrow().forward().equals(X),
                    "fixed orientation physical contract");
            return validate(candidate, path);
        }
    }
    private static final class Source implements NativeFollowing.Source {
        int calls;
        long lastBranch = -1;
        boolean stale, overdraw;
        RuntimeException error;
        QueryContext context;
        MemorySegment memory;
        Revision frame = FRAME;
        @Override
        public Revision frame() {
            return frame;
        }
        @Override
        public NativeFollowing.Response acquire(NativeFollowing.Query query, QueryContext input) {
            calls++;
            lastBranch = query.branch();
            context = input;
            input.consume(2);
            memory = input.allocate(32, 8);
            if (error != null)
                throw error;
            if (overdraw)
                input.consume(input.remainingWork() + 1);
            require(query.branch() == 0 &&
                        query.recipe().linear().orElseThrow().equals("rgn.seek") &&
                        query.settings().settings().maximumSpeed() == 1,
                    "only selected native recipe with full settings");
            var composition = new Steering.ExtendedComposition(
                new Steering.Composition(new Steering.Target(query.guide(), null), null, null, null,
                                         null),
                null, null, null, OptionalDouble.empty(), null, null, null, null, COMPOSITION);
            return new NativeFollowing.Response(
                NativeRegistry.Detail.READY, Optional.of(composition), query.observed().body(),
                query.observed().source(), query.observed().version() + (stale ? 1 : 0),
                query.epoch());
        }
    }
    /** Three phases leave a second editable junction AFTER the first applied phase. */
    static final class Host extends JniMovementSourceContract.Host {
        private static final long[] IDS = {0, Long.MIN_VALUE + 15, 42, -1};
        private int index(long id) {
            for (int i = 0; i < IDS.length; i++)
                if (IDS[i] == id)
                    return i;
            return -1;
        }
        @Override
        public Node state(long id, Context context) {
            context.consume(1);
            int i = index(id);
            return new Node(Availability.READY,
                            i < 0 ? Optional.empty()
                                  : Optional.of(JniMovementSourceContract.state(i)));
        }
        @Override
        Transition transition(long from) {
            int i = index(from);
            return new Transition(from, IDS[i + 1], i + 1, 1,
                                  new MovementModel.Request(JniMovementSourceContract.state(i),
                                                            JniMovementSourceContract.state(i + 1),
                                                            BODY, 1));
        }
        @Override
        public Availability expand(long id, Sink sink, Context context) {
            context.consume(1);
            int i = index(id);
            if (i >= 0 && i < IDS.length - 1)
                sink.offer(transition(id));
            return Availability.READY;
        }
        @Override
        public Lookup describe(long action, Context context) {
            context.consume(1);
            return new Lookup(Availability.READY,
                              action >= 1 && action <= 3
                                  ? Optional.of(transition(IDS[(int)action - 1]))
                                  : Optional.empty());
        }
        @Override
        public Presence presence(long id, Context context) {
            context.consume(1);
            return new Presence(Availability.READY, index(id) >= 0);
        }
        @Override
        public Availability incoming(long id, Sink sink, Context context) {
            context.consume(1);
            int i = index(id);
            if (i > 0)
                sink.offer(transition(IDS[i - 1]));
            return Availability.READY;
        }
    }
    private static final class Fixture implements AutoCloseable {
        final NativeContext context = JniMovementSourceContract.context(new Host());
        final NativeProfile profile;
        final NativeAgentRequest request;
        final NativeSession session;
        final World world;
        final MovementWorld live;
        final Revision guide;
        NativePlan plan;
        Fixture(String strategy, boolean oriented, MovementWorld live,
                Optional<NativeChoice> program) {
            this.live = live;
            world = live instanceof World value ? value : null;
            profile = profile(strategy, oriented, program);
            request = context.agent(BODY, BYTES)
                          .request()
                          .orElseThrow()
                          .usingProfile(profile)
                          .in(live)
                          .planning(new JniSessionContract.World())
                          .from(JniMovementSourceContract.state(0))
                          .goal(JniMovementSourceContract.state(3));
            var result = request.openSession(new NativeSession.Revisions(new Revision(22, 1),
                                                                         new Revision(900, 1),
                                                                         new Revision(17, 1)),
                                             new NativeSession.Limits(WORK, BYTES, BYTES));
            session = result.session().orElseThrow();
            JniExecutionContract.ready(session);
            guide = session.sequence().orElseThrow().revision();
        }
        Fixture(boolean oriented, MovementWorld live) {
            this("rgn.seek", oriented, live, Optional.empty());
        }
        NativeFollowing.Input input(Optional<NativeFollowing.Source> source) {
            return new NativeFollowing.Input(guide, new Revision(700, 1), new Revision(701, 1),
                                             List.of(0L), List.of(), source);
        }
        NativeFollowing.Result follow(NativeRegistry registry,
                                      Optional<NativeFollowing.Source> source,
                                      NativeFollowing.Limits limits) {
            return session.follow(registry, EXECUTION, input(source), limits);
        }
        NativeFollowing.Result follow(NativeRegistry registry) {
            return follow(registry, Optional.empty(), LIMITS);
        }
        NativeExecution.Owner owner(boolean repair) {
            if (repair)
                return session;
            if (plan == null) {
                // Static requests have one current world. The session's distinct
                // planning snapshot is an incremental-only capability.
                try (var staticRequest = context.agent(BODY, BYTES)
                                             .request()
                                             .orElseThrow()
                                             .usingProfile(profile)
                                             .in(live)
                                             .from(JniMovementSourceContract.state(0))
                                             .goal(JniMovementSourceContract.state(3))) {
                    var built = staticRequest.open(new Revision(17, 1),
                                                   new NativePlan.Limits(WORK, BYTES, BYTES));
                    require(built.plan().isPresent(), "static follow opening " + built.report());
                    plan = built.plan().orElseThrow();
                }
                var report = plan.report();
                for (int slice = 0; report.status() == Status.PLANNING && slice < 32; slice++)
                    report = plan.advance(1024);
                require(report.status() == Status.READY, "real static follow plan " + report);
            }
            return plan;
        }
        PathFollowing.Guide publicGuide(boolean repair) {
            owner(repair);
            return (repair ? session.followingGuide() : plan.followingGuide()).orElseThrow();
        }
        NativeFollowing.Result publicFollow(boolean repair, PathFollowing.Guide current,
                                            Optional<PathFollowing.ProgramSource> source,
                                            NativeFollowing.Limits limits) {
            owner(repair);
            var permissions = new PathFollowing.Permissions(current, new Revision(700, 1),
                                                            List.of(0L), List.of());
            var input = new NativeFollowing.Input(permissions, new Revision(701, 1), source);
            return repair
                ? session.follow(EXECUTION, input, limits)
                : plan.follow(EXECUTION, input,
                              new NativeFollowing.PreparationLimits(limits.work(),
                                                                    limits.maximumInputBytes(),
                                                                    limits.maximumSourceBytes()));
        }
        @Override
        public void close() {
            if (plan != null)
                plan.close();
            session.close();
            request.close();
            profile.close();
            context.close();
        }
    }
    private static void admitted(NativeFollowing.Result value) {
        require(value.admission().status() == Status.READY && value.admission().committed() &&
                    value.admission().failure().isEmpty() &&
                    value.following().orElseThrow().detail() == MovementStatus.READY,
                "native following admission " + value);
    }
    private static ExecutionDriver driver() {
        var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
        driver.acceptRetarget = true;
        return driver;
    }
    private static void journey(Fixture fixture) { journey(fixture.session); }
    private static void journey(NativeExecution.Owner owner) {
        var driver = driver();
        JniExecutionContract.begin(owner, driver);
        var result = JniExecutionContract.finish(owner, driver);
        require(result.phase() == Phase.COMPLETED && driver.current.state().position().x() == 3 &&
                    driver.effects > 0,
                "receipt-backed arrival");
    }
    private static final class PublicSource implements PathFollowing.ProgramCallbacks {
        int calls;
        boolean inspect = true, overdraw, ignoreRecipeFailure, stale;
        int snapshotFailures;
        Runnable nested;
        RuntimeException error;
        SteeringProgram.Acquisition retained;
        long snapshotWork;
        @Override
        public Revision frame() {
            return FRAME;
        }
        @Override
        public PathFollowing.ProgramObservation acquire(PathFollowing.ProgramQuery query,
                                                        SteeringProgram.Acquisition input) {
            calls++;
            retained = input;
            require(input.branch() == 0, "only the selected public branch");
            if (nested != null)
                nested.run();
            if (error != null)
                throw error;
            if (inspect) {
                long before = input.remainingWork();
                try {
                    var axes = input.recipe();
                    snapshotWork = before - input.remainingWork();
                    require(axes.linear().orElseThrow().equals("rgn.seek") &&
                                input.recipe() == axes &&
                                before - input.remainingWork() == snapshotWork && snapshotWork == 8,
                            "selected axes copied once, with exact UTF-8 work");
                } catch (NativeChoiceCallbacks.RecipeRefusal error) {
                    snapshotFailures++;
                    if (!ignoreRecipeFailure)
                        throw error;
                }
            }
            if (overdraw) {
                require(!input.consume(input.remainingWork() + 1), "overdraw refused");
                return null;
            }
            var composition = new Steering.ExtendedComposition(
                new Steering.Composition(new Steering.Target(query.guidePoint(), null), null, null,
                                         null, null),
                null, null, null, OptionalDouble.empty(), null, null, null, null, COMPOSITION);
            return new PathFollowing.ProgramObservation(
                SteeringProgram.Observation.ready(composition), query.observed().body(),
                query.observed().source(), query.observed().version() + (stale ? 1 : 0),
                query.epoch());
        }
    }
    private record PublicProbe(MovementStatus status, int callbacks, int snapshotFailures) {}
    private static PublicProbe probePublicSource(long bytes, boolean inspect, boolean ignore,
                                                 boolean repair) {
        try (var program = program();
             var fixture =
                 new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
            var owner = fixture.owner(repair);
            var source = new PublicSource();
            source.inspect = inspect;
            source.ignoreRecipeFailure = ignore;
            admitted(fixture.publicFollow(
                repair, fixture.publicGuide(repair),
                Optional.of(new PathFollowing.ProgramSource(source, bytes)), LIMITS));
            var driver = driver();
            var result = owner.propose(driver.current, .25);
            var status = result.execution().orElseThrow().policy().orElseThrow().detail();
            if (result.command().isPresent()) {
                owner.acknowledge(
                    JniExecutionContract.apply(owner, driver, result.command().orElseThrow()));
                JniExecutionContract.stop(owner, driver);
            }
            require(result.failure().isEmpty(), "a quota refusal is not a callback exception");
            return new PublicProbe(status, source.calls, source.snapshotFailures);
        }
    }
    private static NativeExecution.Result nextPolicyRefusal(Fixture fixture,
                                                            ExecutionDriver driver) {
        return nextPolicyRefusal(fixture.session, driver);
    }
    private static NativeExecution.Result nextPolicyRefusal(NativeExecution.Owner owner,
                                                            ExecutionDriver driver) {
        // A prepared phase stays valid until its next policy boundary. Move the
        // host with actual accepted commands; never manufacture a later receipt.
        for (int step = 0; step < 16; step++) {
            var result = owner.propose(driver.current, .25);
            if (result.failure().isPresent() || result.command().isEmpty() ||
                result.command().orElseThrow().kind() == CommandKind.INTERRUPT)
                return result;
            var observed = JniExecutionContract.snapshot(owner.acknowledge(
                JniExecutionContract.apply(owner, driver, result.command().orElseThrow())));
            require(observed.phase() != Phase.COMPLETED, "expected refusal before arrival");
        }
        throw new AssertionError("Fixture did not reach a policy refusal");
    }
    private static void composition() {
        for (boolean repair : List.of(false, true)) {
            try (var fixture = new Fixture(false, new JniSessionContract.World())) {
                var owner = fixture.owner(repair);
                var guide = fixture.publicGuide(repair);
                var sequence = repair ? fixture.session.sequence().orElseThrow()
                                      : fixture.plan.sequence().orElseThrow();
                require(guide.revision().equals(sequence.revision()) &&
                            guide.phaseCount() == sequence.phases() &&
                            (repair ? guide.episode() == fixture.session.report()
                                                             .snapshot()
                                                             .orElseThrow()
                                                             .search()
                                                             .episode()
                                    : guide.episode() == 0),
                        "authentic guide metadata");
                admitted(fixture.publicFollow(repair, guide, Optional.empty(), LIMITS));
                require((repair ? fixture.session.followingGuide() : fixture.plan.followingGuide())
                            .isEmpty(),
                        "guide absent after actual transfer");
                fixture.request.close();
                fixture.profile.close();
                fixture.context.close();
                journey(owner);
            }
        }
        try (var registry = registry();
             var fixture = new Fixture(false, new JniSessionContract.World())) {
            var result = fixture.follow(registry);
            admitted(result);
            var report = result.following().orElseThrow();
            require(report.input().equals(fixture.guide) &&
                        report.policy().equals(new Revision(701, 1)) &&
                        report.permissions().equals(new Revision(700, 1)) && report.work() > 0 &&
                        report.residentBytes() > 0 && report.peakBytes() >= report.residentBytes(),
                    "exact native report");
            var busy = fixture.session.follow(registry, new Revision(501, 1),
                                              fixture.input(Optional.empty()), LIMITS);
            require(!busy.admission().committed() &&
                        busy.admission().status() == Status.AUTHORITY_UNRESOLVED,
                    "cannot replace admitted authority");
            journey(fixture);
        }
        var world = new World();
        try (var registry = registry(); var fixture = new Fixture(true, world)) {
            admitted(fixture.follow(registry));
            journey(fixture);
            require(world.definitions == 1 && world.observations > 0 && world.resolves > 0 &&
                        world.checks > 0,
                    "actual explicit world interfaces used");
        }
    }
    private static void contracts() {
        for (boolean repair : List.of(false, true)) {
            try (var program = program();
                 var fixture =
                     new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
                var owner = fixture.owner(repair);
                var source = new PublicSource();
                source.stale = true;
                admitted(fixture.publicFollow(
                    repair, fixture.publicGuide(repair),
                    Optional.of(new PathFollowing.ProgramSource(source, BYTES)), LIMITS));
                var result = owner.propose(driver().current, .25);
                require(result.command().isEmpty() && result.failure().isEmpty() &&
                            result.execution().orElseThrow().policy().orElseThrow().detail() ==
                                MovementStatus.STALE,
                        "public observation version must match the real body before any effect");
            }
        }
        for (boolean repair : List.of(false, true)) {
            try (var fixture = new Fixture(false, new JniSessionContract.World())) {
                var guide = fixture.publicGuide(repair);
                for (var stale :
                     List.of(new PathFollowing.Guide(guide.revision(), guide.phaseCount(),
                                                     guide.episode() + 1),
                             new PathFollowing.Guide(guide.revision(), guide.phaseCount() + 1,
                                                     guide.episode()),
                             new PathFollowing.Guide(new Revision(guide.revision().identity(),
                                                                  guide.revision().revision() + 1),
                                                     guide.phaseCount(), guide.episode()))) {
                    var result = fixture.publicFollow(repair, stale, Optional.empty(), LIMITS);
                    require(!result.admission().committed() &&
                                result.admission().status() == Status.STALE &&
                                fixture.publicGuide(repair).equals(guide),
                            "public guide revision/episode/count cannot be forged: " + result);
                }
                admitted(fixture.publicFollow(repair, guide, Optional.empty(), LIMITS));
                journey(fixture.owner(repair));
            }
        }
        for (MovementWorld world : List.of(new JniSessionContract.World(), steeringOnly()))
            try (var registry = registry(); var fixture = new Fixture(true, world)) {
                var result = fixture.follow(registry);
                require(!result.admission().committed() &&
                            result.following().orElseThrow().detail() == MovementStatus.UNSUPPORTED,
                        "missing following capability genuinely refused " + result);
            }
        try (var registry = registry();
             var fixture = new Fixture(false, new JniSessionContract.World())) {
            var input = fixture.input(Optional.empty());
            var wrong = new NativeFollowing.Input(new Revision(1, 1), input.permissions(),
                                                  input.policy(), input.modelPhases(),
                                                  input.fixedJunctions(), input.source());
            require(
                !fixture.session.follow(registry, EXECUTION, wrong, LIMITS).admission().committed(),
                "permission bound to exact sequence");
            admitted(fixture.follow(registry));
            journey(fixture);
        }
        for (int mode = 0; mode < 3; mode++) {
            var world = new World();
            try (var registry = registry(); var fixture = new Fixture(true, world)) {
                admitted(fixture.follow(registry));
                var driver = driver();
                JniExecutionContract.begin(fixture.session, driver);
                var original = new IllegalArgumentException("first host observation failure");
                if (mode == 0)
                    world.stale = true;
                else if (mode == 1)
                    world.error = original;
                else
                    world.blocked = true;
                var result = nextPolicyRefusal(fixture, driver);
                require(result.command().map(c -> c.kind() == CommandKind.INTERRUPT).orElse(true),
                        "unsafe preference is not an advance " + result);
                if (mode == 1)
                    require(result.failure().orElseThrow() == original, "original callback cause");
                require(result.execution().orElseThrow().policy().orElseThrow().detail() ==
                            (mode == 2 ? MovementStatus.REFUSED : MovementStatus.STALE),
                        "exact physical/policy refusal " + result);
                world.error = null;
                world.stale = false;
                world.blocked = false;
                JniExecutionContract.stop(fixture.session, driver);
            }
        }
        for (int mode = 0; mode < 3; mode++)
            try (var program = program(); var registry = registry();
                 var fixture =
                     new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
                var source = new Source();
                admitted(fixture.follow(registry, Optional.of(source), LIMITS));
                var driver = driver();
                JniExecutionContract.begin(fixture.session, driver);
                var original = new IllegalStateException("selected source error");
                if (mode == 0)
                    source.error = original;
                else if (mode == 1)
                    source.stale = true;
                else
                    source.frame = new Revision(99, 2);
                var result = nextPolicyRefusal(fixture, driver);
                require(result.execution().orElseThrow().policy().orElseThrow().detail() ==
                            MovementStatus.STALE,
                        "source/epoch/metadata refusal " + result);
                if (mode == 0)
                    require(result.failure().orElseThrow() == original, "original source cause");
                source.error = null;
                source.stale = false;
                source.frame = FRAME;
                JniExecutionContract.stop(fixture.session, driver);
            }
    }
    private static World steeringOnly() {
        var world = new World();
        world.following = false;
        return world;
    }
    private static void ownership() {
        for (boolean repair : List.of(false, true)) {
            try (var program = program();
                 var fixture =
                     new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
                var owner = fixture.owner(repair);
                var source = new PublicSource();
                source.nested = () -> expect(IllegalStateException.class, owner::close);
                admitted(fixture.publicFollow(
                    repair, fixture.publicGuide(repair),
                    Optional.of(new PathFollowing.ProgramSource(source, BYTES)), LIMITS));
                program.close();
                fixture.request.close();
                fixture.profile.close();
                fixture.context.close();
                journey(owner);
                expect(IllegalStateException.class, () -> source.retained.recipe());
                var error = new AtomicReference<Throwable>();
                var thread = Thread.ofVirtual().start(() -> {
                    try {
                        source.retained.branch();
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                });
                try {
                    thread.join();
                } catch (InterruptedException failure) {
                    throw new AssertionError(failure);
                }
                require(error.get() instanceof WrongThreadException,
                        "acquisition thread preserved");
            }
            try (var program = program();
                 var fixture =
                     new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
                var owner = fixture.owner(repair);
                var source = new PublicSource();
                admitted(fixture.publicFollow(
                    repair, fixture.publicGuide(repair),
                    Optional.of(new PathFollowing.ProgramSource(source, BYTES)), LIMITS));
                var driver = driver();
                JniExecutionContract.begin(owner, driver);
                var cause = new IllegalStateException("public following source failure");
                source.error = cause;
                var failed = nextPolicyRefusal(owner, driver);
                require(failed.failure().orElseThrow() == cause, "original public source cause");
                source.error = null;
                JniExecutionContract.stop(owner, driver);
            }
        }
        var world = new World();
        try (var registry = registry(); var fixture = new Fixture(true, world)) {
            world.nested = () -> expect(IllegalStateException.class, fixture.session::close);
            admitted(fixture.follow(registry));
            fixture.request.close();
            fixture.context.close();
            fixture.profile.close();
            registry.close();
            journey(fixture);
            expect(IllegalStateException.class, () -> world.borrowed.consume(1));
            expect(IllegalStateException.class, () -> world.trajectory.bounds(0, 1));
            require(!world.memory.scope().isAlive(), "world scratch expired");
        }
        var error = new AtomicReference<Throwable>();
        var thread = Thread.ofVirtual().start(() -> {
            try {
                try (var registry = registry();
                     var fixture = new Fixture(false, new JniSessionContract.World())) {
                    admitted(fixture.follow(registry));
                    journey(fixture);
                }
            } catch (Throwable failure) {
                error.set(failure);
            }
        });
        try {
            thread.join();
        } catch (InterruptedException failure) {
            throw new AssertionError(failure);
        }
        require(error.get() == null, "virtual-thread owner " + error.get());
    }
    private static void resources() {
        for (boolean repair : List.of(false, true)) {
            // Derive this ABI's actual fixed source boundary, without duplicating
            // native layout sizes in Java. Fresh owners/grants are explicit tests.
            long refusedBytes = 0, acceptedBytes = BYTES;
            require(probePublicSource(acceptedBytes, false, false, repair).status() ==
                        MovementStatus.READY,
                    "public source upper bound");
            while (refusedBytes + 1 < acceptedBytes) {
                long middle = refusedBytes + (acceptedBytes - refusedBytes) / 2;
                var probe = probePublicSource(middle, false, false, repair);
                if (probe.status() == MovementStatus.READY)
                    acceptedBytes = middle;
                else {
                    require(probe.status() == MovementStatus.MEMORY_LIMIT,
                            "exact source cap refusal");
                    refusedBytes = middle;
                }
            }
            var exact = probePublicSource(acceptedBytes, false, false, repair);
            var shortCap = probePublicSource(acceptedBytes - 1, false, false, repair);
            var ignored = probePublicSource(acceptedBytes, true, true, repair);
            require(exact.status() == MovementStatus.READY && exact.callbacks() == 1 &&
                        shortCap.status() == MovementStatus.MEMORY_LIMIT &&
                        shortCap.callbacks() == 0 &&
                        ignored.status() == MovementStatus.MEMORY_LIMIT &&
                        ignored.callbacks() == 1 && ignored.snapshotFailures() == 1,
                    "recipe is lazy and caught inspection refusal remains latched: " + ignored);
            for (boolean overdraw : List.of(false, true)) {
                try (var program = program();
                     var fixture = new Fixture("", false, new JniSessionContract.World(),
                                               Optional.of(program))) {
                    var owner = fixture.owner(repair);
                    var source = new PublicSource();
                    source.inspect = false;
                    source.overdraw = overdraw;
                    admitted(fixture.publicFollow(
                        repair, fixture.publicGuide(repair),
                        Optional.of(new PathFollowing.ProgramSource(source, overdraw ? BYTES : 0)),
                        LIMITS));
                    var result = owner.propose(driver().current, .25);
                    require(result.command().isEmpty() && result.failure().isEmpty() &&
                                result.execution().orElseThrow().policy().orElseThrow().detail() ==
                                    (overdraw ? MovementStatus.WORK_LIMIT
                                              : MovementStatus.MEMORY_LIMIT) &&
                                source.calls == (overdraw ? 1 : 0),
                            "public source cap/ignored overdraw before effect: " + result);
                }
            }
        }
        for (var limits : List.of(new NativeFollowing.Limits(0, BYTES, BYTES, BYTES),
                                  new NativeFollowing.Limits(WORK, 0, BYTES, BYTES),
                                  new NativeFollowing.Limits(WORK, BYTES, 0, BYTES)))
            try (var registry = registry();
                 var fixture = new Fixture(false, new JniSessionContract.World())) {
                var result = fixture.follow(registry, Optional.empty(), limits);
                require(!result.admission().committed() &&
                            (result.admission().status() == Status.WORK_LIMIT ||
                             result.admission().status() == Status.MEMORY_LIMIT),
                        "exact input/work/control refusal " + result);
                admitted(fixture.follow(registry));
                journey(fixture);
            }
        var world = new World();
        try (var registry = registry(); var fixture = new Fixture(true, world)) {
            admitted(fixture.follow(registry));
            var driver = driver();
            JniExecutionContract.begin(fixture.session, driver);
            world.overdraw = true;
            var result = nextPolicyRefusal(fixture, driver);
            require(result.command().map(c -> c.kind() == CommandKind.INTERRUPT).orElse(true),
                    "ignored overdraw is not success " + result);
            require(result.execution().orElseThrow().policy().orElseThrow().detail() ==
                            MovementStatus.WORK_LIMIT &&
                        result.failure().isEmpty(),
                    "exact ignored observation overdraw refusal: " + result);
            world.overdraw = false;
            JniExecutionContract.stop(fixture.session, driver);
        }
        try (var program = program(); var registry = registry();
             var fixture =
                 new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
            var source = new Source();
            admitted(fixture.follow(registry, Optional.of(source),
                                    new NativeFollowing.Limits(WORK, BYTES, BYTES, 0)));
            var result = fixture.session.propose(driver().current, .25);
            var state = result.execution().orElseThrow();
            require(result.command().isEmpty() && source.calls == 0 &&
                        state.authority() == Authority.FREE &&
                        state.policy().orElseThrow().detail() == MovementStatus.MEMORY_LIMIT &&
                        result.failure().isEmpty(),
                    "source cap refused before callback/effect " + result);
        }
        try (var program = program(); var registry = registry();
             var fixture =
                 new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
            var source = new Source();
            admitted(fixture.follow(registry, Optional.of(source), LIMITS));
            var driver = driver();
            JniExecutionContract.begin(fixture.session, driver);
            source.overdraw = true;
            var result = nextPolicyRefusal(fixture, driver);
            require(result.execution().orElseThrow().policy().orElseThrow().detail() ==
                            MovementStatus.WORK_LIMIT &&
                        result.failure().isEmpty(),
                    "source ignored overdraw preserves native grant " + result);
            source.overdraw = false;
            JniExecutionContract.stop(fixture.session, driver);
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
    static NativeChoice program() {
        try (var active = recipe("rgn.seek"); var fallback = recipe("rgn.stop")) {
            return NativeChoice
                .program(
                    List.of(new NativeChoice.Branch(
                        SteeringGuard.test(new Steering.Condition(Steering.SupportCondition.ABSENT,
                                                                  OptionalDouble.empty())),
                        active)),
                    fallback,
                    new NativeChoice.ProgramLimits(8, 16, 8, BYTES, 8, BYTES, BYTES, WORK, BYTES))
                .choice()
                .orElseThrow();
        }
    }
    private static void consumers() {
        for (boolean repair : List.of(false, true)) {
            for (boolean inspect : List.of(false, true)) {
                try (var program = program();
                     var fixture = new Fixture("", false, new JniSessionContract.World(),
                                               Optional.of(program))) {
                    var source = new PublicSource();
                    source.inspect = inspect;
                    admitted(fixture.publicFollow(
                        repair, fixture.publicGuide(repair),
                        Optional.of(new PathFollowing.ProgramSource(source, BYTES)), LIMITS));
                    program.close();
                    journey(fixture.owner(repair));
                    require(source.calls > 0 && source.snapshotWork == (inspect ? 8 : 0),
                            "real public source, with optional once-only recipe inspection");
                }
            }
        }
        int[] calls = {0};
        try (var registry = registry();
             var fixture = new Fixture("host.follow", false, new JniSessionContract.World(),
                                       Optional.empty())) {
            require(registry.add("host.follow", Axis.LINEAR, (input, settings, context) -> {
                                calls[0]++;
                                context.consume(2);
                                return SteeringAlgorithm.Result.velocity(X);
                            }, null).status() == Status.READY, "custom native registry setup");
            admitted(fixture.follow(registry));
            registry.close();
            journey(fixture);
            require(calls[0] > 0, "admitted policy pins custom registry owner");
        }
        try (var active = recipe("rgn.seek"); var fallback = recipe("rgn.stop");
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
             var registry = registry();
             var fixture =
                 new Fixture("", false, new JniSessionContract.World(), Optional.of(program))) {
            var source = new Source();
            active.close();
            fallback.close();
            program.close();
            admitted(fixture.follow(registry, Optional.of(source), LIMITS));
            journey(fixture);
            require(source.calls > 0 && source.lastBranch == 0,
                    "selected source bound by native recipe");
            expect(IllegalStateException.class, () -> source.context.consume(1));
            require(!source.memory.scope().isAlive(), "program source scratch expired");
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NativeLibrary.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "composition" -> composition();
        case "contracts" -> contracts();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "consumers" -> consumers();
        default -> throw new IllegalArgumentException(category);
        }
        System.out.println("JNI following " + category + " passed");
    }
}
