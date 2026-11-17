// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Path;
import java.util.AbstractList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.steering.NativeChoice;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.movement.NativeModel;
import rgn.internal.jni.movement.NativeModelView;
import rgn.internal.jni.movement.NativeWorldBindings;
import rgn.internal.jni.navigation.execution.NativeExecution;
import rgn.internal.jni.navigation.profile.NativeProfile;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringRecipe.Axes;
import rgn.motion.steering.SteeringRegistry.Axis;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.Contact;
import rgn.movement.HostMovementModel;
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
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.profile.ProfileComposition;
import rgn.support.QueryContext;
import rgn.support.Revision;
import rgn.support.Status;

/** Real native phase owners and host effects. Fixture physics is a fixed cuboid,
 * constant orientation and constant-acceleration cubic, or a passive straight line. */
public final class JniSteeringExecutionContract {
    private static final long BYTES = 1 << 20, WORK = 1000000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), FRAME = new Revision(99, 1),
                                  MODEL = new Revision(13, 1), EXECUTION = new Revision(500, 1),
                                  PERMIT = new Revision(800, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0), X = new Vec3(1, 0, 0),
                              Y = new Vec3(0, 1, 0);
    private static final Steering.CompositionSettings COMPOSITION =
        new Steering.CompositionSettings(OptionalDouble.of(1), OptionalDouble.empty());
    private static final NativeInputs.Limits INPUTS =
        new NativeInputs.Limits(16, 4096, BYTES, BYTES);
    private static final NativeSteeringExecution.Limits LIMITS =
        new NativeSteeringExecution.Limits(WORK, BYTES, BYTES);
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
    private static Vec3 add(Vec3 a, Vec3 b) {
        return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
    }
    private static Vec3 scale(Vec3 a, double k) {
        return new Vec3(a.x() * k, a.y() * k, a.z() * k);
    }
    private static double norm(Vec3 a) { return Math.hypot(Math.hypot(a.x(), a.y()), a.z()); }
    private static State state(Vec3 position, Vec3 velocity) {
        return new State(position, velocity, OptionalLong.empty(), 42);
    }
    static ExecutionDriver driver(boolean passive) {
        return new ExecutionDriver(BODY, WORLD, state(ZERO, passive ? X : ZERO));
    }
    static NativeRegistry registry() {
        return NativeRegistry
            .create(new NativeRegistry.Setup(16, 4096, BYTES, BYTES, BYTES, WORK, BYTES))
            .registry()
            .orElseThrow();
    }
    static NativeModel model() {
        return (NativeModel)NativeModel
            .declared(MODEL, JniModelOwnersContract.description(false), null,
                      new NativeModel.CreationLimits(BYTES, BYTES, BYTES, WORK))
            .model()
            .orElseThrow();
    }
    static NavigationSections.SteeringSettings steeringSettings() {
        return new NavigationSections.SteeringSettings(
            new Steering.Settings(1, 100, 0, 2, OptionalDouble.empty(),
                                  new Steering.PredictionSettings(2, OptionalDouble.of(10)),
                                  new Steering.RangeSettings(1, 2, 4, 1), OptionalDouble.of(1),
                                  new Steering.FacingSettings(1, 4, 100)),
            16, BYTES, COMPOSITION, Optional.empty());
    }
    private static NativeProfile profile(Optional<NativeChoice> choice) {
        return profile(choice, false);
    }
    static NativeProfile profile(Optional<NativeChoice> choice, boolean avoidance) {
        var settings = steeringSettings();
        var common = new NativeProfile.Settings(
            "rgn.astar", new NavigationRequest.Search(64, 128, BYTES),
            new NavigationSections.Checks(BYTES, 1e-6, 1e-6),
            new NavigationSections.Sequence(16, BYTES, BYTES),
            new NavigationSections.Execution(1e-6, 1e-6, 1e-6, .25, BYTES, Optional.empty()), BYTES,
            Optional.empty(), Optional.of(settings), Optional.empty(), Optional.empty(),
            avoidance ? Optional.of(new NavigationSections.Avoidance(
                            FRAME, new OrientedFollowing.Avoidance(0, 8, 8)))
                      : Optional.empty(),
            choice, NativeProfile.Domains.GROUND_AND_VOLUME);
        var policy = new NativeProfile.Policy(true, true, true, true, true, true, true, true, true,
                                              true, true, true);
        var input = new NativeProfile.Input(
            common, NativeProfile.Overrides.none(),
            new ProfileComposition.Revisions(new Revision(10, 1), new Revision(11, 1),
                                             new Revision(12, 1)),
            Optional.empty(), Optional.empty(), policy, Optional.of(policy), Optional.empty(),
            Optional.empty());
        var result = NativeProfile.create(
            input, new NativeProfile.SetupLimits(
                       WORK, BYTES, new NativeProfile.ConversionLimits(BYTES, 4096, 16, 16),
                       new ProfileComposition.CaptureLimits(4096, 16, 16, 16, 16, BYTES),
                       new ProfileComposition.StagingLimits(4096, 16, BYTES, 16),
                       new NativeProfile.ResolutionLimits(4096, 16, 4096, 16, BYTES, 16, BYTES)));
        require(result.report().status() == Status.READY, "profile " + result.report());
        return result.profile().orElseThrow();
    }
    static Steering.ExtendedComposition composition(String key, Steering.Epoch epoch,
                                                    boolean passive) {
        return new Steering.ExtendedComposition(
            new Steering.Composition(new Steering.Target(new Vec3(10, 0, 0), null), null, null,
                                     null, null),
            passive ? null : key, null,
            passive ? new Steering.Drive("rgn.coast", epoch, new Steering.Coast()) : null,
            OptionalDouble.empty(), null, null, null, null, COMPOSITION);
    }
    static NativeInputs.Composition direct(String key, Observation observed) {
        return new NativeInputs.Composition(
            composition(key, new Steering.Epoch(FRAME, observed.time()), false));
    }
    private static NativeSteeringExecution.Build
    create(NativeProfile profile, NativeRegistry registry, MovementModel model, MovementWorld world,
           Observation observed, NativeInputs.Request input, Optional<Revision> permit,
           NativeSteeringExecution.Limits limits, NativeInputs.Limits conversion) {
        return NativeSteeringExecution.create(
            profile, registry, model, world,
            new NativeSteeringExecution.Attempt(observed, 1, EXECUTION, permit, input), limits,
            conversion);
    }
    static NativeSteeringExecution owner(NativeSteeringExecution.Build build) {
        require(build.report().status() == Status.READY && build.report().committed() &&
                    build.report().failure().isEmpty(),
                "phase " + build.report());
        return build.execution().orElseThrow();
    }
    private static void refused(NativeSteeringExecution.Build build, Status expected) {
        require(build.report().status() == expected && !build.report().committed() &&
                    build.execution().isEmpty(),
                "refusal " + expected + " " + build.report());
    }
    static final class World implements NativeWorldBindings.Provider,
                                        NativeWorldBindings.SteeringHost,
                                        NativeWorldBindings.CoastingHost {
        private final long expectedBody;
        World() { this(BODY); }
        World(long expectedBody) { this.expectedBody = expectedBody; }
        boolean coast = true, boundary = true, blocked, overdraw, staleFrame;
        int checks, coasts, boundaries, resolves;
        QueryContext borrowed;
        MemorySegment memory;
        MovementTrajectory trajectory;
        NativeModelView modelView;
        RuntimeException error;
        Runnable nested;
        Passive hostModel;
        @Override
        public Metadata metadata() {
            return new Metadata(WORLD, ZERO);
        }
        @Override
        public Revision frame() {
            return staleFrame ? new Revision(FRAME.identity(), 2) : FRAME;
        }
        @Override
        public NativeWorldBindings.Definition capabilities() {
            return new NativeWorldBindings.Definition(this, null, coast ? this : null,
                                                      boundary ? this::boundary : null);
        }
        private void query(QueryContext context) {
            borrowed = context;
            require(context.consume(2), "host query credits");
            memory = context.allocate(32, 8);
            if (nested != null)
                nested.run();
            if (error != null)
                throw error;
            if (overdraw)
                context.consume(context.remainingWork() + 1);
        }
        private State endpoint(NativeWorldBindings.Locomotion input) {
            var initial = input.observation().state();
            var velocity = input.velocity().orElse(initial.velocity());
            return state(add(initial.position(),
                             scale(add(initial.velocity(), velocity), input.duration() / 2)),
                         velocity);
        }
        @Override
        public NativeWorldBindings.Endpoint resolve(NativeWorldBindings.Locomotion input,
                                                    QueryContext context) {
            resolves++;
            query(context);
            require(input.guide().isEmpty() && input.settings().settings().maximumSpeed() == 1,
                    "actual free steering settings");
            if (input.angularVelocity().isPresent() &&
                !input.angularVelocity().orElseThrow().equals(ZERO))
                return new NativeWorldBindings.Endpoint(
                    MovementStatus.UNSUPPORTED, MovementRefusal.CAPABILITY, Optional.empty());
            return new NativeWorldBindings.Endpoint(MovementStatus.READY, MovementRefusal.NONE,
                                                    Optional.of(endpoint(input)));
        }
        @Override
        public NativeWorldBindings.Endpoint resolve(NativeWorldBindings.Locomotion input,
                                                    NativeModelView model, QueryContext context) {
            coasts++;
            query(context);
            modelView = model;
            require(input.passiveTranslation() && model.inspect().revision().equals(MODEL) &&
                        model.inspect().passiveTranslation(),
                    "actual selected passive model");
            hostModel.parent = context;
            try {
                require(model.supportsAdvance(0, input.duration()), "actual supportsAdvance");
                var prediction = model.predict(
                    new MovementModel.Request(input.observation().state(), endpoint(input),
                                              expectedBody, input.duration()),
                    ZERO);
                require(prediction.detail() == MovementStatus.READY &&
                            prediction.program().orElseThrow().extension() == 73,
                        "actual selected prediction");
                require(context.remainingWork() > 0, "parent restored after child");
            } finally {
                hostModel.parent = null;
            }
            return new NativeWorldBindings.Endpoint(MovementStatus.READY, MovementRefusal.NONE,
                                                    Optional.of(endpoint(input)));
        }
        @Override
        public Check validate(MovementModel.Candidate candidate, MovementTrajectory path) {
            return physical(candidate, path);
        }
        @Override
        public Check validate(NativeWorldBindings.Locomotion input,
                              MovementModel.Candidate candidate, MovementTrajectory path) {
            checks++;
            trajectory = path;
            require(candidate.phase().contact() == Contact.ENDPOINT_SUPPORT &&
                        input.angularVelocity().map(ZERO::equals).orElse(true),
                    "fixed-orientation contact/actuation contract");
            return physical(candidate, path);
        }
        private Check physical(MovementModel.Candidate candidate, MovementTrajectory path) {
            require(candidate.body() == expectedBody && candidate.phase().model().equals(MODEL),
                    "actual body/model");
            // Bounded native queries may legitimately exhaust the original grant.
            // Preserve that diagnostic instead of turning absence into a Java exception.
            var boundsQuery = path.bounds(0, path.duration());
            if (boundsQuery.detail() != MovementStatus.READY || boundsQuery.value().isEmpty())
                return unavailable(boundsQuery);
            var first = path.sample(0);
            if (first.detail() != MovementStatus.READY || first.value().isEmpty())
                return unavailable(first);
            var last = path.sample(path.duration());
            if (last.detail() != MovementStatus.READY || last.value().isEmpty())
                return unavailable(last);
            var bounds = boundsQuery.value().orElseThrow();
            var a = first.value().orElseThrow();
            var b = last.value().orElseThrow();
            // This fixture admits only its immutable linear/cubic model. The active
            // cubic's affine acceleration has equal endpoints, so is constant on
            // the full interval; speed is bounded by its endpoint convex hull.
            // Reference bounds enlarged by this fixed cuboid cover the full sweep.
            boolean supported = norm(add(a.acceleration(), scale(b.acceleration(), -1))) < 1e-8 &&
                                norm(a.acceleration()) <= 100 &&
                                norm(a.state().velocity()) <= 1.000001 &&
                                norm(b.state().velocity()) <= 1.000001 &&
                                a.state().support().isEmpty() && b.state().support().isEmpty();
            boolean collision =
                blocked && bounds.maximum().x() + .25 >= .4 && bounds.minimum().x() - .25 <= .4;
            return new Check(!supported  ? MovementStatus.UNSUPPORTED
                             : collision ? MovementStatus.REFUSED
                                         : MovementStatus.READY,
                             !supported  ? MovementRefusal.CAPABILITY
                             : collision ? MovementRefusal.COLLISION
                                         : MovementRefusal.NONE,
                             MovementCoverage.WHOLE_MOVEMENT, WORLD);
        }
        private Check unavailable(MovementTrajectory.Query<?> query) {
            return new Check(query.detail() == MovementStatus.READY ? MovementStatus.INVALID_INPUT
                                                                    : query.detail(),
                             MovementRefusal.NONE, MovementCoverage.ENDPOINTS, WORLD);
        }
        private MovementStatus boundary(NativeWorldBindings.Locomotion input,
                                        MovementModel.Candidate candidate, MovementTrajectory path,
                                        Revision permit) {
            boundaries++;
            trajectory = path;
            require(permit.identity() == PERMIT.identity(), "native boundary identity");
            var endpoint = path.sample(path.duration());
            if (endpoint.detail() != MovementStatus.READY || endpoint.value().isEmpty())
                return endpoint.detail() == MovementStatus.READY ? MovementStatus.INVALID_INPUT
                                                                 : endpoint.detail();
            var terminal = endpoint.value().orElseThrow().state();
            var brake = new ExecutionDriver.Braking(terminal);
            var sweep = brake.bounds(0, brake.duration());
            // Explicit fixture fallback: straight braking at acceleration 6,
            // fixed cuboid/pose, no supports/obstacles outside the same corridor.
            boolean safe = norm(terminal.velocity()) <= 1.000001 &&
                           sweep.minimum().x() - .25 >= -1 && sweep.maximum().x() + .25 <= 20;
            return safe ? MovementStatus.READY : MovementStatus.REFUSED;
        }
    }
    static final class Passive implements HostMovementModel.Callbacks {
        QueryContext parent, child;
        MemorySegment memory;
        int maskedAdvance, maskedPredict;
        @Override
        public boolean supportsAdvance(double begin, double end) {
            if (parent != null) {
                expect(IllegalStateException.class, parent::remainingWork);
                maskedAdvance++;
            }
            return begin >= 0 && end >= begin;
        }
        @Override
        public HostMovementModel.Result<HostMovementModel.Program>
        predict(MovementModel.Request request, Vec3 gravity, QueryContext context) {
            if (parent != null) {
                expect(IllegalStateException.class, parent::remainingWork);
                maskedPredict++;
            }
            child = context;
            context.consume(2);
            memory = context.allocate(16, 8);
            require(request.initial().velocity().equals(X) &&
                        request.terminal().velocity().equals(X),
                    "passive straight translation");
            return new HostMovementModel.Result<>(
                Status.READY,
                new HostMovementModel.Program(ZERO, ZERO, 1, 0, Contact.ENDPOINT_SUPPORT, 73));
        }
        @Override
        public HostMovementModel.Result<MovementModel.Sample>
        sample(MovementModel.Candidate candidate, double elapsed, QueryContext context) {
            context.consume(1);
            return new HostMovementModel.Result<>(
                Status.READY,
                new MovementModel.Sample(
                    state(add(candidate.phase().initial().position(), scale(X, elapsed)), X), ZERO,
                    false));
        }
        @Override
        public HostMovementModel.Result<Bounds>
        bounds(MovementModel.Candidate candidate, double begin, double end, QueryContext context) {
            context.consume(1);
            return new HostMovementModel.Result<>(
                Status.READY,
                new Bounds(add(candidate.phase().initial().position(), scale(X, begin)),
                           add(candidate.phase().initial().position(), scale(X, end))));
        }
    }
    private static final class Source implements NativeInputs.Source {
        boolean stale, overdraw;
        int calls;
        QueryContext borrowed;
        MemorySegment memory;
        RuntimeException error;
        @Override
        public NativeInputs.Response acquire(NativeInputs.Query query, QueryContext context) {
            calls++;
            borrowed = context;
            context.consume(2);
            memory = context.allocate(32, 8);
            require(query.branch() == 0 &&
                        query.recipe().linear().orElseThrow().equals("rgn.seek") &&
                        query.duration() == 1 && query.settings().settings().maximumSpeed() == 1,
                    "selected real recipe/source settings");
            if (error != null)
                throw error;
            if (overdraw) {
                require(!context.consume(context.remainingWork() + 1), "source grant exhausted");
                return null;
            }
            return new NativeInputs.Response(
                NativeRegistry.Detail.READY, Optional.of(composition(null, query.epoch(), false)),
                query.observed().body(), query.observed().source(),
                query.observed().version() + (stale ? 1 : 0), query.epoch());
        }
    }
    private static NativeChoice recipe(String linear) {
        return NativeChoice
            .builtinRecipe(new Axes(Optional.empty(), Optional.empty(), Optional.of(linear),
                                    Optional.empty(), Optional.empty(), Optional.empty(), false),
                           new NativeChoice.RecipeLimits(4096, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    private static NativeChoice program(NativeChoice active, NativeChoice fallback) {
        return NativeChoice
            .program(List.of(new NativeChoice.Branch(
                         SteeringGuard.test(new Steering.Condition(Steering.SupportCondition.ABSENT,
                                                                   OptionalDouble.empty())),
                         active)),
                     fallback,
                     new NativeChoice.ProgramLimits(8, 16, 8, BYTES, 8, BYTES, BYTES, WORK, BYTES))
            .choice()
            .orElseThrow();
    }
    private static void composition() {
        try (var registry = registry(); var profile = profile(Optional.empty());
             var model = model()) {
            for (var axis : Axis.values()) {
                var key = "host." + axis;
                int[] calls = {0, 0};
                require(registry.add(key, axis,
                                     (in, settings, context)
                                         -> {
                                         calls[0]++;
                                         context.consume(2);
                                         return SteeringAlgorithm.Result.velocity(
                                             axis == Axis.ANGULAR ? ZERO : X);
                                     },
                                     (in, settings, context) -> {
                                         calls[1]++;
                                         context.consume(1);
                                         return new SteeringAlgorithm.Validation(
                                             Status.READY, Steering.Issue.NONE);
                                     })
                                .status() == Status.READY,
                        "custom axis registration");
                var driver = driver(false);
                var epoch = new Steering.Epoch(FRAME, 0);
                var target = new Steering.Target(new Vec3(10, 0, 0), null);
                var facing = axis == Axis.ANGULAR
                                 ? new Steering.Facing(
                                       key, new Steering.FacingObservation(X, ZERO, epoch, Y), null,
                                       null, target, null)
                                 : null;
                var input = new Steering.ExtendedComposition(
                    new Steering.Composition(target, axis == Axis.RADIAL ? key : null,
                                             axis == Axis.TANGENTIAL ? key : null,
                                             axis == Axis.TANGENTIAL ? Y : null, facing),
                    axis == Axis.LINEAR       ? key
                    : axis == Axis.TANGENTIAL ? "rgn.seek"
                                              : null,
                    axis == Axis.NORMAL ? new Steering.PlaneCorrection(key, ZERO, Y, 0, epoch)
                                        : null,
                    axis == Axis.DRIVE ? new Steering.Drive(key, epoch, new Steering.Velocity(X))
                                       : null,
                    OptionalDouble.empty(), null, null, null, null, COMPOSITION);
                var world = new World();
                var built =
                    create(profile, registry, model, world, driver.current,
                           new NativeInputs.Composition(input), Optional.empty(), LIMITS, INPUTS);
                try (var execution = owner(built)) {
                    require(execution.maximumSamplingBytes() == BYTES &&
                                execution.regionalResidentBytes() == 0 &&
                                execution.regionalFrontier().isEmpty() &&
                                execution.regionalStop().isEmpty(),
                            "steering owner uses real sampling settings and regional kernel reads");
                    JniRegionalPlanContract.rejectNonregionalStage(execution);
                    require(calls[0] > 0 && calls[1] > 0 &&
                                built.report()
                                        .preparation()
                                        .orElseThrow()
                                        .preference()
                                        .orElseThrow()
                                        .statistics()
                                        .orElseThrow()
                                        .work() > 0,
                            "six native axes with validation " + axis);
                    JniExecutionContract.begin(execution, driver);
                    JniExecutionContract.finish(execution, driver);
                    require(world.checks > 0 && driver.effects > 1, "physically executed " + axis);
                }
            }
            var chosen =
                Steering.selection(2)
                    .when(new Steering.Condition(Steering.SupportCondition.ABSENT,
                                                 OptionalDouble.of(0)),
                          composition("rgn.seek", new Steering.Epoch(FRAME, 0), false))
                    .otherwise(composition("unread.invalid", new Steering.Epoch(FRAME, 0), false));
            var guarded =
                SteeringGuard.selection(new SteeringGuard.Limits(2, 16, 8))
                    .when(SteeringGuard.all(
                              SteeringGuard.test(new Steering.Condition(
                                  Steering.SupportCondition.ABSENT, OptionalDouble.empty())),
                              SteeringGuard.not(SteeringGuard.test(new Steering.Condition(
                                  Steering.SupportCondition.PRESENT, OptionalDouble.empty())))),
                          composition("rgn.seek", new Steering.Epoch(FRAME, 0), false))
                    .otherwise(composition("unread.invalid", new Steering.Epoch(FRAME, 0), false));
            for (var input :
                 List.of(new NativeInputs.Selected(chosen), new NativeInputs.Guarded(guarded))) {
                var driver = driver(false);
                var built = create(profile, registry, model, new World(), driver.current, input,
                                   Optional.empty(), LIMITS, INPUTS);
                try (var execution = owner(built)) {
                    require(built.report().branch().orElseThrow() == 0,
                            "native branch before composition");
                    JniExecutionContract.begin(execution, driver);
                    JniExecutionContract.finish(execution, driver);
                }
            }
        }
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback);
             var profile = profile(Optional.of(program)); var model = model()) {
            var table = new AbstractList<Steering.ExtendedComposition>() {
                @Override
                public int size() {
                    return 2;
                }
                @Override
                public Steering.ExtendedComposition get(int index) {
                    require(index == 0, "inactive entry not decoded");
                    return composition(null, new Steering.Epoch(FRAME, 0), false);
                }
            };
            var driver = driver(false);
            var built = create(profile, registry, model, new World(), driver.current,
                               new NativeInputs.Table(table), Optional.empty(), LIMITS, INPUTS);
            try (var execution = owner(built)) {
                require(built.report().branch().orElseThrow() == 0, "real native program/table");
                JniExecutionContract.begin(execution, driver);
                JniExecutionContract.finish(execution, driver);
            }
        }
    }
    private static void contracts() {
        try (var registry = registry(); var profile = profile(Optional.empty());
             var model = model()) {
            var driver = driver(false);
            var input = direct("rgn.seek", driver.current);
            var absent = create(profile, registry, model, new JniSessionContract.World(),
                                driver.current, input, Optional.empty(), LIMITS, INPUTS);
            refused(absent, Status.UNSUPPORTED);
            require(absent.report().preparation().isEmpty(),
                    "no fabricated native preparation for an absent world role");
            var blocked = new World();
            blocked.blocked = true;
            var collision = create(profile, registry, model, blocked, driver.current, input,
                                   Optional.empty(), LIMITS, INPUTS);
            refused(collision, Status.REFUSED);
            require(collision.report().preparation().orElseThrow().refusal() ==
                        MovementRefusal.COLLISION,
                    "continuous cuboid sweep blocks phase");
            var noBoundary = new World();
            noBoundary.boundary = false;
            refused(create(profile, registry, model, noBoundary, driver.current, input,
                           Optional.of(PERMIT), LIMITS, INPUTS),
                    Status.UNSUPPORTED);
            var coast =
                new NativeInputs.Composition(composition(null, new Steering.Epoch(FRAME, 0), true));
            refused(create(profile, registry, model, new World(), driver.current, coast,
                           Optional.empty(), LIMITS, INPUTS),
                    Status.UNSUPPORTED);
            var bad = new Observation(BODY, new Revision(7, 3), 1, 0, driver.current.state(),
                                      Optional.empty());
            refused(create(profile, registry, model, new World(), bad, input, Optional.empty(),
                           LIMITS, INPUTS),
                    Status.STALE);
            var selected =
                Steering.selection(1)
                    .when(new Steering.Condition(Steering.SupportCondition.ABSENT,
                                                 OptionalDouble.empty()),
                          composition("unknown", new Steering.Epoch(FRAME, 0), false))
                    .otherwise(composition("rgn.seek", new Steering.Epoch(FRAME, 0), false));
            var refused =
                create(profile, registry, model, new World(), driver.current,
                       new NativeInputs.Selected(selected), Optional.empty(), LIMITS, INPUTS);
            refused(refused, Status.UNSUPPORTED);
            require(refused.report().branch().orElseThrow() == 0,
                    "selected refusal never tries fallback");
        }
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback);
             var profile = profile(Optional.of(program)); var model = model()) {
            var source = new Source();
            source.stale = true;
            var driver = driver(false);
            refused(create(profile, registry, model, new World(), driver.current,
                           new NativeInputs.Dynamic(2, source), Optional.empty(), LIMITS, INPUTS),
                    Status.STALE);
            var bypass = Steering.selection(0).otherwise(
                composition("rgn.seek", new Steering.Epoch(FRAME, 0), false));
            refused(create(profile, registry, model, new World(), driver.current,
                           new NativeInputs.Selected(bypass), Optional.empty(), LIMITS, INPUTS),
                    Status.INVALID);
            source.stale = false;
            var original = new IllegalArgumentException("original selected source");
            source.error = original;
            var failure =
                create(profile, registry, model, new World(), driver.current,
                       new NativeInputs.Dynamic(2, source), Optional.empty(), LIMITS, INPUTS);
            refused(failure, Status.CALLBACK_FAILURE);
            require(failure.report().failure().orElseThrow() == original,
                    "source first cause is preserved by complete graph");
        }
        try (var registry = registry(); var profile = profile(Optional.empty(), true);
             var model = model()) {
            var driver = driver(false);
            var failure =
                create(profile, registry, model, new World(), driver.current,
                       direct("rgn.seek", driver.current), Optional.empty(), LIMITS, INPUTS);
            refused(failure, Status.MISSING_DATA);
            require(failure.report().preparation().orElseThrow().preference().isEmpty(),
                    "configured avoidance never silently ignored or measured");
        }
    }
    private static void ownership() throws Exception {
        var registry = registry();
        var profile = profile(Optional.empty());
        var model = model();
        var world = new World();
        var driver = driver(false);
        var execution =
            owner(create(profile, registry, model, world, driver.current,
                         direct("rgn.seek", driver.current), Optional.empty(), LIMITS, INPUTS));
        profile.close();
        registry.close();
        model.close();
        expect(IllegalStateException.class, world.borrowed::remainingWork);
        expect(IllegalStateException.class, () -> world.memory.get(ValueLayout.JAVA_BYTE, 0));
        expect(IllegalStateException.class, () -> world.trajectory.sample(0));
        var error = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try {
                    execution.execution();
                } catch (Throwable failure) {
                    error.set(failure);
                }
            })
            .join();
        require(error.get() instanceof WrongThreadException, "actual Java Thread confinement");
        var begin = JniExecutionContract.command(execution.propose(driver.current, .25));
        expect(IllegalStateException.class, execution::close);
        require(execution.propose(driver.current, .25).command().isEmpty(), "pending not replayed");
        execution.acknowledge(JniExecutionContract.apply(execution, driver, begin));
        JniExecutionContract.finish(execution, driver);
        execution.close();
        expect(IllegalStateException.class, execution::resources);
        try (var r = registry(); var p = profile(Optional.empty()); var m = model()) {
            var w = new World();
            var original = new IllegalArgumentException("original steering world failure");
            w.error = original;
            w.nested = () -> expect(IllegalStateException.class, p::close);
            var failure =
                create(p, r, m, w, driver(false).current, direct("rgn.seek", driver(false).current),
                       Optional.empty(), LIMITS, INPUTS);
            refused(failure, Status.CALLBACK_FAILURE);
            require(failure.report().failure().orElseThrow() == original,
                    "exact first cause retained");
        }
        var virtualFailure = new AtomicReference<Throwable>();
        Thread.ofVirtual()
            .start(() -> {
                try (var r = registry(); var p = profile(Optional.empty()); var m = model()) {
                    var d = driver(false);
                    try (var e = owner(create(p, r, m, new World(), d.current,
                                              direct("rgn.seek", d.current), Optional.empty(),
                                              LIMITS, INPUTS))) {
                        Thread.sleep(1);
                        JniExecutionContract.begin(e, d);
                        Thread.sleep(1);
                        JniExecutionContract.stop(e, d);
                        try (var stop = e.stopped(BYTES).stop().orElseThrow()) {
                            require(stop.inspect().observation().owner().isEmpty(),
                                    "actual stopped proof");
                        }
                    }
                } catch (Throwable failure) {
                    virtualFailure.set(failure);
                }
            })
            .join();
        require(virtualFailure.get() == null, "virtual owner " + virtualFailure.get());
    }
    private static void resources() {
        try (var registry = registry(); var profile = profile(Optional.empty());
             var model = model()) {
            var driver = driver(false);
            var input = direct("rgn.seek", driver.current);
            refused(create(profile, registry, model, new World(), driver.current, input,
                           Optional.empty(), new NativeSteeringExecution.Limits(0, BYTES, BYTES),
                           INPUTS),
                    Status.WORK_LIMIT);
            refused(create(profile, registry, model, new World(), driver.current, input,
                           Optional.empty(), new NativeSteeringExecution.Limits(WORK, 0, BYTES),
                           INPUTS),
                    Status.MEMORY_LIMIT);
            var handle = create(profile, registry, model, new World(), driver.current, input,
                                Optional.empty(),
                                new NativeSteeringExecution.Limits(WORK, BYTES, 0), INPUTS);
            refused(handle, Status.MEMORY_LIMIT);
            require(handle.report().totalWork() == 0 && handle.report().preparation().isEmpty(),
                    "handle refusal before native entry");
            refused(create(profile, registry, model, new World(), driver.current, input,
                           Optional.empty(), LIMITS, new NativeInputs.Limits(16, 4096, 0, BYTES)),
                    Status.MEMORY_LIMIT);
            var entries =
                create(profile, registry, model, new World(), driver.current, input,
                       Optional.empty(), LIMITS, new NativeInputs.Limits(0, 4096, BYTES, BYTES));
            refused(entries, Status.MEMORY_LIMIT);
            require(entries.report().inputIssue().orElseThrow() ==
                            NativeRegistry.Detail.TERM_LIMIT &&
                        entries.report().preparation().isEmpty(),
                    "input refusal separate from unentered native terminal");
            var world = new World();
            world.overdraw = true;
            refused(create(profile, registry, model, world, driver.current, input, Optional.empty(),
                           LIMITS, INPUTS),
                    Status.WORK_LIMIT);
        }
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback);
             var profile = profile(Optional.of(program)); var model = model()) {
            for (boolean bytes : List.of(true, false)) {
                var source = new Source();
                source.overdraw = !bytes;
                var driver = driver(false);
                var built = create(profile, registry, model, new World(), driver.current,
                                   new NativeInputs.Dynamic(2, source), Optional.empty(), LIMITS,
                                   bytes ? new NativeInputs.Limits(16, 4096, BYTES, 0) : INPUTS);
                refused(built, bytes ? Status.MEMORY_LIMIT : Status.WORK_LIMIT);
                require(source.calls == (bytes ? 0 : 1) && built.report().failure().isEmpty(),
                        "source quota reports only the native refusal: " + built.report());
            }
        }
        try (var registry = registry(); var profile = profile(Optional.empty());
             var model = model()) {
            long used;
            var baseline = driver(false);
            try (var execution = owner(create(
                     profile, registry, model, new World(), baseline.current,
                     direct("rgn.seek", baseline.current), Optional.of(PERMIT), LIMITS, INPUTS))) {
                JniExecutionContract.begin(execution, baseline);
                frontier(execution, baseline);
                used = execution.resources().work();
                JniExecutionContract.stop(execution, baseline);
            }
            var limited = driver(false);
            try (var execution = owner(
                     create(profile, registry, model, new World(), limited.current,
                            direct("rgn.seek", limited.current), Optional.of(PERMIT),
                            new NativeSteeringExecution.Limits(used + 1, BYTES, BYTES), INPUTS))) {
                JniExecutionContract.begin(execution, limited);
                var confirmed = frontier(execution, limited);
                var refused = execution.continueWith(
                    model,
                    new NativeSteeringExecution.Next(confirmed, 1, Optional.empty(),
                                                     direct("rgn.seek", confirmed)),
                    INPUTS);
                require(refused.report().status() == Status.WORK_LIMIT &&
                            !refused.report().committed() && refused.report().totalWork() >= used &&
                            refused.report().totalWork() <= used + 1,
                        "continuation cannot renew original grant " + refused.report());
                require(execution.resources().refusal().orElseThrow() ==
                                MovementStatus.WORK_LIMIT &&
                            execution.pending().command().isEmpty(),
                        "observed exhaustion persists without phantom transition");
                JniExecutionContract.stop(execution, limited);
            }
        }
    }
    private static Observation frontier(NativeSteeringExecution execution, ExecutionDriver driver) {
        for (int i = 0; execution.frontier().isEmpty() && i < 8; i++) {
            var command = JniExecutionContract.command(execution.propose(driver.current, .25));
            execution.acknowledge(JniExecutionContract.apply(execution, driver, command));
        }
        var observed = execution.frontier().orElseThrow();
        require(observed.equals(driver.current) && observed.owner().orElseThrow().equals(EXECUTION),
                "only confirmed retained frontier");
        return observed;
    }
    private static void consumers() {
        try (var registry = registry(); var profile = profile(Optional.empty());
             var model = model()) {
            var driver = driver(false);
            var world = new World();
            try (var execution = owner(create(profile, registry, model, world, driver.current,
                                              direct("rgn.seek", driver.current),
                                              Optional.of(PERMIT), LIMITS, INPUTS))) {
                var begin = JniExecutionContract.command(execution.propose(driver.current, .25));
                require(begin.steeringBoundary().orElseThrow().equals(PERMIT), "command permit");
                var accepted = JniExecutionContract.apply(execution, driver, begin);
                var wrong = new NativeExecution.Receipt(
                    accepted.execution(), accepted.sequence(), Disposition.APPLIED, Issue.NONE,
                    MovementStatus.READY, MovementRefusal.NONE, accepted.observation(),
                    Optional.empty(), Optional.empty(), Optional.empty(),
                    Optional.of(new Revision(800, 2)));
                require(JniExecutionContract.snapshot(execution.acknowledge(wrong)).authority() ==
                                Authority.UNKNOWN &&
                            execution.pending().command().orElseThrow().equals(begin),
                        "wrong echo cannot settle");
                execution.acknowledge(accepted);
                var confirmed = frontier(execution, driver);
                expect(IllegalStateException.class, execution::close);
                long before = execution.resources().work();
                var continued = execution.continueWith(
                    model,
                    new NativeSteeringExecution.Next(confirmed, 1, Optional.empty(),
                                                     direct("rgn.seek", confirmed)),
                    INPUTS);
                require(continued.report().status() == Status.READY &&
                            continued.report().committed() &&
                            continued.report().totalWork() > before,
                        "same cumulative preparation grant " + continued.report());
                var transition = JniExecutionContract.command(continued.outcome());
                require(transition.kind() == CommandKind.TRANSITION &&
                            transition.execution().equals(EXECUTION) &&
                            transition.steeringBoundary().isEmpty(),
                        "native transition in same owner");
                var repeated = execution.continueWith(
                    model,
                    new NativeSteeringExecution.Next(confirmed, 1, Optional.empty(),
                                                     direct("rgn.seek", confirmed)),
                    INPUTS);
                require(!repeated.report().committed() &&
                            execution.pending().command().orElseThrow().equals(transition),
                        "pending transition never replaced");
                execution.acknowledge(JniExecutionContract.apply(execution, driver, transition));
                JniExecutionContract.finish(execution, driver);
                require(world.boundaries == 1 && driver.current.state().position().x() > 1,
                        "actual continued motion");
            }
            var stopped = driver(false);
            try (var execution = owner(create(profile, registry, model, new World(),
                                              stopped.current, direct("rgn.seek", stopped.current),
                                              Optional.of(PERMIT), LIMITS, INPUTS))) {
                JniExecutionContract.begin(execution, stopped);
                frontier(execution, stopped);
                JniExecutionContract.stop(execution, stopped);
            }
            for (boolean stale : List.of(false, true)) {
                var retained = driver(false);
                var w = new World();
                try (var execution = owner(create(profile, registry, model, w, retained.current,
                                                  direct("rgn.seek", retained.current),
                                                  Optional.of(PERMIT), LIMITS, INPUTS))) {
                    JniExecutionContract.begin(execution, retained);
                    var confirmed = frontier(execution, retained);
                    var renewed = execution.continueWith(
                        model,
                        new NativeSteeringExecution.Next(
                            confirmed, 1,
                            Optional.of(stale ? PERMIT : new Revision(PERMIT.identity(), 2)),
                            direct("rgn.seek", confirmed)),
                        INPUTS);
                    if (stale)
                        require(renewed.report().status() == Status.STALE &&
                                    !renewed.report().committed(),
                                "same permit revision cannot be renewed");
                    else {
                        require(renewed.report().committed(),
                                "newer permit admitted " + renewed.report());
                        var transition = JniExecutionContract.command(renewed.outcome());
                        require(transition.steeringBoundary().orElseThrow().revision() == 2,
                                "new permit carried by transition");
                        execution.acknowledge(
                            JniExecutionContract.apply(execution, retained, transition));
                        frontier(execution, retained);
                    }
                    JniExecutionContract.stop(execution, retained);
                }
            }
        }
        try (var registry = registry(); var profile = profile(Optional.empty())) {
            var host = new Passive();
            var world = new World();
            world.hostModel = host;
            var driver = driver(true);
            try (var model = NativeModel.hosted(MODEL, true, BYTES, host,
                                                HostMovementModel.Capabilities.NONE)) {
                var input = new NativeInputs.Composition(
                    composition(null, new Steering.Epoch(FRAME, 0), true));
                try (var execution = owner(create(profile, registry, model, world, driver.current,
                                                  input, Optional.empty(), LIMITS, INPUTS))) {
                    require(host.maskedAdvance > 0 && host.maskedPredict > 0 && world.coasts == 1 &&
                                world.resolves == 0,
                            "coasting through actual selected model scopes");
                    expect(IllegalStateException.class, world.modelView::inspect);
                    expect(IllegalStateException.class, host.child::remainingWork);
                    expect(IllegalStateException.class,
                           () -> host.memory.get(ValueLayout.JAVA_BYTE, 0));
                    model.close();
                    JniExecutionContract.begin(execution, driver);
                    JniExecutionContract.finish(execution, driver);
                }
            }
            var missing = new World();
            missing.coast = false;
            missing.hostModel = host;
            var d = driver(true);
            try (var model = NativeModel.hosted(MODEL, true, BYTES, host,
                                                HostMovementModel.Capabilities.NONE)) {
                refused(create(profile, registry, model, missing, d.current,
                               new NativeInputs.Composition(
                                   composition(null, new Steering.Epoch(FRAME, 0), true)),
                               Optional.empty(), LIMITS, INPUTS),
                        Status.UNSUPPORTED);
            }
        }
        try (var registry = registry(); var active = recipe("rgn.seek");
             var fallback = recipe("rgn.stop"); var program = program(active, fallback);
             var profile = profile(Optional.of(program)); var model = model()) {
            var source = new Source();
            var driver = driver(false);
            var built =
                create(profile, registry, model, new World(), driver.current,
                       new NativeInputs.Dynamic(2, source), Optional.empty(), LIMITS, INPUTS);
            try (var execution = owner(built)) {
                require(source.calls == 1 && built.report().branch().orElseThrow() == 0,
                        "only selected source observation");
                expect(IllegalStateException.class, source.borrowed::remainingWork);
                expect(IllegalStateException.class,
                       () -> source.memory.get(ValueLayout.JAVA_BYTE, 0));
                JniExecutionContract.begin(execution, driver);
                JniExecutionContract.finish(execution, driver);
            }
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
        default -> throw new IllegalArgumentException(args[1]);
        }
        System.out.println("JNI steering execution " + category + " passed");
    }
}
