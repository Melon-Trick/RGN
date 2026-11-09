// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.reflect.Proxy;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.steering.Steering.Composition;
import rgn.motion.steering.Steering.Drive;
import rgn.motion.steering.Steering.Epoch;
import rgn.motion.steering.Steering.ExtendedComposition;
import rgn.motion.steering.Steering.SpringSettings;
import rgn.motion.steering.Steering.Target;
import rgn.motion.steering.Steering.TargetMotion;
import rgn.motion.steering.Steering.TimeModel;
import rgn.motion.steering.Steering.Velocity;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringPhase.Boundary;
import rgn.motion.steering.SteeringPhase.Continuation;
import rgn.motion.steering.SteeringPhase.CubicModel;
import rgn.motion.steering.SteeringPhase.Frontier;
import rgn.motion.steering.SteeringPhase.NextPhase;
import rgn.motion.steering.SteeringPhase.ProfileLimits;
import rgn.motion.steering.SteeringPhase.ProfileNextPhase;
import rgn.motion.steering.SteeringPhase.ProfileRequest;
import rgn.motion.steering.SteeringPhase.Request;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringRecipe;
import rgn.movement.MovementPhase;
import rgn.movement.Observation;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.Command;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.Disposition;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.execution.MovementExecution.Issue;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.MovementExecution.Receipt;
import rgn.navigation.ground.GroundPlanner;
import rgn.support.Revision;
import rgn.support.Status;

