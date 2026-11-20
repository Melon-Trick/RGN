// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import rgn.support.QueryContext;

import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.dsl.VolumeNavigation;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.ProfileFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.smoothing.SmoothingPass;
import rgn.motion.smoothing.SmoothingMode;
import rgn.movement.Contact;
import rgn.movement.HostMovementModel;
import rgn.movement.HostMovementModel.Callbacks;
import rgn.movement.MovementModel.Candidate;
import rgn.movement.HostMovementModel.Capabilities;
import rgn.movement.HostMovementModel.CubicReference;
import rgn.movement.HostMovementModel.Program;
import rgn.movement.MovementModel.Request;
import rgn.movement.HostMovementModel.Result;
import rgn.movement.MovementModel.Sample;
import rgn.movement.MovementPhase;
import rgn.movement.MovementValidator.Validation;
import rgn.movement.Observation;
import rgn.movement.State;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.NavigationSections.Section;
import rgn.navigation.configuration.NavigationSections;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution.Authority;
import rgn.navigation.execution.MovementExecution.CommandKind;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.NavigationRecovery;
import rgn.navigation.execution.NavigationRecovery.Continuation;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.profile.NavigationProfile.HostedMove;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest;
import rgn.support.Revision;
import rgn.support.Status;

public final class NaturalCubicContract {
    private static final double ERROR = 1e-6;
    private static final long WORK = 1 << 22;
    private static final Vec3 ZERO = new Vec3(0, 0, 0);
    private static final Revision HOST_MODEL = new Revision(3, 1);
    private static final long HOST_CUBIC_PROGRAM = 271;
    private static final PlanSmoothing.Natural NATURAL = new PlanSmoothing.Natural(4, ERROR);
    private static final PlanSmoothing.Limits LIMITS =
        new PlanSmoothing.Limits(2, 4096, 64, 32, 1, 4, 1 << 20, 1 << 20);
    private NaturalCubicContract() {}

    public static void main(String[] args) throws Exception {
        if (args.length == 2 && args[1].equals("adaptive")) {
            adaptive(VolumePlanner.load(Path.of(args[0])));
            return;
        }
        if (args.length == 2)
            BindingPackageContract.verifyPackage(args);
        var planner = VolumePlanner.load(Path.of(args[0]));
        mathematicsAndExecution(planner);
        refusals(planner);
        profiles();
        profileRealization();
        resources(planner);
        compositionAndBorrow(planner);
        invalidBorrow(planner);
        hostedReferences();
        hostedRetarget();
        System.out.println(
            "PASS natural cubic: mathematics/execution, refusals, profiles, resources, composition/borrow");
    }

