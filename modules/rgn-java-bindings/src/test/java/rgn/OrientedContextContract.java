// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.internal.jni.navigation.context.NativeAgentRequest;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.PoseSample;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.following.PathFollowing.Admission;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringPhase.Endpoint;
import rgn.motion.steering.SteeringPhase.Locomotion;
import rgn.motion.steering.SteeringPhase.Proof;
import rgn.motion.steering.SteeringPhase.Trajectory;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.ProfileComposition;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.NavigationContextContract.context;
import static rgn.NavigationContextContract.profileBuilder;
import static rgn.NavigationContextContract.ready;

/** Real generated sources and native authority; shares the existing oriented host/integrator. */
public final class OrientedContextContract {
    private static final long WORK = 10000000;
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final NavigationContext.Limits CONTEXT =
        new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 8192);
    private static final AgentPlanRequest.SessionRevisions REVISIONS =
        new AgentPlanRequest.SessionRevisions(new Revision(23, 1), new Revision(24, 1), REQUEST);
    private static final Revision FRAME = OrientedFollowingContract.fixedPosePolicy().frame();

    private static void require(boolean valid, String message) {
        if (!valid)
            throw new AssertionError(message);
    }
    private static PlanningException refused(Status status, Runnable action) {
        try {
            action.run();
            throw new AssertionError("Missing refusal " + status);
        } catch (PlanningException failure) {
            require(failure.report().status() == status, "actual " + failure.report());
            return failure;
        }
    }
    private static final class Live implements OrientedFollowing.Host {
        final OrientedFollowingContract.Host base;
        int observations;
        RuntimeException observeError, poseError;
        Runnable onObserve;
        boolean stale;
        Live() { base = new OrientedFollowingContract.Host(false, false, false); }
        Live(NavigationContextContract.Host geometry) {
            base = new OrientedFollowingContract.Host(geometry);
        }
        @Override
        public OrientedFollowing.Observed observe(Observation body, long available) {
            ++observations;
            if (onObserve != null) {
                var action = onObserve;
                onObserve = null;
                action.run();
            }
            if (observeError != null)
                throw observeError;
            var result = base.observe(body, available);
            if (!stale)
                return result;
            var value = result.snapshot();
            return new OrientedFollowing.Observed(
                result.status(),
                new OrientedFollowing.Snapshot(value.body(), value.source(), value.version() + 1,
                                               value.facing(), value.translationTarget(),
                                               value.facingTarget(), value.prediction()),
                result.work());
        }
        @Override
        public Endpoint resolve(Locomotion input, State guide, long available) {
            return base.resolve(input, guide, available);
        }
        @Override
        public Proof validate(Locomotion input, MovementPhase phase, Trajectory path,
                              long available) {
            return base.validate(input, phase, path, available);
        }
        PoseSample sample(OrientedFollowing.PoseRequest request, double time, long available) {
            if (poseError != null)
                throw poseError;
            return base.sample(request, time, available);
        }
    }
    private static final class Snapshot {
        long samples;
        RuntimeException error;
        PoseSample sample(OrientedFollowing.PoseRequest request, double time, long available) {
            ++samples;
            if (error != null)
                throw error;
            return new PoseSample(Status.READY,
                                  OrientedFollowingContract.poseAt(request.initial(),
                                                                   request.terminal(),
                                                                   request.duration(), time),
                                  1);
        }
    }
    private static NavigationProfile profile(boolean flying, SteeringProgram program) {
        var model = new CubicMovement(
            new Revision(3, 1), 100, 100, 100, 10, 3.25, 2, 1, 0, 0, MovementMetric.SPATIAL,
            flying ? Contact.ENDPOINT_SUPPORT : Contact.CONTINUOUS_SUPPORT,
            flying ? EndpointSupport.FORBIDDEN : EndpointSupport.REQUIRED);
        var composition =
            program == null
                ? null
                : new ProfileComposition.Settings(
                      new ProfileComposition.Revisions(new Revision(190, 1), new Revision(200, 1),
                                                       new Revision(200, 2)),
                      new NavigationProfile.SetupLimits(WORK, 262144, 1, 64, 8192, 8192),
                      new ProfileComposition.CaptureLimits(8192, 16, 32, 32, 64, 65536),
                      new ProfileComposition.StagingLimits(4096, 8, 65536, 1), 128, 65536, 1,
                      65536);
        try (var builder = profileBuilder(flying, composition)) {
            if (program == null) {
                builder.orientedFollowing(OrientedFollowingContract.fixedPosePolicy());
            } else {
                builder
                    .steering(new NavigationSections.SteeringSettings(
                        ProfileSteeringContract.steeringSettings(true), 2, 65536,
                        new Steering.CompositionSettings(OptionalDouble.empty(),
                                                         OptionalDouble.empty()),
                        Optional.empty()))
                    .program(program)
                    .end()
                    .following(new ProfileFollowing.Parameters(
                        1, 64, new ProfileFollowing.Limits(2, 4, 8, 1, 128, 65536, 65536),
                        Optional.empty()))
                    .useSteeringProgram()
                    .weights(List.of(0.))
                    .end();
            }
            return builder
                .movements(List.of(new NavigationProfile.NamedMove("host.custom", model,
                                                                   OptionalDouble.of(100), true)),
                           List.of("host.custom"))
                .repair(new NavigationProfile.RepairSettings(
                    new Revision(202, 1), IncrementalStrategy.LPA_STAR, 1 << 20, 128))
                .resolve(new Revision(200, 1), new Revision(201, 1),
                         composition == null
                             ? new NavigationProfile.SetupLimits(WORK, 8192, 1, 64, 8192, 8192)
                             : composition.setup());
        }
    }
    private static final class Setup implements AutoCloseable {
        final boolean flying, repair;
        final NavigationContextContract.Host geometry = new NavigationContextContract.Host();
        final Live live;
        final Snapshot snapshot = new Snapshot();
        final NavigationContext context;
        final AgentPlanRequest request;
        final State start, goal;
        NavigationPlan plan;
        NavigationSession session;
        Setup(boolean flying, boolean repair, boolean protectedPose) {
            this(flying, repair, protectedPose, 4096, 4096, true);
        }
        Setup(boolean flying, boolean repair, boolean protectedPose, long wire, long callbackWire,
              boolean install) {
            this(flying, repair, protectedPose, wire, callbackWire, install, null);
        }
        Setup(boolean flying, boolean repair, boolean protectedPose, long wire, long callbackWire,
              boolean install, SteeringProgram program) {
            this.flying = flying;
            this.repair = repair;
            live = program == null ? new Live() : new Live(geometry);
            var initial = NavigationContextContract.initial(flying);
            start = flying ? new State(new Vec3(1, 4, 4), ZERO, initial.support(), 0) : initial;
            goal = new State(new Vec3(7, start.position().y(), start.position().z()), ZERO,
                             start.support(), protectedPose ? 10200000 : 0);
            context = context(flying, geometry, CONTEXT);
            AgentPlanRequest created = null;
            try (var root = profile(flying, program)) {
                created = context.agent(42, new AgentPlanRequest.Limits(wire));
                request = created;
                request.usingProfile(root)
                    .in(install ? world(live, FRAME, callbackWire) : plain())
                    .from(start)
                    .goal(goal);
                if (repair)
                    request.planning(snapshotWorld(snapshot));
            } catch (RuntimeException | Error failure) {
                if (created != null)
                    created.close();
                context.close();
                throw failure;
            }
        }
        World plain() { return NavigationContextContract.world(flying, geometry); }
        World world(Live host, Revision frame, long bytes) {
            var base = plain();
            return new World(base.revision(), base.gravity(), base.validator(),
                             Optional.of(new Binding(frame, host, host::sample, bytes)),
                             Optional.empty());
        }
        World snapshotWorld(Snapshot pose) {
            var base = plain();
            return new World(base.revision(), base.gravity(), base.validator(), Optional.empty(),
                             Optional.of(pose::sample));
        }
        void open() {
            if (repair) {
                session = request.openSession(REVISIONS, WORK);
                ready(session);
            } else {
                plan = request.open(REQUEST, WORK);
                ready(plan);
            }
        }
        Admission admit() {
            var input =
                OrientedFollowingContract.admission(repair ? session.followingGuide().orElseThrow()
                                                           : plan.followingGuide().orElseThrow());
            var value = repair ? session.follow(input) : plan.follow(input);
            require(value.status() == Status.READY && value.committed(),
                    "native oriented admission");
            return value;
        }
        void drive(Admission value, OrientedFollowingContract.Host host, ExecutionDriver driver,
                   boolean adjustable) {
            long before = snapshot.samples;
            OrientedFollowingContract.drive(value, host, driver, goal, adjustable);
            require(snapshot.samples == before, "execution never calls the planning pose service");
        }
        void requireAuthorityHeld() {
            try {
                if (repair)
                    session.close();
                else
                    plan.close();
                throw new AssertionError("closed navigation with unresolved physical authority");
            } catch (PlanningException expected) {
                require(expected.report().status() == Status.AUTHORITY_UNRESOLVED,
                        "actual " + expected.report());
            }
        }
        @Override
        public void close() {
            if (plan != null)
                plan.close();
            if (session != null)
                session.close();
            request.close();
            context.close();
        }
    }
    private static void values() {
        for (boolean repair : new boolean[] {false, true}) {
            try (var setup = new Setup(false, repair, true)) {
                setup.request.in(setup.plain());
                long samples = setup.geometry.samples, validations = setup.geometry.validations;
                refused(Status.UNSUPPORTED, setup::open);
                setup.request.in(setup.world(
                    setup.live, new Revision(FRAME.identity(), FRAME.revision() + 1), 4096));
                refused(Status.STALE, setup::open);
                require(setup.geometry.samples == samples &&
                            setup.geometry.validations == validations,
                        "capabilities/frames refuse before source or physics callbacks");
                setup.request.in(setup.world(setup.live, FRAME, 4096));
                if (repair) {
                    setup.request.planning(setup.plain());
                    refused(Status.UNSUPPORTED, setup::open);
                    setup.request.planning(setup.snapshotWorld(setup.snapshot));
                }
                setup.open();
                require(!repair || setup.snapshot.samples > 0,
                        "planning uses its own pose service");
                setup.drive(setup.admit(), setup.live.base,
                            new ExecutionDriver(42, WORLD, setup.start), false);
                require(setup.live.base.turns == 0,
                        "canonical changing-pose junction stays protected");
            }
        }
        try (var setup = new Setup(true, false, false)) {
            try {
                new World(WORLD, ZERO, setup.geometry,
                          Optional.of(new Binding(FRAME, setup.live, setup.live::sample, 4096)),
                          Optional.of(setup.snapshot::sample));
                throw new AssertionError("competing pose services accepted");
            } catch (IllegalArgumentException expected) {
            }
        }
    }
    private static OrientedFollowingContract.Host replaceLive(Setup setup) {
        var next = new Live();
        next.onObserve = () -> {
            refused(Status.REENTRANT, () -> setup.request.in(setup.plain()));
            refused(Status.REENTRANT, setup.request::close);
        };
        setup.request.in(setup.world(next, FRAME, 4096));
        return next.base; // The native callback scopes alone retain this Live wrapper.
    }
    private static void ownership() throws InterruptedException {
        try (var setup = new Setup(true, false, false)) {
            var selected = replaceLive(setup);
            setup.live.observeError = new IllegalStateException("retired live service");
            setup.live.poseError = setup.live.observeError;
            System.gc();
            setup.open();
            var failure = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    setup.request.in(setup.plain());
                } catch (Throwable problem) {
                    failure.set(problem);
                }
            });
            thread.start();
            thread.join();
            require(failure.get() instanceof PlanningException error &&
                        error.report().status() == Status.WRONG_THREAD &&
                        error.getCause() instanceof WrongThreadException,
                    "world setter is thread confined");
            setup.request.in(setup.plain());
            setup.request.close();
            setup.context.close();
            setup.drive(setup.admit(), selected, new ExecutionDriver(42, WORLD, setup.start), true);
        }
        try (var setup = new Setup(false, true, true)) {
            var replacement = new Snapshot();
            setup.request.planning(setup.snapshotWorld(replacement));
            setup.snapshot.error = new IllegalStateException("retired snapshot service");
            System.gc();
            setup.open();
            require(replacement.samples > 0 && setup.snapshot.samples == 0,
                    "only replacement snapshot is queried");
        }
    }
    private static void resources() {
        var controls = NativeAgentRequest.controls();
        long bytes = Math.max(controls.worldBytes(), controls.stateBytes());
        long callbackBytes = controls.followingWorldBytes();
        try (var setup = new Setup(false, false, false, bytes, callbackBytes, true)) {
            setup.open();
        }
        try (var setup = new Setup(false, false, false, bytes, callbackBytes, false)) {
            refused(Status.MEMORY_LIMIT,
                    () -> setup.request.in(setup.world(setup.live, FRAME, callbackBytes - 1)));
            try (var root = NavigationContextContract.profile(false)) {
                setup.request.usingProfile(root);
            }
            System.gc();
            setup.open();
            require(setup.geometry.validations > 0, "wire refusal keeps previous callback scope");
        }
        try (var setup = new Setup(false, false, false, bytes, callbackBytes, false)) {
            setup.request.planning(setup.snapshotWorld(setup.snapshot));
            require(setup.snapshot.samples == 0, "publishing a pose service never samples it");
            try (var shortWire = setup.context.agent(
                     42, new AgentPlanRequest.Limits(controls.worldBytes() - 1))) {
                refused(Status.MEMORY_LIMIT,
                        () -> shortWire.planning(setup.snapshotWorld(setup.snapshot)));
            }
            require(setup.snapshot.samples == 0, "short budget fails before any pose call");
        }
        try (var setup = new Setup(true, false, false, 4096, 4096, false)) {
            refused(Status.MEMORY_LIMIT, () -> setup.request.in(setup.world(setup.live, FRAME, 0)));
            refused(Status.WORK_LIMIT, () -> {
                setup.request.in(setup.world(setup.live, FRAME, 4096));
                setup.request.open(REQUEST, 0);
            });
        }
        for (boolean repair : new boolean[] {false, true}) {
            var sentinel = new IllegalStateException("pose service failure");
            try (var setup = new Setup(true, repair, true)) {
                if (repair)
                    setup.snapshot.error = sentinel;
                else
                    setup.live.poseError = sentinel;
                var failure = refused(Status.CALLBACK_FAILURE, setup::open);
                require(failure.getCause() == sentinel,
                        "planning pose failure keeps its Java cause");
            }
        }
        try (var setup = new Setup(false, false, false)) {
            setup.open();
            var admitted = setup.admit();
            var sentinel = new IllegalStateException("following observation failure");
            setup.live.observeError = sentinel;
            var execution = admitted.execution().orElseThrow();
            try {
                execution.propose(new ExecutionDriver(42, WORLD, setup.start).current, .125);
                throw new AssertionError("missing callback failure");
            } catch (ExecutionException failure) {
                require(failure.status() == Status.CALLBACK_FAILURE &&
                            failure.getCause() == sentinel,
                        "live cause preserved");
            }
            require(execution.report().authority() == Authority.FREE,
                    "callback failure before effect owns no motion");
        }
        System.out.println("world setup wire=" + bytes + " following controls=" + callbackBytes);
    }
    private static void journeys() {
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true})
                try (var setup = new Setup(flying, repair, false)) {
                    setup.open();
                    setup.drive(setup.admit(), setup.live.base,
                                new ExecutionDriver(42, WORLD, setup.start), true);
                    require(setup.live.base.turns > 0 && setup.live.base.interior &&
                                setup.live.base.poseSamples > 0,
                            "oriented callbacks and interior pose survive generated sources");
                }
    }
    private static void epochs() {
        try (var setup = new Setup(false, false, false)) {
            setup.live.stale = true;
            setup.open();
            var execution = setup.admit().execution().orElseThrow();
            var result =
                execution.propose(new ExecutionDriver(42, WORLD, setup.start).current, .125);
            require(result.command().isEmpty() && result.report().movement() == Status.STALE &&
                        result.report().authority() == Authority.FREE,
                    "stale observation publishes no command");
        }
        for (boolean repair : new boolean[] {false, true})
            try (var setup = new Setup(true, repair, false)) {
                setup.open();
                var admitted = setup.admit();
                var execution = admitted.execution().orElseThrow();
                var driver = new ExecutionDriver(42, WORLD, setup.start);
                for (int pending = 0; pending < 2; ++pending) {
                    var command = execution.propose(driver.current, .125).command().orElseThrow();
                    var applied = OrientedFollowingContract.apply(execution, driver, command);
                    var unknown =
                        new Receipt(command.execution(), command.sequence(), Disposition.UNKNOWN,
                                    Issue.NONE, Status.READY, Optional.empty());
                    var report = execution.acknowledge(unknown);
                    long effects = driver.effects;
                    require(report.authority() != Authority.FREE &&
                                execution.propose(driver.current, .125).command().isEmpty() &&
                                driver.effects == effects,
                            "unknown outcome retains authority without resubmission");
                    setup.request.close();
                    setup.requireAuthorityHeld();
                    execution.acknowledge(applied);
                }
                setup.drive(admitted, setup.live.base, driver, true);
            }
        try (var setup = new Setup(false, true, false)) {
            setup.open();
            var execution = setup.admit().execution().orElseThrow();
            var driver = new ExecutionDriver(42, WORLD, setup.start);
            for (int step = 0; step < 2; ++step) {
                var command = execution.propose(driver.current, .125).command().orElseThrow();
                execution.acknowledge(OrientedFollowingContract.apply(execution, driver, command));
            }
            execution.requestInterruption();
            var command = execution.propose(driver.current, .125).command().orElseThrow();
            require(command.kind() == MovementExecution.CommandKind.INTERRUPT,
                    "stop is explicitly requested");
            var applied = OrientedFollowingContract.apply(execution, driver, command);
            var report = execution.acknowledge(new Receipt(command.execution(), command.sequence(),
                                                           Disposition.UNKNOWN, Issue.NONE,
                                                           Status.READY, Optional.empty()));
            require(report.authority() != Authority.FREE, "unknown stop is not a release");
            setup.request.close();
            setup.requireAuthorityHeld();
            report = execution.acknowledge(applied);
            require(report.phase() == Phase.INTERRUPTED && report.authority() == Authority.FREE,
                    "applied observed stop releases the sole authority");
        }
    }
    private static SteeringProgram guideProgram() {
        var limits = new SteeringRecipe.Limits(128, 8192, 4096, 2048);
        try (var builder = SteeringProgram.builder(new SteeringProgram.Limits(
                 new SteeringGuard.Limits(1, 1, 1), 8192, 2, 8192, 8192, 8192, 32768));
             var first = SteeringRecipe.builder(limits)
                             .linear("rgn.seek")
                             .facing("rgn.face-target")
                             .build()
                             .recipe()
                             .orElseThrow();
             var last = SteeringRecipe.builder(limits)
                            .facing("rgn.match-angular-velocity")
                            .build()
                            .recipe()
                            .orElseThrow()) {
            return builder
                .when(SteeringGuard.test(new Steering.Condition(Steering.SupportCondition.PRESENT,
                                                                OptionalDouble.empty())),
                      first)
                .otherwise(last)
                .build()
                .program()
                .orElseThrow();
        }
    }

    private static final class GuideObservations implements PathFollowing.ProgramCallbacks {
        final Live host;
        final boolean stale;
        final int[] branches = new int[2];
        GuideObservations(Live host, boolean stale) {
            this.host = host;
            this.stale = stale;
        }
        @Override
        public Revision frame() {
            return FRAME;
        }
        @Override
        public PathFollowing.ProgramObservation acquire(PathFollowing.ProgramQuery query,
                                                        SteeringProgram.Acquisition selected) {
            require(selected.consume(1), "observation acquisition stays under the native grant");
            ++branches[Math.toIntExact(selected.branch())];
            var axes = selected.recipe();
            var observed = query.observed();
            var snapshot = host.base.observe(observed, selected.remainingWork()).snapshot();
            var facing = snapshot.facing();
            if (stale) {
                facing = new Steering.FacingObservation(
                    facing.forward(), facing.angularVelocity(),
                    new Steering.Epoch(FRAME, observed.time() - .125), facing.upHint());
            }
            boolean rate = axes.facing().orElseThrow().equals("rgn.match-angular-velocity");
            var value = new Steering.ExtendedComposition(
                new Steering.Composition(
                    new Steering.Target(query.guidePoint(), null), null, null, null,
                    new Steering.Facing(axes.facing().orElseThrow(), facing,
                                        rate ? null : new Vec3(0, 1, 0), null,
                                        rate ? null : snapshot.facingTarget(), null)),
                axes.linear().orElse(null), null, null,
                axes.linear().isPresent() ? OptionalDouble.of(3) : OptionalDouble.empty(), null,
                null, null,
                rate ? new Steering.AngularVelocityTarget(new Vec3(0, .25, 0), query.epoch())
                     : null,
                new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
            return new PathFollowing.ProgramObservation(SteeringProgram.Observation.ready(value),
                                                        observed.body(), observed.source(),
                                                        observed.version(), query.epoch());
        }
    }

    private static Admission admitProgram(Setup setup, GuideObservations observations) {
        var request = OrientedFollowingContract.admission(
            setup.repair ? setup.session.followingGuide().orElseThrow()
                         : setup.plan.followingGuide().orElseThrow());
        var source = new PathFollowing.Request(
            request.permissions(), request.policy(), request.execution(),
            request.maximumPermissionBytes(), request.maximumWireBytes(), request.work(),
            Optional.of(new PathFollowing.ProgramSource(observations, 8192)));
        return setup.repair ? setup.session.follow(source) : setup.plan.follow(source);
    }

    private static void unsupportedPose(Setup setup) {
        try {
            if (setup.repair) {
                try (var session = setup.request.openSession(REVISIONS, WORK)) {
                    var report = session.report();
                    for (int slice = 0; slice < 10000 && report.plan().status() == Status.PLANNING;
                         ++slice)
                        report = session.advance(64);
                    require(report.plan().status() == Status.UNSUPPORTED,
                            "missing pose service refuses session preparation " + report);
                }
            } else {
                try (var plan = setup.request.open(REQUEST, WORK)) {
                    var report = plan.report();
                    for (int slice = 0; slice < 10000 && report.status() == Status.PLANNING;
                         ++slice)
                        report = plan.advance(64);
                    require(report.status() == Status.UNSUPPORTED,
                            "missing pose service refuses plan preparation " + report);
                }
            }
        } catch (PlanningException failure) {
            require(failure.report().status() == Status.UNSUPPORTED,
                    "missing pose service refuses opening " + failure.report());
        }
    }

    private static void programFacing() {
        var choices = new int[2];
        for (boolean flying : new boolean[] {false, true})
            for (boolean repair : new boolean[] {false, true}) {
                try (var program = guideProgram();
                     var setup = new Setup(flying, repair, false, 4096, 4096, true, program)) {
                    program.close();
                    setup.open();
                    var observations = new GuideObservations(setup.live, false);
                    var admitted = admitProgram(setup, observations);
                    require(admitted.committed(), "admit program-facing native chain");
                    setup.drive(admitted, setup.live.base,
                                new ExecutionDriver(42, WORLD, setup.start), true);
                    require(setup.live.observations == 0,
                            "only the selected program acquires the facing observation");
                    for (int branch = 0; branch < choices.length; ++branch)
                        choices[branch] += observations.branches[branch];
                }
            }
        require(choices[0] > 0 && choices[1] > 0,
                "the native program executes translation/facing and facing-only recipes");
        for (boolean repair : new boolean[] {false, true}) {
            try (var program = guideProgram();
                 var setup = new Setup(false, repair, true, 4096, 4096, true, program)) {
                setup.request.in(setup.plain());
                unsupportedPose(setup);
                setup.request.in(setup.world(setup.live, FRAME, 4096));
                if (repair) {
                    setup.request.planning(setup.plain());
                    unsupportedPose(setup);
                    setup.request.planning(setup.snapshotWorld(setup.snapshot));
                }
                setup.open();
            }
        }
        try (var program = guideProgram();
             var setup = new Setup(false, false, false, 4096, 4096, true, program)) {
            setup.open();
            var admitted = admitProgram(setup, new GuideObservations(setup.live, true));
            require(admitted.committed(), "admit before a stale facing observation");
            var proposal = admitted.execution().orElseThrow().propose(
                new ExecutionDriver(42, WORLD, setup.start).current, .125);
            require(proposal.command().isEmpty() && proposal.report().movement() == Status.STALE &&
                        proposal.report().authority() == Authority.FREE &&
                        setup.live.base.turns == 0,
                    "a stale recipe pose is rejected before the host locomotion resolver");
        }
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "values" -> values();
        case "ownership" -> ownership();
        case "resources" -> resources();
        case "journeys" -> journeys();
        case "epochs" -> epochs();
        case "program-facing" -> programFacing();
        default -> throw new AssertionError("unknown category");
        }
        System.out.println("PASS oriented context " + category);
    }
}