public final class SteeringRecipePhaseContract {
    private static final SteeringRecipe.Limits SETUP =
        new SteeringRecipe.Limits(128, 8192, 4096, 2048);
    private static final ProfileLimits LIMITS = new ProfileLimits(65536, 64, 64, 65536, 32768);
    private static final double STEP = .125, ERROR = 1e-10;
    private SteeringRecipePhaseContract() {}
    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        GroundPlanner.load(Path.of(args[0]));
        physics();
        validity();
        ownership();
        resources();
        continuation();
        System.out.println(
            "PASS recipe phases: physics, validity, ownership, resources, continuation");
    }
    private static SteeringRecipe recipe(String key, boolean drive) {
        var builder = SteeringRecipe.builder(SETUP);
        return (drive ? builder.drive(key) : builder.linear(key)).build().recipe().orElseThrow();
    }
    private static ProfileRequest request(boolean ground, ProfileLimits limits) {
        var base = ProfileSteeringContract.request(
            ProfileSteeringContract.initial(ground), limits, null, null);
        var axes = base.composition().axes();
        var target = new Target(new Vec3(8, ground ? 0 : 4, ground ? 0 : 3), null);
        var observations = new ExtendedComposition(new Composition(target, null, null, null, null),
            null, null, null, OptionalDouble.empty(), null, null, null, null,
            base.composition().settings());
        return new ProfileRequest(base.world(), base.execution(), base.observed(), base.movement(),
            base.duration(), limits, observations, null, null, null, null);
    }
    private static ProfileRequest withIntent(
        ProfileRequest request, ExtendedComposition composition) {
        return new ProfileRequest(request.world(), request.execution(), request.observed(),
            request.movement(), request.duration(), request.limits(), composition, null, null, null,
            null);
    }
    private static Request standalone(boolean ground) {
        var input = request(ground, LIMITS);
        return new Request(input.world(), input.observed().body(), input.execution(),
            new Revision(197, 1), input.observed(), input.duration(),
            ProfileSteeringContract.steeringSettings(false),
            new Steering.Limits(4, 64, 65536, 65536, 0, 32768),
            new SteeringPhase.PhysicalLimits(.01, .02, .003, STEP, 65536, 65536, 65536),
            new CubicModel(ProfileSteeringContract.model(ground), OptionalDouble.empty()),
            input.composition());
    }
    private static final class Host extends ProfileSteeringContract.Host {
        Bounds obstacle;
        boolean endpointsFree;
        @Override
        public SteeringPhase.Proof validate(SteeringPhase.Locomotion input, MovementPhase phase,
            SteeringPhase.Trajectory path, long work) {
            var proof = super.validate(input, phase, path, work);
            if (proof.status() != Status.READY || obstacle == null)
                return proof;
            // Fixture geometry: a body with radius .1 on each world axis.
            // The conservative whole-interval trajectory bounds include all
            // translations, so this test never certifies just sampled endpoints.
            final double radius = .1;
            var before = path.sample(0).value().orElseThrow().position();
            var after = path.sample(phase.duration()).value().orElseThrow().position();
            endpointsFree = !intersects(new Bounds(before, before), obstacle, radius)
                && !intersects(new Bounds(after, after), obstacle, radius);
            var swept = path.bounds(0, phase.duration()).value().orElseThrow();
            return new SteeringPhase.Proof(
                intersects(swept, obstacle, radius) ? Status.COLLISION : Status.READY,
                input.observed().source(), SteeringPhase.Coverage.WHOLE_MOVEMENT, 1);
        }
    }
    private static boolean intersects(Bounds a, Bounds b, double r) {
        return a.minimum().x() - r <= b.maximum().x() && a.maximum().x() + r >= b.minimum().x()
            && a.minimum().y() - r <= b.maximum().y() && a.maximum().y() + r >= b.minimum().y()
            && a.minimum().z() - r <= b.maximum().z() && a.maximum().z() + r >= b.minimum().z();
    }
    private static SteeringPhase ready(SteeringPhase.Preparation prepared) {
        require(prepared.diagnostics().status() == Status.READY,
            "ready phase " + prepared.diagnostics());
        return prepared.phase().orElseThrow();
    }
    private static void apply(SteeringPhase phase, ExecutionDriver driver, Command command) {
        var receipt = driver.apply(command, ExecutionDriver.references(phase.execution(), command));
        phase.execution().acknowledge(new Receipt(receipt.execution(), receipt.sequence(),
            receipt.disposition(), receipt.issue(), receipt.movement(), receipt.observation(),
            receipt.regionalRevision(), receipt.regionalContinuation(), command.coordination(),
            command.steeringBoundary()));
    }
    private static void drive(SteeringPhase phase, ExecutionDriver driver, boolean retained) {
        int effects = 0;
        while (effects++ < 16) {
            if (retained && phase.frontier().status() == Status.READY)
                return;
            if (!retained && phase.execution().report().authority() == Authority.FREE
                && phase.execution().report().arrival().isPresent())
                return;
            var proposal = phase.execution().propose(driver.current, STEP);
            var command = proposal.command().orElseThrow();
            require(command.kind() == CommandKind.BEGIN || command.kind() == CommandKind.ADVANCE,
                "ordinary physical phase effects");
            apply(phase, driver, command);
        }
        throw new AssertionError("bounded phase did not finish");
    }
    private static void arrival(SteeringPhase phase, ExecutionDriver driver, boolean ground) {
        var reported = phase.execution().report().arrival().orElseThrow();
        require(reported.equals(driver.current) && reported.owner().isEmpty()
                && reported.state().position().x() > 0 && driver.effects > 1,
            "independently integrated arrival");
        require(ground ? Math.abs(reported.state().position().y()) < ERROR
                       : reported.state().position().y() > 0 && reported.state().position().z() > 0,
            "ground plane and actual three-axis volume motion");
    }
    private static void physics() {
        for (boolean ground : List.of(true, false)) {
            var input = request(ground, LIMITS);
            var host = new Host();
            try (var profile = ProfileSteeringContract.profile(ground, false, 0, false);
                var selected = recipe("rgn.seek", false);
                var phase = ready(profile.prepareSteeringPhase(selected, input, host))) {
                var driver = new ExecutionDriver(
                    input.observed().body(), input.world().source(), input.observed().state());
                drive(phase, driver, false);
                arrival(phase, driver, ground);
            }
            try (var selected = recipe("rgn.seek", false);
                var phase = ready(selected.preparePhase(standalone(ground), new Host()))) {
                var driver = new ExecutionDriver(
                    input.observed().body(), input.world().source(), input.observed().state());
                drive(phase, driver, false);
                arrival(phase, driver, ground);
            }
        }
        for (boolean ground : List.of(true, false)) {
            // This avoidance fixture uses its declared velocity plane in either domain.
            var observed = ProfileSteeringContract.initial(ground);
            var host = new Host();
            var profile = ProfileSteeringContract.profile(ground, true, 4, false);
            var population = ProfileSteeringContract.snapshot(observed, true, observed.source());
            var selected = recipe("rgn.seek", false);
            var baseInput = ProfileSteeringContract.request(observed, LIMITS,
                new SteeringPhase.LocalAvoidance(population, 0, true, null), null);
            var old = baseInput.composition();
            var noKey = new ExtendedComposition(old.axes(), null, null, null,
                OptionalDouble.empty(), null, null, null, null, old.settings());
            var input = new ProfileRequest(baseInput.world(), baseInput.execution(), observed,
                baseInput.movement(), baseInput.duration(), LIMITS, noKey, null, null, null,
                baseInput.avoidance());
            try (var phase = ready(profile.prepareSteeringPhase(selected, input, host))) {
                require(host.speed > 0 && host.speed < 3,
                    "resolved avoidance changes recipe preference");
                selected.close();
                profile.close();
                population.close();
                var driver =
                    new ExecutionDriver(observed.body(), observed.source(), observed.state());
                drive(phase, driver, false);
                require(phase.execution().report().authority() == Authority.FREE
                        && phase.execution().report().arrival().orElseThrow().equals(
                            driver.current),
                    "snapshot closure does not invalidate the owned physical phase");
            } finally {
                selected.close();
                profile.close();
                population.close();
            }
        }
        var base = standalone(true);
        var old = base.composition();
        var target = new Target(old.axes().target().position(),
            new TargetMotion(new Vec3(0, 0, 0), base.world().frame(), new Revision(199, 1), 0, 0,
                TimeModel.INSTANTANEOUS));
        var input = new Request(base.world(), base.body(), base.execution(), base.configuration(),
            base.observed(), base.duration(), base.steering(), base.limits(), base.physical(),
            base.model(),
            new ExtendedComposition(new Composition(target, null, null, null, null), null, null,
                null, OptionalDouble.empty(), null, null, null, null, old.settings()))
                        .withSpring(new SpringSettings(4, 4, .5, OptionalDouble.empty()));
        try (var selected = recipe("rgn.spring", false);
            var phase = ready(selected.preparePhase(input, new Host()))) {
            var driver =
                new ExecutionDriver(input.body(), input.world().source(), input.observed().state());
            drive(phase, driver, false);
            arrival(phase, driver, true);
        }
    }
    private static void validity() {
        for (boolean ground : List.of(true, false)) {
            var input = request(ground, LIMITS);
            var host = new Host();
            try (var profile = ProfileSteeringContract.profile(ground, false, 0, false);
                var selected = recipe("rgn.seek", false)) {
                host.obstacle = new Bounds(new Vec3(.3, -1, -1), new Vec3(.35, 1, 1));
                var blocked = profile.prepareSteeringPhase(selected, input, host);
                require(blocked.diagnostics().status() == Status.COLLISION
                        && blocked.phase().isEmpty() && host.endpointsFree,
                    "interior sweep refuses despite free endpoints");
                host.obstacle = null;
                var original = input.composition();
                var conflict = new ExtendedComposition(original.axes(), "rgn.flee", null, null,
                    OptionalDouble.empty(), null, null, null, null, original.settings());
                int before = host.resolves;
                require(profile.prepareSteeringPhase(selected, withIntent(input, conflict), host)
                                .diagnostics()
                                .status()
                            == Status.INVALID
                        && host.resolves == before,
                    "conflicting key refuses before locomotion");
                var wrong = new ProfileRequest(input.world(), input.execution(), input.observed(),
                    "unselected", input.duration(), LIMITS, original, null, null, null, null);
                require(profile.prepareSteeringPhase(selected, wrong, host).diagnostics().status()
                            == Status.UNSUPPORTED
                        && host.resolves == before,
                    "recipe cannot enable a movement");
            }
            try (var profile = ProfileSteeringContract.profile(ground, false, 0, false);
                var selected = recipe("rgn.move-velocity", true)) {
                var observed = input.observed();
                var later = new Observation(observed.body(), observed.source(), observed.version(),
                    1, observed.state(), observed.owner());
                var stale = new ProfileRequest(input.world(), input.execution(), later,
                    input.movement(), .5, LIMITS, velocityIntent(input, 0), null, null, null, null);
                int before = host.resolves;
                var result = profile.prepareSteeringPhase(selected, stale, host);
                require(result.diagnostics().status() == Status.STALE && result.phase().isEmpty()
                        && host.resolves == before,
                    "stale observation is not refreshed by recipe binding");
            }
            staleContinuation(ground);
        }
    }
    private static void staleContinuation(boolean ground) {
        var input = request(ground, LIMITS);
        var host = new Host();
        var boundary = new Boundary(new Revision(198, 1),
            (permit, body, phase, path, available)
                -> new SteeringPhase.BoundaryProof(path.bounds(0, phase.duration()).status(), 1));
        try (var profile = ProfileSteeringContract.profile(ground, false, 0, false);
            var selected = recipe("rgn.seek", false);
            var nextRecipe = recipe("rgn.move-velocity", true);
            var phase = ready(profile.prepareSteeringPhase(selected, input, host, boundary))) {
            var driver = new ExecutionDriver(
                input.observed().body(), input.world().source(), input.observed().state());
            drive(phase, driver, true);
            var frontier = phase.frontier().value().orElseThrow();
            var next = new ProfileNextPhase(
                input.movement(), .5, velocityIntent(input, 0), null, null, null);
            var result = phase.continueProfilePhase(nextRecipe, frontier, next, host);
            require(result.diagnostics().status() == Status.STALE
                    && result.proposal().command().isEmpty()
                    && phase.frontier().status() == Status.ABSENT
                    && phase.execution().report().authority() == Authority.OWNED,
                "physical failure requires stop, never an implicit retry");
            phase.execution().requestInterruption();
            var stop = phase.execution().propose(driver.current, STEP).command().orElseThrow();
            require(
                stop.kind() == CommandKind.INTERRUPT, "explicit stop after failed continuation");
            apply(phase, driver, stop);
            require(phase.execution().report().authority() == Authority.FREE
                    && phase.execution().report().phase() == Phase.INTERRUPTED
                    && driver.current.state().velocity().equals(new Vec3(0, 0, 0)),
                "independent braking receipt releases the existing authority");
        }
    }
    private static void ownership() {
        var input = request(true, LIMITS);
        // A Java implementation cannot manufacture the native recipe capability.
        var foreign = (SteeringRecipe) Proxy.newProxyInstance(SteeringRecipe.class.getClassLoader(),
            new Class<?>[] {SteeringRecipe.class}, (proxy, method, arguments) -> {
                throw new AssertionError("foreign recipe method reached: " + method);
            });
        var foreignHost = new Host();
        try (var profile = ProfileSteeringContract.profile(true, false, 0, false)) {
            try {
                profile.prepareSteeringPhase(foreign, input, foreignHost);
                throw new AssertionError("foreign recipe accepted");
            } catch (IllegalArgumentException expected) {
                require(foreignHost.resolves == 0,
                    "foreign recipe refused before physical callbacks/publication");
            }
        }

        var host = new Host();
        var profile = ProfileSteeringContract.profile(true, false, 0, false);
        var selected = recipe("rgn.seek", false);
        host.duringValidation = () -> {
            try {
                selected.close();
                throw new AssertionError("callback closed recipe");
            } catch (ExecutionException refused) {
                require(refused.status() == Status.REENTRANT, "reentrant close");
            }
            require(profile.prepareSteeringPhase(selected, input, host).diagnostics().status()
                    == Status.REENTRANT,
                "nested preparation refuses without another authority");
        };
        try (var phase = ready(profile.prepareSteeringPhase(selected, input, host))) {
            selected.close();
            profile.close();
            var driver = new ExecutionDriver(
                input.observed().body(), input.world().source(), input.observed().state());
            drive(phase, driver, false);
            arrival(phase, driver, true);
        } finally {
            selected.close();
            profile.close();
        }
    }
    private static void resources() {
        var input = request(true, LIMITS);
        var host = new Host();
        try (var profile = ProfileSteeringContract.profile(true, false, 0, false);
            var selected = recipe("rgn.seek", false)) {
            long work;
            try (var phase = ready(profile.prepareSteeringPhase(selected, input, host))) {
                work = phase.execution().report().work();
            }
            var exactLimits = new ProfileLimits(65536, 64, 64, 65536, work);
            try (var phase = ready(
                     profile.prepareSteeringPhase(selected, request(true, exactLimits), host))) {
                require(phase.execution().report().work() == work, "exact single opening grant");
            }
            var less = new ProfileLimits(65536, 64, 64, 65536, work - 1);
            var refused = profile.prepareSteeringPhase(selected, request(true, less), host);
            require(
                refused.phase().isEmpty() && refused.diagnostics().status() == Status.WORK_LIMIT,
                "one less opening credit");
            var zero = new ProfileLimits(0, 64, 64, 65536, 32768);
            require(profile.prepareSteeringPhase(selected, request(true, zero), host)
                        .diagnostics()
                        .status()
                    == Status.MEMORY_LIMIT,
                "bounded Java wire");
            System.out.println("recipe physical opening work=" + work);
        }
    }
    private static ExtendedComposition velocityIntent(ProfileRequest input, double time) {
        var previous = input.composition();
        return new ExtendedComposition(previous.axes(), null, null,
            new Drive(
                null, new Epoch(input.world().frame(), time), new Velocity(new Vec3(1, 0, 0))),
            OptionalDouble.empty(), null, null, null, null, previous.settings());
    }
    private static Continuation continueNext(SteeringPhase phase, SteeringRecipe recipe,
        Frontier frontier, ProfileRequest input, ExtendedComposition intent, Host host,
        boolean ground, boolean profiled) {
        return profiled
            ? phase.continueProfilePhase(recipe, frontier,
                  new ProfileNextPhase(input.movement(), .5, intent, null, null, null), host)
            : phase.continuePhase(recipe, frontier,
                  new NextPhase(.5,
                      new CubicModel(ProfileSteeringContract.model(ground), OptionalDouble.empty()),
                      intent),
                  host);
    }
    private static void continuation() {
        for (boolean ground : List.of(true, false))
            for (boolean profiled : List.of(true, false)) {
                var input = request(ground, LIMITS);
                var host = new Host();
                var profile =
                    profiled ? ProfileSteeringContract.profile(ground, false, 0, false) : null;
                var selected = recipe("rgn.seek", false);
                var boundary = new Boundary(new Revision(198, 1),
                    (permit, body, phase, path, available)
                        -> new SteeringPhase.BoundaryProof(
                            path.bounds(0, phase.duration()).status(), 1));
                var prepared = profiled
                    ? profile.prepareSteeringPhase(selected, input, host, boundary)
                    : selected.preparePhase(standalone(ground), host, boundary);
                try (var phase = ready(prepared)) {
                    selected.close();
                    if (profile != null)
                        profile.close();
                    var driver = new ExecutionDriver(
                        input.observed().body(), input.world().source(), input.observed().state());
                    drive(phase, driver, true);
                    var frontier = phase.frontier().value().orElseThrow();
                    long before = frontier.remainingWork();
                    try (var nextRecipe = recipe("rgn.move-velocity", true)) {
                        var direct = velocityIntent(input, driver.current.time());
                        var conflict = new ExtendedComposition(direct.axes(), null, null,
                            new Drive("rgn.coast", direct.drive().epoch(), direct.drive().target()),
                            OptionalDouble.empty(), null, null, null, null, direct.settings());
                        int calls = host.resolves;
                        var failed = continueNext(
                            phase, nextRecipe, frontier, input, conflict, host, ground, profiled);
                        require(failed.diagnostics().status() == Status.INVALID
                                && failed.proposal().command().isEmpty() && host.resolves == calls
                                && phase.execution().report().authority() == Authority.OWNED,
                            "key preflight preserves the original frontier without effects");
                        var continued = continueNext(
                            phase, nextRecipe, frontier, input, direct, host, ground, profiled);
                        require(continued.diagnostics().status() == Status.READY,
                            "continued " + continued.diagnostics());
                        var transition = continued.proposal().command().orElseThrow();
                        require(transition.kind() == CommandKind.TRANSITION,
                            "same authority transition");
                        phase.execution().acknowledge(
                            new Receipt(transition.execution(), transition.sequence(),
                                Disposition.UNKNOWN, Issue.NONE, Status.READY, Optional.empty()));
                        require(continueNext(phase, nextRecipe, frontier, input, direct, host,
                                    ground, profiled)
                                    .diagnostics()
                                    .status()
                                == Status.ABSENT,
                            "unknown effect cannot cause another preparation");
                        apply(phase, driver, transition);
                        nextRecipe.close();
                        drive(phase, driver, false);
                        arrival(phase, driver, ground);
                        require(phase.execution().report().work() > LIMITS.work() - before
                                && phase.execution().report().work() <= LIMITS.work(),
                            "continuation uses original grant");
                    }
                } finally {
                    selected.close();
                    if (profile != null)
                        profile.close();
                }
            }
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
}