    private static PlanSmoothing.Settings settings(List<PlanSmoothing.Strategy> passes,
                                                   PlanSmoothing.Limits limits) {
        return new PlanSmoothing.Settings(passes, limits, Optional.empty(), Optional.of(NATURAL));
    }
    private static PlanSmoothing.Settings natural() {
        return settings(List.of(PlanSmoothing.Strategy.NATURAL_CUBIC), LIMITS);
    }
    private static void adaptive(VolumePlanner planner) {
        var strategies = List.of(PlanSmoothing.Strategy.ADAPTIVE_OPTIMAL,
                                 PlanSmoothing.Strategy.ADAPTIVE_COMFORT,
                                 PlanSmoothing.Strategy.ADAPTIVE_BALANCED);
        var keys = List.of("rgn.auto-optimal", "rgn.auto-comfort", "rgn.auto-balanced");
        var parameters = settings(strategies.subList(0, 1), LIMITS).parameters();
        for (var mode : SmoothingMode.values()) {
            try (var builder = ProfileCompositionContract.builder(ProfileCompositionContract.settings())) {
                var profile = builder.smoothing(parameters);
                var selected = mode == SmoothingMode.OPTIMAL ? profile.mode() : profile.mode(mode);
                try (var parent = selected.end().resolve(new Revision(201, 1));
                     var child = parent.forRequest(MovementRequestContract.navigation(false),
                                                   NavigationSections.builder().build(),
                                                   SectionRequestContract.LIMITS)) {
                    var saved = child.sectionRequestReport().orElseThrow().configuration().orElseThrow();
                    require(saved.smoothing().orElseThrow().strategies()
                                .equals(List.of(keys.get(mode.ordinal()))),
                            "the Java DSL projects the chosen native mode: " + mode);
                }
            }
        }
        var all = new ArrayList<>(strategies);
        all.add(PlanSmoothing.Strategy.CUBIC_B_SPLINE);
        for (var strategy : all) {
            var options = settings(List.of(strategy), LIMITS);
            try (var plan = open(planner, new Host(), options)) {
                var original = phases(plan);
                var result = plan.smooth(input(plan, WORK));
                var actual = phases(plan);
                require(result.status() == Status.READY && result.committed() && result.attempts() > 0
                            && result.completedPasses() == 1
                            && original.getFirst().initial().equals(actual.getFirst().initial())
                            && original.getLast().terminal().equals(actual.getLast().terminal()),
                        "standalone native selection preserves protected states: " + strategy + " " + result);
                if (strategy == PlanSmoothing.Strategy.ADAPTIVE_COMFORT) {
                    require(result.changed(), "comfort selected the configured natural spline");
                    checkNatural(actual);
                }
            }
        }
        System.out.println("PASS typed adaptive smoothing, native modes, B-spline and natural comfort");
    }
    private static NavigationPlan open(VolumePlanner planner, Host host,
                                       PlanSmoothing.Settings settings) {
        var plan = planner.openWithSmoothing(
            VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL), host, settings);
        try {
            var report = plan.report();
            for (int i = 0; i < 256 && report.status() == Status.PLANNING; ++i)
                report = plan.advance(64);
            require(report.status() == Status.READY && report.phases() >= 3 &&
                        report.phases() <= LIMITS.maximumSpan(),
                    "bounded multi-phase free-space route: " + report);
            return plan;
        } catch (Throwable error) {
            plan.close();
            throw error;
        }
    }
    private static PlanSmoothing.Input input(NavigationPlan plan, long work) {
        var version = plan.smoothingRevision().orElseThrow();
        return new PlanSmoothing.Input(version, new Revision(8, 1),
                                       new Revision(version.identity(), version.revision() + 1),
                                       List.of(0L), List.of(), true, work, 4096);
    }
    private static List<MovementPhase> phases(NavigationPlan plan) {
        var result = new ArrayList<MovementPhase>();
        for (long i = 0; i < plan.report().phases(); ++i)
            result.add(plan.phase(i).orElseThrow());
        return List.copyOf(result);
    }
    private static Vec3 add(Vec3 a, Vec3 b) {
        return new Vec3(a.x() + b.x(), a.y() + b.y(), a.z() + b.z());
    }
    private static Vec3 scale(Vec3 a, double s) {
        return new Vec3(a.x() * s, a.y() * s, a.z() * s);
    }
    private static double norm(Vec3 a) { return Math.hypot(Math.hypot(a.x(), a.y()), a.z()); }
    // Independent Hermite endpoint formulas, evaluated from the published phases.
    private static Vec3 acceleration(MovementPhase p, boolean end) {
        var delta = add(p.terminal().position(), scale(p.initial().position(), -1));
        var first = p.initial().velocity();
        var last = p.terminal().velocity();
        double t = p.duration();
        return end ? add(scale(delta, -6 / (t * t)), scale(add(first, scale(last, 2)), 2 / t))
                   : add(scale(delta, 6 / (t * t)), scale(add(scale(first, 2), last), -2 / t));
    }
    private static void checkNatural(List<MovementPhase> curve) {
        require(norm(acceleration(curve.getFirst(), false)) <= ERROR,
                "natural initial acceleration");
        require(norm(acceleration(curve.getLast(), true)) <= ERROR,
                "natural terminal acceleration");
        for (int i = 1; i < curve.size(); ++i) {
            var previous = curve.get(i - 1);
            var next = curve.get(i);
            require(previous.terminal().equals(next.initial()), "full C0/C1 state join");
            require(norm(add(acceleration(previous, true), scale(acceleration(next, false), -1))) <=
                        ERROR,
                    "C2 physical-time join");
        }
    }

    private static final class HostedCubic implements Callbacks {
        @Override
        public Result<Program> predict(Request request, Vec3 gravity, QueryContext available) {
            return ExecutionDriver.modelResult(
                available, Status.READY,
                new Program(ZERO, ZERO, 1, 7, Contact.ENDPOINT_SUPPORT, HOST_CUBIC_PROGRAM), 1);
        }

        CubicReference reference(Candidate candidate) {
            require(candidate.phase().model().equals(HOST_MODEL) &&
                        candidate.phase().extension() == HOST_CUBIC_PROGRAM &&
                        candidate.priority() == 7 && candidate.body() == 42,
                    "capability sees the prepared program and its identity");
            var phase = candidate.phase();
            var displacement =
                add(phase.terminal().position(), scale(phase.initial().position(), -1));
            double third = phase.duration() / 3;
            return new CubicReference(ZERO, scale(phase.initial().velocity(), third),
                                      add(displacement, scale(phase.terminal().velocity(), -third)),
                                      displacement);
        }

        @Override
        public Result<Sample> sample(Candidate candidate, double elapsed, QueryContext available) {
            var phase = candidate.phase();
            double duration = phase.duration();
            double t = elapsed / duration;
            var start = phase.initial();
            var end = phase.terminal();
            var d = add(end.position(), scale(start.position(), -1));
            var a = add(scale(d, -2), scale(add(start.velocity(), end.velocity()), duration));
            var b =
                add(scale(d, 3), scale(add(scale(start.velocity(), 2), end.velocity()), -duration));
            var position =
                add(start.position(), add(scale(a, t * t * t),
                                          add(scale(b, t * t), scale(start.velocity(), elapsed))));
            var velocity = add(start.velocity(),
                               scale(add(scale(a, 3 * t * t), scale(b, 2 * t)), 1 / duration));
            var acceleration = scale(add(scale(a, 6 * t), scale(b, 2)), 1 / (duration * duration));
            // Use the exact endpoints of the same polynomial. Evaluation at
            // t=1 can otherwise cancel past a zero-width face of the hull.
            var state = elapsed == 0 ? start
                        : elapsed == duration
                            ? end
                            : new State(position, velocity, start.support(), start.hostState());
            return ExecutionDriver.modelResult(available, Status.READY,
                                               new Sample(state, acceleration, false), 1);
        }

        @Override
        public Result<Bounds> bounds(Candidate candidate, double begin, double end,
                                     QueryContext available) {
            // The full control hull conservatively encloses any subinterval.
            var curve = reference(candidate);
            var origin = candidate.phase().initial().position();
            var lower = origin;
            var upper = origin;
            for (var control : List.of(curve.first(), curve.second(), curve.end())) {
                var point = add(origin, control);
                lower = new Vec3(Math.min(lower.x(), point.x()), Math.min(lower.y(), point.y()),
                                 Math.min(lower.z(), point.z()));
                upper = new Vec3(Math.max(upper.x(), point.x()), Math.max(upper.y(), point.y()),
                                 Math.max(upper.z(), point.z()));
            }
            return ExecutionDriver.modelResult(available, Status.READY, new Bounds(lower, upper),
                                               1);
        }
    }

    private static NavigationContext hostedContext(VolumeRequest fixture, Host host) {
        var limits = fixture.limits();
        var setup = new NavigationContext.Volume(
            fixture.world(), fixture.domain(), fixture.variants(),
            new NavigationContext.VolumeSource(limits.sourceBytes(), limits.sourceScratchBytes(),
                                               limits.proposalsPerState()),
            new NavigationContext.GeometryLimits(
                limits.volumeTemporaryBytes(), limits.volumeRetainedBytes(), limits.volumeCells()));
        return NavigationContext.volume(
            setup, host::classify, new NavigationContext.Limits(1, 1, 1, 65536, WORK, 8192, 8192));
    }

    private static AgentPlanRequest hostedRequest(NavigationContext context, Host host,
                                                  VolumeRequest fixture, HostMovementModel model) {
        var recovery =
            new NavigationRecovery(Optional.of(new NavigationRecovery.DeviationLimits(.125, .125)),
                                   Continuation.STOP, Continuation.STOP, true);
        var settings = NavigationContextContract.chainSettings(WORK, 65536, 16, 8192);
        try (var builder = NavigationProfile.profile(settings);
             var profile =
                 builder
                     .movements(List.of(new HostedMove("host.cubic", model, 100, 2)),
                                List.of("host.cubic"))
                     .routing(fixture.settings().strategy())
                     .execution(fixture.settings().execution())
                     .limits(new NavigationProfile.Limits(1024, 2048, 1 << 22, 1 << 20, 1 << 20,
                                                          128, 1 << 20, 1 << 20, 65536))
                     .smoothing(natural())
                     .steering(ProfileCompositionContract.steeringSettings())
                     .end()
                     .following(new ProfileFollowing.Parameters(
                         1, 64, new ProfileFollowing.Limits(2, 4, 8, 3, 128, 65536, 65536),
                         Optional.empty()))
                     .linear("rgn.seek")
                     .weights(List.of(1., .5, 0.))
                     .guideRecovery(4)
                     .end()
                     .execution(new NavigationSections.Execution(ERROR, ERROR, ERROR, .125, 65536,
                                                                 Optional.of(recovery)))
                     .end()
                     .resolve(new Revision(201, 1))) {
            return context.agent(fixture.body(), new AgentPlanRequest.Limits(4096))
                .usingProfile(profile)
                .in(new AgentPlanRequest.World(fixture.world(), fixture.gravity(), host))
                .from(fixture.start())
                .goal(fixture.goal());
        } catch (PlanningException failure) {
            throw new AssertionError("hosted profile " + failure.compositionReport(), failure);
        }
    }

    private enum ReferenceResponse { ABSENT, EXACT, BAD_ENDPOINT, NONFINITE, THROWS }

    private static void hostedReferences() {
        var fixture = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        var host = new Host();
        var callbacks = new HostedCubic();
        try (var context = hostedContext(fixture, host)) {
            for (var response : ReferenceResponse.values()) {
                var calls = new int[1];
                var callbackFailure = new IllegalStateException("host reference failure");
                var capabilities =
                    response == ReferenceResponse.ABSENT
                        ? Capabilities.NONE
                        : new Capabilities(candidate -> {
                              ++calls[0];
                              require(candidate.source().equals(fixture.world()),
                                      "reference source revision");
                              var exact = callbacks.reference(candidate);
                              return switch (response) {
                                  case EXACT -> exact;
                                  case BAD_ENDPOINT ->
                                      new CubicReference(ZERO, exact.first(), exact.second(), ZERO);
                                  case NONFINITE ->
                                      new CubicReference(ZERO, new Vec3(Double.NaN, 0, 0),
                                                         exact.second(), exact.end());
                                  case THROWS -> throw callbackFailure;
                                  case ABSENT ->
                                      throw new AssertionError("no stub for absent capability");
                              };
                          }, null);
                try (var model =
                         HostMovementModel.create(HOST_MODEL, false, 4096, callbacks, capabilities);
                     var request = hostedRequest(context, host, fixture, model);
                     var plan = request.open(fixture.request(), WORK)) {
                    var report = NavigationContextContract.ready(plan);
                    require(report.phases() >= 2 && report.phases() <= LIMITS.maximumSpan(),
                            "hosted multi-phase path");
                    if (response == ReferenceResponse.THROWS) {
                        try {
                            plan.smooth(input(plan, WORK));
                            throw new AssertionError("expected a hosted reference failure");
                        } catch (IllegalStateException failure) {
                            require(failure.getCause() == callbackFailure,
                                    "smoothing preserves the original host failure");
                        }
                        require(calls[0] > 0 && plan.smoothingRevision().isEmpty() &&
                                    plan.phase(0).isEmpty(),
                                "callback failure withdraws the plan without exposing a new sequence");
                        continue;
                    }
                    var result = plan.smooth(input(plan, WORK));
                    require(result.status() == Status.READY && result.committed(),
                            "hosted smoothing " + result);
                    require(result.changed() == (response == ReferenceResponse.EXACT),
                            "hosted reference " + response);
                    require((calls[0] > 0) == (response != ReferenceResponse.ABSENT),
                            "capability dispatch " + response);
                    if (result.changed())
                        checkNatural(phases(plan));
                }
            }
        }
    }

    private enum RetargetResponse { PERMIT, REFUSE, THROWS }

    private static void hostedRetarget() {
        var fixture = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        var host = new Host();
        var callbacks = new HostedCubic();
        try (var context = hostedContext(fixture, host)) {
            for (var response : RetargetResponse.values()) {
                var requests = new ArrayList<Candidate>();
                var callbackFailure = new IllegalStateException("host retarget failure");
                var capabilities = new Capabilities(null, (active, elapsed, replacement) -> {
                    requests.add(replacement);
                    require(active.body() == fixture.body() &&
                                active.source().equals(fixture.world()) &&
                                replacement.source().equals(active.source()) &&
                                replacement.phase().model().equals(active.phase().model()) &&
                                replacement.phase().extension() == active.phase().extension() &&
                                replacement.phase().terminal().equals(active.phase().terminal()) &&
                                elapsed > 0 &&
                                replacement.phase().duration() ==
                                    active.phase().duration() - elapsed,
                            "candidate pair preserves program and deadline");
                    if (response == RetargetResponse.THROWS)
                        throw callbackFailure;
                    return response == RetargetResponse.PERMIT;
                });
                try (var model =
                         HostMovementModel.create(HOST_MODEL, false, 4096, callbacks, capabilities);
                     var request = hostedRequest(context, host, fixture, model);
                     var plan = request.open(fixture.request(), WORK)) {
                    NavigationContextContract.ready(plan);
                    driveRetarget(fixture, plan, response, requests, callbackFailure);
                }
            }
        }
    }

    private static void driveRetarget(VolumeRequest fixture, NavigationPlan plan,
                                      RetargetResponse response, List<Candidate> requests,
                                      IllegalStateException callbackFailure) {
        var guide = plan.followingGuide().orElseThrow();
        var executionRevision = new Revision(67, 1);
        var permissions =
            new PathFollowing.Permissions(guide, new Revision(65, 1), List.of(0L), List.of());
        var admission = plan.follow(new PathFollowing.Request(
            permissions, new Revision(66, 1), executionRevision, 65536, 4096, WORK));
        require(admission.committed(), "hosted following " + admission);
        var execution = admission.execution().orElseThrow();
        var driver = new ExecutionDriver(fixture.body(), fixture.world(), fixture.start());
        driver.acceptRetarget = true;
        var begin = execution.propose(driver.current, .125).command().orElseThrow();
        require(begin.kind() == CommandKind.BEGIN, "begin hosted phase");
        execution.acknowledge(driver.apply(begin, null));
        var step = execution.propose(driver.current, .125).command().orElseThrow();
        require(step.kind() == CommandKind.ADVANCE && !step.phaseFinal(),
                "advance inside hosted phase");
        execution.acknowledge(driver.apply(step, ExecutionDriver.references(execution, step)));

        var prior = driver.current;
        var state = prior.state();
        var displaced = new State(state.position(), add(state.velocity(), new Vec3(0, 0, .01)),
                                  state.support(), state.hostState());
        driver.current = new Observation(prior.body(), prior.source(), prior.version() + 1,
                                         prior.time(), displaced, prior.owner());
        MovementExecution.Proposal proposal = null;
        try {
            proposal = execution.propose(driver.current, .125);
            require(response != RetargetResponse.THROWS, "expected a hosted retarget failure");
        } catch (MovementExecution.ExecutionException failure) {
            require(response == RetargetResponse.THROWS &&
                        failure.status() == Status.CALLBACK_FAILURE &&
                        failure.getCause() == callbackFailure,
                    "retarget preserves the original host failure");
        }
        require(requests.size() == 1 && requests.getFirst().phase().initial().equals(displaced),
                "native recovery consults the model with the actual observed state: " + requests +
                    ", " + proposal);
        if (response != RetargetResponse.PERMIT) {
            var report = execution.report();
            require((proposal == null || proposal.command().isEmpty()) &&
                        report.authority() == Authority.OWNED && report.interruptionRequested(),
                    "model refusal retains authority " + report);
            var stop = execution.propose(driver.current, .125).command().orElseThrow();
            require(stop.kind() == CommandKind.INTERRUPT, "retarget refusal schedules a stop");
            require(execution.acknowledge(driver.apply(stop, null)).authority() == Authority.FREE,
                    "observed stop releases the original authority");
            return;
        }
        var replacement = proposal.command().orElseThrow();
        require(replacement.kind() == CommandKind.RETARGET &&
                    replacement.execution().equals(executionRevision) &&
                    replacement.phase().equals(requests.getFirst().phase()),
                "prepared suffix reaches the original authority");
        require(
            execution.acknowledge(driver.apply(replacement, null)).authority() == Authority.OWNED &&
                driver.current.state().equals(displaced) && driver.current.time() == prior.time(),
            "applied retarget preserves observed time, state and owner");
        var advance = execution.propose(driver.current, .125).command().orElseThrow();
        require(advance.kind() == CommandKind.ADVANCE && advance.begin() == 0 &&
                    advance.phase().equals(replacement.phase()),
                "advance starts the replacement local clock");
        execution.acknowledge(
            driver.apply(advance, ExecutionDriver.references(execution, advance)));
        execution.requestInterruption();
        var stop = execution.propose(driver.current, .125).command().orElseThrow();
        require(stop.kind() == CommandKind.INTERRUPT &&
                    execution.acknowledge(driver.apply(stop, null)).authority() == Authority.FREE,
                "the original owner releases after the stop receipt");
    }
    private static void mathematicsAndExecution(VolumePlanner planner) {
        var request = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        try (var plan = open(planner, new Host(), natural())) {
            var before = phases(plan);
            var result = plan.smooth(input(plan, WORK));
            require(result.status() == Status.READY && result.committed() && result.changed(),
                    "natural curve is actually published: " + result);
            var after = phases(plan);
            require(before.size() == after.size() &&
                        before.getFirst().initial().equals(after.getFirst().initial()) &&
                        before.getLast().terminal().equals(after.getLast().terminal()),
                    "outer physical states preserved");
            checkNatural(after);
            var host = new ExecutionDriver(request.body(), request.world(), request.start());
            var execution = plan.admit(new Revision(9, 1));
            int advances = 0;
            for (int i = 0;
                 i < 4096 && execution.report().phase() != MovementExecution.Phase.COMPLETED; ++i) {
                var proposal = execution.propose(host.current, .125);
                var command = proposal.command().orElseThrow();
                var references = ExecutionDriver.references(execution, command);
                if (references != null) {
                    var phase = command.phase();
                    double fraction = command.begin() / phase.duration();
                    var expected = add(scale(acceleration(phase, false), 1 - fraction),
                                       scale(acceleration(phase, true), fraction));
                    require(norm(add(references.begin().acceleration(), scale(expected, -1))) <=
                                ERROR,
                            "native reference follows the independently derived acceleration");
                    ++advances;
                }
                execution.acknowledge(host.apply(command, references));
            }
            require(advances > 0 && execution.report().authority() == Authority.FREE &&
                        execution.report().arrival().isPresent() &&
                        norm(add(host.current.state().position(),
                                 scale(request.goal().position(), -1))) <= ERROR,
                    "force-integrated arrival, no endpoint assignment");
        }
    }
    private static void refused(Runnable action, Status expected) {
        try {
            action.run();
            throw new AssertionError("Expected refusal " + expected);
        } catch (PlanningException error) {
            require(error.report().status() == expected, "explicit status " + error.report());
        }
    }
    private static void refusals(VolumePlanner planner) {
        var host = new Host();
        var request = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        for (var option : List.of(Optional.<PlanSmoothing.Natural>empty(),
                                  Optional.of(new PlanSmoothing.Natural(Double.NaN, ERROR)),
                                  Optional.of(new PlanSmoothing.Natural(1, Double.NaN)),
                                  Optional.of(new PlanSmoothing.Natural(1, -1)))) {
            var settings = new PlanSmoothing.Settings(List.of(PlanSmoothing.Strategy.NATURAL_CUBIC),
                                                      LIMITS, Optional.empty(), option);
            refused(() -> planner.openWithSmoothing(request, host, settings), Status.INVALID);
            try (var builder = ProfileRequestContract.builder().smoothing(settings)) {
                refused(() -> {
                    try (var unexpected = ProfileRequestContract.root(builder)) {
                    }
                }, Status.INVALID);
            }
        }
        require(host.classifications == 0, "invalid configuration before host queries");
        try (var plan = open(planner, host, natural())) {
            var before = phases(plan);
            host.reject = true;
            var report = plan.smooth(input(plan, WORK));
            require(report.status() == Status.REFUSED && !report.committed() &&
                        phases(plan).equals(before),
                    "physical refusal is atomic: " + report);
        }
    }
    private static void profiles() {
        NavigationSections.Report saved;
        var override = new PlanSmoothing.Settings(
            List.of(PlanSmoothing.Strategy.NATURAL_CUBIC), LIMITS, Optional.empty(),
            Optional.of(new PlanSmoothing.Natural(.75, .00001)));
        var section = NavigationSections.builder().smoothing(override).build();
        var builder =
            ProfileRequestContract.builder()
                .smoothing(natural())
                .requestPolicy(NavigationSections.Policy.allow(Section.SMOOTHING))
                .repair(new NavigationProfile.RepairSettings(
                    new Revision(202, 1), IncrementalStrategy.D_STAR_LITE, 1 << 22, 1024));
        try (var parent = ProfileRequestContract.root(builder);
             var inherited = parent.forRequest(MovementRequestContract.navigation(true),
                                               NavigationSections.builder().build(),
                                               SectionRequestContract.LIMITS);
             var child = parent.forRequest(MovementRequestContract.navigation(true), section,
                                           SectionRequestContract.LIMITS)) {
            require(inherited.sectionRequestReport()
                        .orElseThrow()
                        .configuration()
                        .orElseThrow()
                        .smoothing()
                        .orElseThrow()
                        .natural()
                        .orElseThrow()
                        .equals(NATURAL),
                    "profile creation and inherited typed settings");
            saved = child.sectionRequestReport().orElseThrow();
            for (var configuration :
                 List.of(saved.configuration().orElseThrow(), saved.repair().orElseThrow())) {
                var value = configuration.smoothing().orElseThrow();
                require(value.natural().orElseThrow().equals(override.natural().orElseThrow()) &&
                            value.strategies().equals(List.of("rgn.natural-cubic")) &&
                            configuration.origins().request().contains(Section.SMOOTHING),
                        "static and repair use the same typed snapshot");
            }
        }
        require(saved.configuration()
                        .orElseThrow()
                        .smoothing()
                        .orElseThrow()
                        .natural()
                        .orElseThrow()
                        .maximumDisplacement() == .75,
                "inspection survives native owners");
        try (var parent = ProfileRequestContract.root(ProfileRequestContract.builder())) {
            refused(()
                        -> parent.forRequest(MovementRequestContract.navigation(false), section,
                                             SectionRequestContract.LIMITS),
                    Status.REFUSED);
        }
    }
    private static void profileRealization() {
        var request = VolumeContract.fixture(4096, 1 << 20, VolumeContract.GOAL);
        var caps = request.limits();
        var execution = caps.preparation();
        var move = request.moves().getFirst();
        var builder = NavigationProfile.profile()
                          .routing(request.settings().strategy())
                          .execution(request.settings().execution())
                          .limits(new NavigationProfile.Limits(
                              caps.searchStates(), caps.queueEntries(), caps.searchBytes(),
                              caps.pathBytes(), execution.checkBytes(), execution.sequencePhases(),
                              execution.sequenceScratchBytes(), execution.sequenceBytes(),
                              execution.samplingBytes()))
                          .movements(List.of(new NavigationProfile.NamedMove(
                                         "volume", move.movement(),
                                         OptionalDouble.of(move.maximumControlAcceleration()))),
                                     List.of("volume"))
                          .smoothing(natural())
                          .requestPolicy(NavigationSections.Policy.allow(Section.SMOOTHING));
        try (var parent = ProfileRequestContract.root(builder);
             var child =
                 parent.forRequest(MovementRequestContract.navigation(false),
                                   NavigationSections.builder().smoothing(natural()).build(),
                                   SectionRequestContract.LIMITS)) {
            parent.close();
            try (var plan = new VolumeNavigation()
                                .agent(request.body())
                                .usingProfile(child)
                                .in(new VolumeNavigation.World(request.world(), request.domain(),
                                                               request.gravity()))
                                .variants(request.variants())
                                .from(request.start())
                                .goal(request.goal())
                                .open(request.request(), new Host(),
                                      new VolumeRequest.AttemptLimits(
                                          execution.work(), execution.inputBytes(),
                                          caps.volumeTemporaryBytes(), caps.volumeRetainedBytes(),
                                          caps.volumeCells(), caps.sourceBytes(),
                                          caps.sourceScratchBytes(), caps.proposalsPerState()))) {
                child.close();
                var ready = plan.report();
                for (int i = 0; i < 256 && ready.status() == Status.PLANNING; ++i)
                    ready = plan.advance(64);
                require(ready.status() == Status.READY && ready.phases() >= 3,
                        "fluent profile route after both profile owners close");
                var report = plan.smooth(input(plan, WORK));
                require(report.status() == Status.READY && report.committed() && report.changed(),
                        "profile selection reaches the native natural algorithm: " + report);
                checkNatural(phases(plan));
            }
        }
    }
    private static void resources(VolumePlanner planner) {
        long work;
        try (var plan = open(planner, new Host(), natural())) {
            var before = phases(plan);
            var zero = plan.smooth(input(plan, 0));
            require(zero.status() == Status.WORK_LIMIT && !zero.committed() &&
                        phases(plan).equals(before),
                    "no implicit budget growth");
            var input = input(plan, WORK);
            var completed = plan.smooth(input);
            require(completed.status() == Status.READY && completed.changed(), "resource witness");
            work = completed.work();
            require(plan.smooth(input).status() == Status.STALE, "old version is not reusable");
        }
        for (int shortage = 0; shortage <= 1; ++shortage) {
            try (var plan = open(planner, new Host(), natural())) {
                var before = phases(plan);
                var result = plan.smooth(input(plan, work - shortage));
                require(shortage == 0 ? result.status() == Status.READY && result.committed()
                                      : result.status() == Status.WORK_LIMIT &&
                                            !result.committed() && phases(plan).equals(before),
                        "exact native work boundary: " + result);
            }
        }
        var tiny = new PlanSmoothing.Limits(2, 4096, 64, 32, 1, 4, 0, 1 << 20);
        try (var plan = open(planner, new Host(),
                             settings(List.of(PlanSmoothing.Strategy.NATURAL_CUBIC), tiny))) {
            var before = phases(plan);
            var result = plan.smooth(input(plan, WORK));
            require(result.status() == Status.MEMORY_LIMIT && !result.committed() &&
                        phases(plan).equals(before),
                    "scratch failure preserves the plan");
        }
    }
    private static void compositionAndBorrow(VolumePlanner planner) {
        var chain = new PlanSmoothing.Settings(
            List.of(PlanSmoothing.Strategy.GRADIENT_DESCENT, PlanSmoothing.Strategy.NATURAL_CUBIC),
            LIMITS, Optional.of(new PlanSmoothing.Gradient(1, .125, .2, .001, 2)),
            Optional.of(NATURAL));
        try (var plan = open(planner, new Host(), chain)) {
            var result = plan.smooth(input(plan, WORK));
            require(result.status() == Status.READY && result.committed() && result.changed() &&
                        result.completedPasses() == 2,
                    "ordered native composition");
            checkNatural(phases(plan));
        }
        SmoothingPass[] expired = {null};
        try (var plan = open(planner, new Host(),
                             settings(List.of(PlanSmoothing.Strategy.HOST), LIMITS))) {
            var original = phases(plan);
            var result = plan.smooth(input(plan, WORK), (pass, available) -> {
                expired[0] = pass;
                var crossThread = new AtomicReference<Status>();
                var thread = new Thread(() -> crossThread.set(pass.inspect().status()));
                thread.start();
                try {
                    thread.join();
                } catch (InterruptedException error) {
                    Thread.currentThread().interrupt();
                    throw new AssertionError(error);
                }
                require(crossThread.get() == Status.STALE,
                        "borrow cannot invoke the native pass from another thread");
                var first = pass.phase(0).value().orElseThrow();
                var state = first.phase().terminal();
                var trial = pass.reshape(List.of(new SmoothingPass.Knot(
                                             state.position(), state.velocity(), first.end())),
                                         new SmoothingPass.CurveConstraints(ERROR, true));
                require(trial.status() == Status.READY && !trial.accepted(),
                        "constrained trial keeps original knots");
                var altered =
                    pass.reshape(List.of(new SmoothingPass.Knot(
                                     state.position(), add(state.velocity(), new Vec3(.125, 0, 0)),
                                     first.end())),
                                 new SmoothingPass.CurveConstraints(ERROR, true));
                require(altered.status() == Status.READY && !altered.accepted(),
                        "realized non-natural reference is rejected before publication");
                while (pass.inspect().position() < pass.inspect().phases())
                    require(pass.keep() == Status.READY, "cover borrowed input");
                return new SmoothingPass.Result(Status.READY, 1);
            });
            require(result.status() == Status.READY && result.committed() &&
                        phases(plan).equals(original) &&
                        expired[0].inspect().status() == Status.STALE,
                    "callback delegates native checks and expires");
            require(expired[0]
                            .reshape(List.of(), new SmoothingPass.CurveConstraints(ERROR, true))
                            .status() == Status.STALE,
                    "constrained overload respects lifetime");
        }
    }
    private static void invalidBorrow(VolumePlanner planner) {
        try (var plan = open(planner, new Host(),
                             settings(List.of(PlanSmoothing.Strategy.HOST), LIMITS))) {
            var original = phases(plan);
            var result = plan.smooth(input(plan, WORK), (pass, available) -> {
                var first = pass.phase(0).value().orElseThrow();
                var state = first.phase().terminal();
                var trial = pass.reshape(List.of(new SmoothingPass.Knot(
                                             state.position(), state.velocity(), first.end())),
                                         new SmoothingPass.CurveConstraints(-1, true));
                require(trial.status() == Status.INVALID && !trial.accepted(),
                        "invalid curve allowance is explicit");
                // Returning success cannot clear the shared owner's fault.
                return new SmoothingPass.Result(Status.READY, 1);
            });
            require(result.status() == Status.INVALID && !result.committed() &&
                        phases(plan).equals(original),
                    "ignored curve failure remains atomic");
        }
    }
    private static void require(boolean condition, String description) {
        if (!condition)
            throw new AssertionError(description);
    }
    /** Deliberately refined, obstacle-free test domain; certification remains host-owned. */
    private static final class Host implements VolumeHost {
        long classifications;
        boolean reject;
        public Classification classify(Bounds bounds, long available) {
            if (available == 0)
                return new Classification(Status.WORK_LIMIT, null, 0);
            ++classifications;
            return new Classification(
                Status.READY,
                bounds.maximum().x() - bounds.minimum().x() > 2 ? Region.MIXED : Region.FREE, 1);
        }
        public Validation validate(long body, MovementPhase phase, Bounds bounds, long available) {
            if (available == 0)
                return new Validation(Status.WORK_LIMIT, 0);
            require(body == 42 && phase.model().equals(new Revision(3, 1)),
                    "actual host body/model");
            return new Validation(reject ? Status.COLLISION : Status.READY, 1);
        }
    }
}
