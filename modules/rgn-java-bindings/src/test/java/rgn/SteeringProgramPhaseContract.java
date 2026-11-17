// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringPhase;
import rgn.motion.steering.SteeringPhase.Acquired;
import rgn.motion.steering.SteeringPhase.Boundary;
import rgn.motion.steering.SteeringPhase.CubicModel;
import rgn.motion.steering.SteeringPhase.NextPhase;
import rgn.motion.steering.SteeringPhase.ProfileLimits;
import rgn.motion.steering.SteeringPhase.ProfileNextPhase;
import rgn.motion.steering.SteeringPhase.Request;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.profile.NavigationProfile;
import rgn.support.Revision;
import rgn.support.Status;
import static rgn.SteeringRecipePhaseContract.apply;
import static rgn.SteeringRecipePhaseContract.arrival;
import static rgn.SteeringRecipePhaseContract.drive;
import static rgn.SteeringRecipePhaseContract.ready;
import static rgn.SteeringRecipePhaseContract.request;
import static rgn.SteeringRecipePhaseContract.standalone;

/** Public Java composition only. Geometry/integration reuse the physical recipe fixture. */
public final class SteeringProgramPhaseContract {
    private static final ProfileLimits LIMITS = new ProfileLimits(65536, 64, 64, 65536, 32768);
    private SteeringProgramPhaseContract() {}
    public static void main(String[] args) throws Exception {
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        GroundPlanner.load(Path.of(args[0]));
        realization();
        distanceContinuation();
        validity();
        ownership();
        resources();
        continuation();
        System.out.println(
            "PASS program phases: realization, validity, ownership, resources, continuation");
    }
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static SteeringProgram program() {
        return program(new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.of(.5)));
    }

    private static SteeringProgram program(Steering.Condition condition) {
        try (var builder = SteeringProgram.builder(new SteeringProgram.Limits(
                 new SteeringGuard.Limits(4, 8, 4), 8192, 4, 8192, 8192, 8192, 32768));
             var seek = SteeringRecipe.builder(new SteeringRecipe.Limits(128, 8192, 4096, 2048))
                            .linear("rgn.seek")
                            .build()
                            .recipe()
                            .orElseThrow();
             var arrive = SteeringRecipe.builder(new SteeringRecipe.Limits(128, 8192, 4096, 2048))
                              .linear("rgn.arrive")
                              .build()
                              .recipe()
                              .orElseThrow()) {
            return builder
                .when(SteeringGuard.test(condition), seek)
                .otherwise(arrive)
                .build()
                .program()
                .orElseThrow();
        }
    }
    private static NavigationProfile profile(boolean ground, SteeringProgram program) {
        var sections = NavigationSections.builder()
                           .checks(new NavigationSections.Checks(65536, .001, .002))
                           .execution(new NavigationSections.Execution(.01, .02, .003, .125, 65536))
                           .steering(new NavigationSections.SteeringSettings(
                               ProfileSteeringContract.steeringSettings(false), 4, 65536,
                               new Steering.CompositionSettings(OptionalDouble.empty(),
                                                                OptionalDouble.empty()),
                               Optional.empty()))
                           .steeringProgram(program)
                           .build();
        return ProfileRequestContract.root(
            ProfileRequestContract.builder()
                .movements(List.of(new NavigationProfile.NamedMove(
                               request(ground, LIMITS).movement(),
                               ProfileSteeringContract.model(ground), OptionalDouble.empty())),
                           List.of(request(ground, LIMITS).movement()))
                .configuration(sections, new NavigationProfile.ConfigurationLimits(128, 0, 0)),
            ProfileSteeringContract.PROFILE_INPUT_BYTES);
    }

    private static Acquired source(boolean ground, int[] calls) {
        return new Acquired(selected -> {
            ++calls[0];
            require(selected.recipe().linear().orElseThrow().equals(
                        selected.branch() == 0 ? "rgn.seek" : "rgn.arrive"),
                    "actual native selected axes");
            require(selected.consume(2), "host grant");
            return SteeringProgram.Observation.ready(request(ground, LIMITS).composition());
        });
    }
    private static SteeringPhase.Preparation
    prepare(SteeringProgram program, NavigationProfile profile, boolean ground, Acquired source,
            ProfileSteeringContract.Host host, Boundary boundary) {
        return profile == null
            ? program.preparePhase(standalone(ground).withIntent(source), host, boundary)
            : profile.prepareSteeringPhase(request(ground, LIMITS).withIntent(source), host,
                                           boundary);
    }
    private static ExecutionDriver driver(boolean ground) {
        var input = request(ground, LIMITS);
        return new ExecutionDriver(input.observed().body(), input.world().source(),
                                   input.observed().state());
    }
    private static void realization() {
        for (boolean ground : List.of(true, false))
            for (boolean profiled : List.of(true, false)) {
                var calls = new int[1];
                var host = new ProfileSteeringContract.Host();
                try (var program = program();
                     var profile = profiled ? profile(ground, program) : null) {
                    var prepared =
                        prepare(program, profile, ground, source(ground, calls), host, null);
                    require(prepared.diagnostics().branch().orElseThrow() == 0 && calls[0] == 1,
                            "one chosen acquisition");
                    try (var phase = ready(prepared)) {
                        program.close();
                        if (profile != null)
                            profile.close();
                        var driver = driver(ground);
                        drive(phase, driver, false);
                        arrival(phase, driver, ground);
                        require(host.resolves == 1 && host.validations > 0,
                                "same physical admission");
                    }
                }
            }
    }
    private static void validity() {
        try (var program = program()) {
            var host = new ProfileSteeringContract.Host();
            var missing = new Acquired(selected -> {
                require(selected.consume(3), "refusal spent");
                return SteeringProgram.Observation.refused(Status.MISSING_DATA,
                                                           Steering.Issue.MISSING_TARGET_MOTION);
            });
            var refused = program.preparePhase(standalone(true).withIntent(missing), host);
            require(refused.phase().isEmpty() &&
                        refused.diagnostics().status() == Status.UNSUPPORTED &&
                        refused.diagnostics().preference().orElseThrow().preference().status() ==
                            Status.MISSING_DATA &&
                        refused.diagnostics().branch().orElseThrow() == 0 &&
                        refused.diagnostics()
                            .preference()
                            .orElseThrow()
                            .preference()
                            .epoch()
                            .isEmpty() &&
                        host.resolves == 0,
                    "diagnostics before epoch: " + refused.diagnostics());
            var blocked = new ProfileSteeringContract.Host();
            blocked.blocked = true;
            var obstruction = program.preparePhase(
                standalone(true).withIntent(source(true, new int[1])), blocked);
            require(obstruction.phase().isEmpty() &&
                        obstruction.diagnostics().status() == Status.COLLISION,
                    "geometry still mandatory: " + obstruction.diagnostics());
            var invalidResponses = new SteeringPhase.ResponseSettings(null, OptionalDouble.of(-1),
                                                                      OptionalDouble.empty());
            require(program.preparePhase(standalone(true)
                                             .withIntent(source(true, new int[1]))
                                             .withResponses(invalidResponses),
                                         host)
                            .diagnostics()
                            .status() == Status.INVALID,
                    "fixed responses validated");
            var fixed = new SteeringPhase.ResponseSettings(null, OptionalDouble.of(.25),
                                                           OptionalDouble.of(.5));
            var spring = new Steering.SpringSettings(2, .5, 1, OptionalDouble.empty());
            var fixedRequest = standalone(true)
                                   .withIntent(source(true, new int[1]))
                                   .withResponses(fixed)
                                   .withSpring(spring);
            require(
                fixedRequest.responses().planeResponseTime().equals(fixed.planeResponseTime()) &&
                    fixedRequest.responses().rendezvousResponseTime().equals(
                        fixed.rendezvousResponseTime()),
                "withSpring preserves fixed responses");
            try (var phase = ready(program.preparePhase(fixedRequest, host))) {
            }
            var conflicting = new Acquired(selected -> {
                var direct = request(true, LIMITS).composition();
                return SteeringProgram.Observation.ready(new Steering.ExtendedComposition(
                    direct.axes(), null, null, null, OptionalDouble.empty(), null, null, null, null,
                    new Steering.CompositionSettings(OptionalDouble.of(.75),
                                                     OptionalDouble.empty())));
            });
            var mismatch = program.preparePhase(fixedRequest.withIntent(conflicting), host);
            require(mismatch.phase().isEmpty() &&
                        mismatch.diagnostics().preference().orElseThrow().preference().issue() ==
                            Steering.Issue.INVALID_SETTINGS,
                    "acquired response cannot replace fixed physics");
            var before = standalone(true);
            try {
                program.preparePhase(before, host);
                throw new AssertionError("direct observations accepted as programme query");
            } catch (IllegalArgumentException expected) {
            }
            try {
                SteeringPhase.prepare(before.withIntent(source(true, new int[1])), host);
                throw new AssertionError("missing native programme accepted");
            } catch (IllegalArgumentException expected) {
            }
        }
    }
    private static void ownership() {
        var scope = new SteeringProgram.Acquisition[1];
        try (var program = program()) {
            var host = new ProfileSteeringContract.Host();
            var acquired = new Acquired(selected -> {
                scope[0] = selected;
                try {
                    program.close();
                    throw new AssertionError("reentrant close");
                } catch (ExecutionException expected) {
                    require(expected.status() == Status.REENTRANT, "owner pinned before source");
                }
                var wrongThread = new boolean[1];
                var thread = new Thread(() -> {
                    try {
                        selected.recipe();
                    } catch (WrongThreadException expected) {
                        wrongThread[0] = true;
                    }
                });
                thread.start();
                try {
                    thread.join();
                } catch (InterruptedException interrupted) {
                    throw new AssertionError(interrupted);
                }
                require(wrongThread[0], "scoped acquisition thread");
                return SteeringProgram.Observation.ready(request(true, LIMITS).composition());
            });
            try (var phase =
                     ready(program.preparePhase(standalone(true).withIntent(acquired), host))) {
            }
            try {
                scope[0].recipe();
                throw new AssertionError("escaped scope");
            } catch (IllegalStateException expected) {
            }
            var sentinel = new IllegalStateException("source failure");
            try {
                program.preparePhase(standalone(true).withIntent(new Acquired(selected -> {
                    selected.consume(3);
                    throw sentinel;
                })),
                                     host);
                throw new AssertionError("upcall exception ignored");
            } catch (ExecutionException expected) {
                require(expected.status() == Status.CALLBACK_FAILURE &&
                            expected.getCause() == sentinel,
                        "contained source exception retained");
            }
        }
    }
    private static Request limits(Request input, long wire, long work) {
        var old = input.limits();
        return new Request(input.world(), input.body(), input.execution(), input.configuration(),
                           input.observed(), input.duration(), input.steering(),
                           new Steering.Limits(old.maximumTerms(), old.maximumKeyBytes(), wire,
                                               old.maximumConversionBytes(),
                                               old.maximumScratchBytes(), work),
                           input.physical(), input.model(), input.intent(), input.responses());
    }
    private static void resources() {
        try (var program = program(); var profile = profile(true, program)) {
            var host = new ProfileSteeringContract.Host();
            var source = source(true, new int[1]);
            var input = standalone(true).withIntent(source);
            long work, wire;
            var measured = program.preparePhase(input, host);
            try (var phase = ready(measured)) {
                work = phase.execution().report().work();
                wire = measured.diagnostics().preference().orElseThrow().preference().wireBytes();
            }
            try (var phase = ready(program.preparePhase(limits(input, wire, work), host))) {
                require(phase.execution().report().work() == work, "exact original opening grant");
            }
            require(
                program.preparePhase(limits(input, wire, work - 1), host).diagnostics().status() ==
                    Status.WORK_LIMIT,
                "one less native credit");
            require(
                program.preparePhase(limits(input, wire - 1, work), host).diagnostics().status() ==
                    Status.MEMORY_LIMIT,
                "one less wire byte");
            var profiled =
                profile.prepareSteeringPhase(request(true, LIMITS).withIntent(source), host);
            long profileWork, profileWire;
            try (var phase = ready(profiled)) {
                profileWork = phase.execution().report().work();
                profileWire =
                    profiled.diagnostics().preference().orElseThrow().preference().wireBytes();
            }
            var exact = new ProfileLimits(profileWire, 64, 64, 65536, profileWork);
            try (var phase = ready(
                     profile.prepareSteeringPhase(request(true, exact).withIntent(source), host))) {
            }
            var lessWork = new ProfileLimits(profileWire, 64, 64, 65536, profileWork - 1);
            require(profile.prepareSteeringPhase(request(true, lessWork).withIntent(source), host)
                            .diagnostics()
                            .status() == Status.WORK_LIMIT,
                    "profile one less native credit");
            var lessWire = new ProfileLimits(profileWire - 1, 64, 64, 65536, profileWork);
            require(profile.prepareSteeringPhase(request(true, lessWire).withIntent(source), host)
                            .diagnostics()
                            .status() == Status.MEMORY_LIMIT,
                    "profile one less wire byte");
            System.out.println("profile program physical opening work=" + profileWork +
                               " wire=" + profileWire);
            var zero = new ProfileLimits(0, 64, 64, 65536, 32768);
            require(profile.prepareSteeringPhase(request(true, zero).withIntent(source), host)
                            .diagnostics()
                            .status() == Status.MEMORY_LIMIT,
                    "profile wire quota");
            var overspend = new Acquired(selected -> {
                selected.consume(Long.MAX_VALUE);
                return SteeringProgram.Observation.ready(request(true, LIMITS).composition());
            });
            require(
                program.preparePhase(input.withIntent(overspend), host).diagnostics().status() ==
                    Status.WORK_LIMIT,
                "ignored host overdraw exhausts grant");
            System.out.println("program physical opening work=" + work + " wire=" + wire);
        }
    }
    private static Boundary boundary(long revision) {
        return new Boundary(new Revision(198, revision),
                            (permit, body, movement, trajectory, available)
                                -> new SteeringPhase.BoundaryProof(
                                    trajectory.bounds(0, movement.duration()).status(), 1));
    }
    private static SteeringPhase.Continuation next(SteeringPhase phase, boolean ground,
                                                   boolean profiled, Acquired source,
                                                   ProfileSteeringContract.Host host,
                                                   Boundary boundary) {
        var frontier = phase.frontier().value().orElseThrow();
        return profiled
            ? phase.continueProfilePhase(
                  frontier,
                  new ProfileNextPhase(request(ground, LIMITS).movement(), .5, source, null), host,
                  boundary)
            : phase.continuePhase(
                  frontier,
                  new NextPhase(
                      .5,
                      new CubicModel(ProfileSteeringContract.model(ground), OptionalDouble.empty()),
                      source),
                  host, boundary);
    }

    private static void distanceContinuation() {
        var condition = new Steering.Condition(Steering.SupportCondition.ANY, OptionalDouble.empty(),
                                               OptionalDouble.of(1.875));
        for (boolean ground : List.of(true, false)) {
            var calls = new int[1];
            var host = new ProfileSteeringContract.Host();
            var request = standalone(ground);
            var inputs = request.composition();
            var goal = inputs.axes().target().position().unit().orElseThrow().multiply(2);
            var frame = request.world().frame();
            var firstTarget = new SteeringGuard.Target(goal,
                new Steering.Epoch(frame, request.observed().time()));
            try (var program = program(condition);
                 var phase = ready(prepare(program, null, ground,
                     new Acquired(source(ground, calls).source(), firstTarget), host, boundary(1)))) {
                var driver = driver(ground);
                drive(phase, driver, true);
                var frontier = phase.frontier().value().orElseThrow();
                var current = frontier.observation();
                require(current.state().position().subtract(goal).length() < 1.875 && calls[0] == 1,
                        "movement brought the same reference inside the guard");
                var fresh = new SteeringGuard.Target(goal, new Steering.Epoch(frame, current.time()));
                var continued = next(phase, ground, false,
                    new Acquired(source(ground, calls).source(), fresh), host, boundary(2));
                var command = continued.proposal().command().orElseThrow();
                require(continued.diagnostics().status() == Status.READY &&
                            continued.diagnostics().branch().orElseThrow() == 0 && calls[0] == 2 &&
                            command.kind() == CommandKind.TRANSITION,
                        "fresh distance changes the branch under the same authority");
                apply(phase, driver, command);
                drive(phase, driver, true);
                int resolutions = host.resolves;
                var rejected = next(phase, ground, false,
                    new Acquired(source(ground, calls).source(), fresh), host, null);
                require(rejected.diagnostics().status() == Status.STALE &&
                            rejected.diagnostics().branch().isEmpty() &&
                            rejected.proposal().command().isEmpty() && calls[0] == 2 &&
                            host.resolves == resolutions &&
                            phase.execution().report().authority() == Authority.OWNED,
                        "an obsolete reference has no callback or physical effect");
                apply(phase, driver, phase.execution().propose(driver.current, .125).command().orElseThrow());
                require(phase.execution().report().authority() == Authority.FREE,
                        "only the stop receipt releases authority");
            }
        }
    }
    private static void continuation() {
        for (boolean ground : List.of(true, false))
            for (boolean profiled : List.of(true, false)) {
                var calls = new int[1];
                var host = new ProfileSteeringContract.Host();
                try (var program = program();
                     var profile = profiled ? profile(ground, program) : null;
                     var phase = ready(prepare(program, profile, ground, source(ground, calls),
                                               host, boundary(1)))) {
                    program.close();
                    if (profile != null)
                        profile.close();
                    var driver = driver(ground);
                    drive(phase, driver, true);
                    long remaining = phase.frontier().value().orElseThrow().remainingWork();
                    var continued =
                        next(phase, ground, profiled, source(ground, calls), host, boundary(2));
                    require(continued.diagnostics().status() == Status.READY &&
                                continued.diagnostics().branch().orElseThrow() == 1 &&
                                calls[0] == 2,
                            "fresh native branch after observed movement");
                    var transition = continued.proposal().command().orElseThrow();
                    require(transition.kind() == CommandKind.TRANSITION,
                            "same authority transition");
                    apply(phase, driver, transition);
                    drive(phase, driver, true);
                    require(phase.frontier().value().orElseThrow().remainingWork() < remaining,
                            "same retained grant");
                    var refused =
                        next(phase, ground, profiled, new Acquired(selected -> {
                                 selected.consume(2);
                                 return SteeringProgram.Observation.refused(
                                     Status.MISSING_DATA, Steering.Issue.MISSING_TARGET_MOTION);
                             }),
                             host, null);
                    require(refused.diagnostics().status() == Status.UNSUPPORTED &&
                                refused.diagnostics()
                                        .preference()
                                        .orElseThrow()
                                        .preference()
                                        .status() == Status.MISSING_DATA &&
                                refused.proposal().command().isEmpty() &&
                                phase.execution().report().interruptionRequested(),
                            "refusal requests interruption without implicit effect");
                    require(phase.execution().report().authority() == Authority.OWNED,
                            "refused preparation retains owner");
                    var stop =
                        phase.execution().propose(driver.current, .125).command().orElseThrow();
                    require(stop.kind() == CommandKind.INTERRUPT &&
                                phase.execution().report().authority() == Authority.UNKNOWN &&
                                phase.execution().report().pendingSequence() == stop.sequence(),
                            "explicit Stop before observed release: " + stop.kind() + " / " +
                                phase.execution().report());
                    apply(phase, driver, stop);
                    require(phase.execution().report().authority() == Authority.FREE,
                            "observed release");
                }
            }
    }
}
