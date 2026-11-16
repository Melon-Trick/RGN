// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.OptionalLong;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.avoidance.AvoidanceSnapshot.Actor;
import rgn.motion.avoidance.AvoidanceSnapshot.Metadata;
import rgn.motion.avoidance.AvoidanceSnapshot.Separation;
import rgn.motion.avoidance.AvoidanceSnapshot;
import rgn.motion.following.OrientedFollowing.PoseSampler;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.CompositionSettings;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.Settings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase.Boundary;
import rgn.motion.steering.SteeringPhase.Coverage;
import rgn.motion.steering.SteeringPhase.LocalAvoidance;
import rgn.motion.steering.SteeringPhase.ProfileLimits;
import rgn.motion.steering.SteeringPhase.ProfileNextPhase;
import rgn.motion.steering.SteeringPhase.ProfileRequest;
import rgn.motion.steering.SteeringPhase.World;
import rgn.motion.steering.SteeringPhase;
import rgn.movement.Contact;
import rgn.movement.CubicMovement;
import rgn.movement.EndpointSupport;
import rgn.movement.MovementMetric;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.configuration.NavigationSections.Checks;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.configuration.NavigationSections.SteeringSettings;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.Revision;
import rgn.support.Status;

public final class ProfileSteeringContract {
    static final long PROFILE_INPUT_BYTES = 8192;
    private static final Revision WORLD = new Revision(190, 1), FRAME = new Revision(191, 1),
                                  EXECUTION = new Revision(192, 1);
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final String KEY = "host.movement.long-key-for-phase-model";
    static final ProfileLimits LIMITS = new ProfileLimits(65536, 8, 64, 65536, 32768);
    private static final ExtendedComposition INTENT = new ExtendedComposition(
        new Composition(new Target(new Vec3(8, 0, 0), null), null, null, null, null), "rgn.seek",
        null, null, OptionalDouble.empty(), null, null, null, null,
        new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
    private ProfileSteeringContract() {
    }

    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        GroundPlanner.load(Path.of(args[0]));
        selection();
        physics();
        resources();
        lifetime();
        continuation(false);
        continuation(true);
        System.out.println(
            "PASS profile steering: selection, physics, resources, lifetime, continuation");
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    static CubicMovement model(boolean ground) {
        return new CubicMovement(new Revision(3, 1), 12, 32, 8, 2, 8, 2, 1, 0, 0, MovementMetric.SPATIAL,
                        ground ? Contact.CONTINUOUS_SUPPORT : Contact.ENDPOINT_SUPPORT,
                        ground ? EndpointSupport.REQUIRED : EndpointSupport.FORBIDDEN);
    }
    static Settings steeringSettings(boolean pose) {
        return new Settings(3, 8, .1, 1, OptionalDouble.empty(), null, null, OptionalDouble.empty(),
                            pose ? new Steering.FacingSettings(2, 4, 8) : null);
    }
    static NavigationProfile profile(boolean ground, boolean avoiding, int neighbors,
                                             boolean pose) {
        var model = model(ground);
        var builder = ProfileRequestContract.builder()
                          .requestPolicy(SectionRequestContract.ALL)
                          .movements(List.of(new NavigationProfile.NamedMove(
                                         KEY, model, OptionalDouble.empty(), pose)),
                                     List.of(KEY));
        if (pose)
            builder.orientedFollowing(OrientedFollowingContract.fixedPosePolicy());
        try (var root = ProfileRequestContract.root(builder, PROFILE_INPUT_BYTES)) {
            var settings = steeringSettings(pose);
            var sections =
                NavigationSections.builder()
                    .checks(new Checks(65536, .001, .002))
                    .execution(new Execution(.01, .02, .003, .125, 65536))
                    .steering(new SteeringSettings(
                        settings, 4, 65536,
                        new CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()),
                        Optional.empty()));
            if (avoiding)
                sections.steeringAvoidance(
                    new Avoidance(FRAME, new OrientedFollowing.Avoidance(.01, neighbors, 24)));
            return root.forRequest(SectionRequestContract.navigation(false), sections.build(),
                                   SectionRequestContract.LIMITS);
        }
    }
    static Observation initial(boolean ground) {
        return new Observation(
            1, WORLD, 1, 0,
            new State(ZERO, ZERO, ground ? OptionalLong.of(8) : OptionalLong.empty(), 5),
            Optional.empty());
    }
    static ProfileRequest request(Observation observed, ProfileLimits limits,
                                          LocalAvoidance avoiding, PoseSampler pose) {
        return new ProfileRequest(new World(WORLD, FRAME, ZERO), EXECUTION, observed, KEY, .5,
                                  limits, INTENT, null, null, pose, avoiding);
    }
    static class Host implements SteeringPhase.Host {
        int resolves, validations, poseCalls;
        boolean blocked, endpointsOnly, changingPose;
        double speed;
        Runnable duringValidation;
        @Override
        public SteeringPhase.Endpoint resolve(SteeringPhase.Locomotion input, long availableWork) {
            require(availableWork > 0 && input.maximumSpeed() == 3, "resolved steering settings");
            ++resolves;
            var velocity = input.velocity().orElseThrow();
            speed = velocity.x();
            var before = input.observed().state();
            var p = before.position();
            var v = before.velocity();
            double dt = input.duration() / 2;
            return new SteeringPhase.Endpoint(
                Status.READY,
                new State(new Vec3(p.x() + (v.x() + velocity.x()) * dt,
                                   p.y() + (v.y() + velocity.y()) * dt,
                                   p.z() + (v.z() + velocity.z()) * dt),
                          velocity, before.support(),
                          changingPose ? before.hostState() + 1 : before.hostState()),
                1);
        }
        @Override
        public SteeringPhase.Proof validate(SteeringPhase.Locomotion input,
                                            MovementPhase phase,
                                            SteeringPhase.Trajectory trajectory,
                                            long availableWork) {
            ++validations;
            require(phase.model().equals(new Revision(3, 1)) &&
                        trajectory.sample(phase.duration() / 2).status() == Status.READY,
                    "the selected model and native trajectory reach the host validator");
            if (duringValidation != null)
                duringValidation.run();
            return new SteeringPhase.Proof(
                blocked ? Status.COLLISION : Status.READY, input.observed().source(),
                endpointsOnly ? Coverage.ENDPOINTS : Coverage.WHOLE_MOVEMENT, 1);
        }
        PoseSampler pose() {
            changingPose = true;
            return (query, time, available) -> {
                ++poseCalls;
                require(available > 0 && query.model().equals(new Revision(3, 1)),
                        "owned pose model identity");
                long state = time == 0                  ? query.initial().hostState()
                             : time == query.duration() ? query.terminal().hostState()
                                                        : 123;
                return new OrientedFollowing.PoseSample(Status.READY, state, 1);
            };
        }
    }
    static AvoidanceSnapshot snapshot(Observation observed, boolean neighbor,
                                              Revision world) {
        var source = new Metadata(world, new Revision(194, observed.version()), FRAME,
                                  new Bounds(new Vec3(-100, -100, -100), new Vec3(100, 100, 100)),
                                  observed.time(), observed.time());
        var self = new Actor(observed, box(observed.state().position()), true);
        var p = observed.state().position();
        var otherPosition = new Vec3(p.x() + 2.3, p.y(), p.z());
        var other =
            new Actor(new Observation(2, world, observed.version(), observed.time(),
                                      new State(otherPosition, ZERO, observed.state().support(), 5),
                                      Optional.empty()),
                      box(otherPosition), true);
        var built = AvoidanceSnapshot.build(
            source, neighbor ? List.of(self, other) : List.of(self), new Separation(.5, 3, .2, .01),
            new AvoidanceSnapshot.Projection(new Vec3(0, 0, 1), 1e-10, 1e-10, 1e-9),
            new AvoidanceSnapshot.Limits(32768, 1 << 20, 4, 2, 65536));
        require(built.status() == Status.READY, "bounded population");
        return built.snapshot().orElseThrow();
    }
    private static Bounds box(Vec3 p) {
        return new Bounds(new Vec3(p.x() - .1, p.y() - .1, p.z() - .1),
                          new Vec3(p.x() + .1, p.y() + .1, p.z() + .1));
    }
    private static SteeringPhase ready(SteeringPhase.Preparation prepared) {
        require(prepared.diagnostics().status() == Status.READY,
                "ready phase: " + prepared.diagnostics());
        return prepared.phase().orElseThrow();
    }
    private static void selection() {
        var host = new Host();
        var observed = initial(true);
        try (var profile = profile(true, false, 0, false)) {
            var input = request(observed, LIMITS, null, null);
            var wrong = new ProfileRequest(input.world(), EXECUTION, observed, "unselected", .5,
                                           LIMITS, INTENT, null, null, null, null);
            require(profile.prepareSteeringPhase(wrong, host).diagnostics().status() ==
                            Status.UNSUPPORTED &&
                        host.resolves == 0,
                    "a request cannot activate an unselected movement");
            try (var phase = ready(profile.prepareSteeringPhase(input, host))) {
                require(host.speed == 3 && phase.execution().report().authority() == Authority.FREE,
                        "configuration is applied before publishing an authority");
            }
            var settings = new CompositionSettings(OptionalDouble.of(.25), OptionalDouble.empty());
            var altered =
                new ExtendedComposition(INTENT.axes(), INTENT.linear(), null, null,
                                        OptionalDouble.empty(), null, null, null, null, settings);
            var changed = new ProfileRequest(input.world(), EXECUTION, observed, KEY, .5, LIMITS,
                                             altered, null, null, null, null);
            require(profile.prepareSteeringPhase(changed, host).diagnostics().status() ==
                            Status.INVALID &&
                        host.resolves == 1,
                    "intent cannot replace profile response settings");
            var condition =
                new Steering.Condition(Steering.SupportCondition.PRESENT, OptionalDouble.empty());
            var selection =
                new Steering.Selection(List.of(new Steering.Branch(condition, INTENT)), INTENT, 1);
            var selected = new ProfileRequest(input.world(), EXECUTION, observed, KEY, .5, LIMITS,
                                              null, selection, null, null, null);
            var prepared = profile.prepareSteeringPhase(selected, host);
            try (var phase = ready(prepared)) {
                require(prepared.diagnostics().branch().orElseThrow() == 0,
                        "native conditional selection");
            }
            var guards = SteeringGuard.selection(new SteeringGuard.Limits(1, 1, 1))
                             .when(SteeringGuard.test(condition), INTENT)
                             .otherwise(INTENT);
            var guarded = new ProfileRequest(input.world(), EXECUTION, observed, KEY, .5, LIMITS,
                                             null, null, guards, null, null);
            prepared = profile.prepareSteeringPhase(guarded, host);
            try (var phase = ready(prepared)) {
                require(prepared.diagnostics().branch().orElseThrow() == 0,
                        "native guard selection");
            }
        }
    }
    private static void physics() {
        for (boolean ground : List.of(true, false)) {
            var host = new Host();
            var observed = initial(ground);
            try (var profile = profile(ground, true, 4, false);
                 var population = snapshot(observed, true, WORLD)) {
                require(profile.prepareSteeringPhase(request(observed, LIMITS, null, null), host)
                                    .diagnostics()
                                    .status() == Status.MISSING_DATA &&
                            host.resolves == 0,
                        "configured avoidance requires observations");
                var avoidance = new LocalAvoidance(population, 0, true, null);
                var input = request(observed, LIMITS, avoidance, null);
                try (var phase = ready(profile.prepareSteeringPhase(input, host))) {
                    require(host.speed > 0 && host.speed < 3 && host.validations == 1,
                            "independent neighbor changes the physically admitted velocity");
                    drive(phase, observed, .5);
                    require(phase.execution().report().authority() == Authority.FREE &&
                                phase.execution()
                                        .report()
                                        .arrival()
                                        .orElseThrow()
                                        .state()
                                        .position()
                                        .x() > 0,
                            "ground and volume arrive from actual confirmed samples");
                }
                host.blocked = true;
                require(profile.prepareSteeringPhase(input, host).diagnostics().status() ==
                            Status.COLLISION,
                        "the projected velocity cannot bypass the body sweep");
                host.blocked = false;
                host.endpointsOnly = true;
                require(profile.prepareSteeringPhase(input, host).phase().isEmpty(),
                        "endpoint-only proof cannot certify a phase");
                var missingHull = new LocalAvoidance(population, 0, false, null);
                require(
                    profile.prepareSteeringPhase(request(observed, LIMITS, missingHull, null), host)
                            .diagnostics()
                            .status() == Status.UNSUPPORTED,
                    "hull attestation is explicit");
            }
        }
    }
    private static void resources() {
        var observed = initial(true);
        var host = new Host();
        try (var profile = profile(true, false, 0, false)) {
            for (var limit : List.of(new ProfileLimits(0, 8, 64, 65536, 32768),
                                     new ProfileLimits(65536, 8, 64, 65536, 0),
                                     new ProfileLimits(65536, 8, 4, 65536, 32768))) {
                var preparation =
                    profile.prepareSteeringPhase(request(observed, limit, null, null), host);
                require(preparation.phase().isEmpty() &&
                            preparation.diagnostics().status() != Status.READY &&
                            host.resolves == 0,
                        "bounded payload/key/work refuses before host queries");
            }
        }
        try (var profile = profile(true, true, 0, false);
             var population = snapshot(observed, true, WORLD)) {
            var prepared = profile.prepareSteeringPhase(
                request(observed, LIMITS, new LocalAvoidance(population, 0, true, null), null),
                host);
            require(prepared.phase().isEmpty() &&
                        prepared.diagnostics().status() == Status.MEMORY_LIMIT &&
                        host.resolves == 0,
                    "resolved neighbor quota is consumed by the local phase");
        }
    }
    private static void lifetime() throws InterruptedException {
        var observed = initial(true);
        var host = new Host();
        var profile = profile(true, false, 0, true);
        var input = request(observed, LIMITS, null, host.pose());
        var threadStatus = new AtomicReference<Status>();
        Thread worker = new Thread(() -> {
            try {
                profile.prepareSteeringPhase(input, host);
            } catch (NavigationPlan.PlanningException failure) {
                threadStatus.set(failure.report().status());
            }
        });
        worker.start();
        worker.join();
        require(threadStatus.get() == Status.WRONG_THREAD && host.resolves == 0,
                "profile thread confinement");
        var missingPose = profile.prepareSteeringPhase(request(observed, LIMITS, null, null), host);
        require(missingPose.phase().isEmpty() &&
                    missingPose.diagnostics().status() == Status.UNSUPPORTED,
                "changing host poses require an actual sampler");
        host.duringValidation = ()
            -> require(profile.prepareSteeringPhase(input, host).diagnostics().status() ==
                           Status.REENTRANT,
                       "a callback cannot recursively enter profile preparation");
        try (var phase = ready(profile.prepareSteeringPhase(input, host))) {
            profile.close();
            int before = host.poseCalls;
            drive(phase, observed, .5);
            require(host.poseCalls > before &&
                        phase.execution().report().authority() == Authority.FREE,
                    "pose upcall and model survive both preparation arena and profile closure");
        } finally {
            profile.close();
        }
    }
    private static void continuation(boolean decline) {
        var observed = initial(false);
        var host = new Host();
        var profile = profile(false, true, 4, false);
        var population = snapshot(observed, false, WORLD);
        var input = request(observed, LIMITS, new LocalAvoidance(population, 0, true, null), null);
        var retained = new Boundary(
            new Revision(193, 1),
            (permit, body, phase, path, available)
                -> new SteeringPhase.BoundaryProof(path.sample(phase.duration()).status(), 1));
        try (var phase = ready(profile.prepareSteeringPhase(input, host, retained))) {
            profile.close();
            population.close();
            var execution = phase.execution();
            var begin = execution.propose(observed, .125).command().orElseThrow();
            var next = new ProfileNextPhase(KEY, .5, INTENT, null, null, null);
            var pending = phase.continueProfilePhase(
                new SteeringPhase.Frontier(observed, FRAME, 32768), next, host);
            require(pending.diagnostics().status() == Status.ABSENT &&
                        pending.proposal().command().isEmpty(),
                    "pending effect refuses before population conversion");
            observed = new Observation(1, WORLD, 2, 0, observed.state(), Optional.of(EXECUTION));
            applied(execution, begin, observed);
            observed = advance(phase, observed, 4, true);
            var frontier = phase.frontier().value().orElseThrow();
            long before = frontier.remainingWork();
            try (var fresh = snapshot(observed, false, WORLD)) {
                next = new ProfileNextPhase(KEY, .5, INTENT, null, null,
                                            new LocalAvoidance(fresh, 0, true, null));
                var continued = phase.continueProfilePhase(frontier, next, host);
                require(continued.diagnostics().status() == Status.READY &&
                            continued.proposal().command().orElseThrow().kind() ==
                                CommandKind.TRANSITION &&
                            phase.execution().report().work() > 0,
                        "fresh population continues the same owner under the remaining grant");
                var transition = continued.proposal().command().orElseThrow();
                if (decline) {
                    declineTransition(execution, transition, observed, retained.permit());
                    return;
                }
                applied(execution, transition,
                        new Observation(1, WORLD, observed.version() + 1, observed.time(),
                                        observed.state(), Optional.of(EXECUTION)));
                observed = new Observation(1, WORLD, observed.version() + 1, observed.time(),
                                           observed.state(), Optional.of(EXECUTION));
                observed = advance(phase, observed, 4, false);
                require(execution.report().authority() == Authority.FREE &&
                            execution.report().arrival().isPresent() &&
                            execution.report().work() <= LIMITS.work() && before < LIMITS.work(),
                        "final receipt releases the original owner; no new work grant");
            }
        } finally {
            population.close();
            profile.close();
        }
    }
    private static void declineTransition(MovementExecution execution, Command transition,
                                          Observation observed, Revision permit) {
        var declined = execution.acknowledge(
            new Receipt(transition.execution(), transition.sequence(), Disposition.DECLINED,
                        Issue.NONE, Status.READY, Optional.of(observed)));
        require(declined.pendingSequence() == 0 && declined.authority() == Authority.OWNED &&
                    declined.issue() == Issue.DECLINED,
                "a declined transition settles the effect and retains the first authority");
        execution.requestInterruption();
        var stop = execution.propose(observed, .125).command().orElseThrow();
        require(stop.kind() == CommandKind.INTERRUPT &&
                    stop.steeringBoundary().orElseThrow().equals(permit),
                "interruption still carries the original steering permit");
        var state = observed.state();
        applied(
            execution, stop,
            new Observation(observed.body(), observed.source(), observed.version() + 1, stop.end(),
                            new State(state.position(), ZERO, state.support(), state.hostState()),
                            Optional.empty()));
        var settled = execution.report();
        require(settled.authority() == Authority.FREE && settled.phase() == Phase.INTERRUPTED,
                "the observed stop releases the original authority");
    }

    private static void drive(SteeringPhase phase, Observation observed, double duration) {
        var execution = phase.execution();
        var begin = execution.propose(observed, .125).command().orElseThrow();
        observed = new Observation(observed.body(), WORLD, observed.version() + 1, observed.time(),
                                   observed.state(), Optional.of(EXECUTION));
        applied(execution, begin, observed);
        advance(phase, observed, (int)(duration / .125), false);
    }
    private static Observation advance(SteeringPhase phase, Observation observed, int ticks,
                                       boolean retained) {
        var execution = phase.execution();
        for (int i = 0; i < ticks; ++i) {
            var command = execution.propose(observed, .125).command().orElseThrow();
            require(command.kind() == CommandKind.ADVANCE, "only the existing authority advances");
            var refs =
                execution.samplePending(command.sequence(), WORLD, 256).references().orElseThrow();
            var end = refs.end();
            // This observed error exceeds checks=.001 but stays within execution=.01.
            // It must be judged by the immutable execution settings, never preparation settings.
            var position = end.position();
            if (i + 1 == ticks && !retained)
                position = new Vec3(position.x() + .005, position.y(), position.z());
            var state =
                new State(position, end.velocity(), observed.state().support(), end.hostState());
            boolean owned = i + 1 < ticks || retained;
            observed = new Observation(1, WORLD, observed.version() + 1,
                                       observed.time() + command.end() - command.begin(), state,
                                       owned ? Optional.of(EXECUTION) : Optional.empty());
            applied(execution, command, observed);
        }
        return observed;
    }
    private static void applied(MovementExecution execution, Command command, Observation observed) {
        execution.acknowledge(new Receipt(command.execution(), command.sequence(),
                                          Disposition.APPLIED, Issue.NONE, Status.READY,
                                          Optional.of(observed), Optional.empty(), Optional.empty(),
                                          Optional.empty(), command.steeringBoundary()));
    }
}
