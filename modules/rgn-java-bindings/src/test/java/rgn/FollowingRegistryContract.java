// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.lang.WrongThreadException;
import java.nio.file.Path;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.geometry.Vec3;
import rgn.motion.following.PathFollowing;
import rgn.motion.following.PathFollowing.AdaptiveSettings;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.motion.steering.SteeringRecipe;
import rgn.motion.steering.SteeringRegistry;
import rgn.motion.steering.SteeringRegistry.RegistryException;
import rgn.movement.Observation;
import rgn.navigation.context.AgentPlanRequest;
import rgn.navigation.NavigationPlan;
import rgn.navigation.configuration.NavigationSections.Execution;
import rgn.navigation.context.NavigationContext;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.ExecutionException;
import rgn.motion.following.ProfileFollowing;
import rgn.navigation.profile.NavigationProfile.RepairSettings;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.context.AgentPlanRequest.SessionRevisions;
import rgn.support.Revision;
import rgn.support.Status;

/** Native following with registered Java calculations, actual commands and independent receipts. */
public final class FollowingRegistryContract {
    private static final Vec3 ZERO = new Vec3(0, 0, 0), UP = new Vec3(0, 1, 0);
    private static final Revision WORLD = new Revision(7, 1), REQUEST = new Revision(22, 1);
    private static final long WORK = 10000000;
    private static final SessionRevisions REVISIONS =
        new SessionRevisions(new Revision(23, 1), new Revision(24, 1), REQUEST);
    private static final SteeringRegistry.Limits REGISTRY =
        new SteeringRegistry.Limits(2, 128, 4096, 8192, 8192);
    private FollowingRegistryContract() {}

    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static final class Algorithm implements SteeringAlgorithm {
        int calls;
        RuntimeException error;
        Runnable reenter;
        boolean workFailure, memoryFailure;
        Context expired;
        MemorySegment scratch;
        @Override
        public Result calculate(Input input, Settings settings, Context context) {
            ++calls;
            expired = context;
            if (reenter != null) {
                var action = reenter;
                reenter = null;
                action.run();
            }
            if (error != null)
                throw error;
            require(context.remainingWork() > 0 && context.consume(1),
                    "real physical-phase work context");
            if (workFailure)
                context.consume(Long.MAX_VALUE);
            if (memoryFailure) {
                try {
                    context.allocate(1 << 20, 8);
                } catch (RegistryException ignored) {
                }
            } else
                scratch = context.allocate(16, 8);
            // A canned host preference for this straight fixture, not a second seek implementation.
            return Result.velocity(new Vec3(2, 0, 0));
        }
    }
    private static SteeringRegistry registry(Algorithm algorithm) {
        return registry(algorithm, REGISTRY);
    }
    private static SteeringRegistry registry(Algorithm algorithm, SteeringRegistry.Limits limits) {
        var registry = SteeringRegistry.create(limits).registry().orElseThrow();
        try {
            require(
                registry.add("host.preference", SteeringRegistry.Axis.LINEAR, algorithm).status() ==
                    Status.READY,
                "register physical preference");
            return registry;
        } catch (RuntimeException | Error failure) {
            registry.close();
            throw failure;
        }
    }
    private static void closeFacade(SteeringRegistry registry) {
        registry.close();
        try {
            registry.inspect();
            throw new AssertionError("closed registry facade still usable");
        } catch (IllegalStateException expected) {
        }
    }
    private static SteeringProgram program(SteeringRegistry registry, boolean flying) {
        var limits = new SteeringRecipe.Limits(128, 8192, 4096, 2048);
        var recipe = SteeringRecipe.builder(limits).linear("host.preference");
        if (!flying)
            recipe.normalVelocity();
        try (var chosen = recipe.build(registry).recipe().orElseThrow();
             var builder = SteeringProgram.builder(new SteeringProgram.Limits(
                 new SteeringGuard.Limits(1, 1, 1), 8192, 1, 8192, 8192, 8192, 32768))) {
            return builder.otherwise(chosen).build().program().orElseThrow();
        }
    }
    private static final class Source implements PathFollowing.ProgramCallbacks {
        int calls;
        Vec3 firstGuide;
        boolean stale;
        RuntimeException error;
        @Override
        public Revision frame() {
            return new Revision(99, 1);
        }
        @Override
        public PathFollowing.ProgramObservation acquire(PathFollowing.ProgramQuery query,
                                                        SteeringProgram.Acquisition selected) {
            ++calls;
            if (firstGuide == null)
                firstGuide = query.guidePoint();
            if (error != null)
                throw error;
            var recipe = selected.recipe();
            require(recipe.linear().orElseThrow().equals("host.preference") && selected.consume(1),
                    "selected custom recipe uses the admitted source");
            var axes = new Steering.Composition(new Steering.Target(query.guidePoint(), null), null,
                                                null, null, null);
            var input = new Steering.ExtendedComposition(
                axes, null, null, null, OptionalDouble.of(2),
                recipe.normalVelocity() ? new Steering.NormalVelocity(UP, 0, query.epoch()) : null,
                null, null, null,
                new Steering.CompositionSettings(OptionalDouble.empty(), OptionalDouble.empty()));
            var observed = query.observed();
            return new PathFollowing.ProgramObservation(
                SteeringProgram.Observation.ready(input), observed.body(), observed.source(),
                observed.version() + (stale ? 1 : 0), query.epoch());
        }
    }
    private static final class Setup implements AutoCloseable {
        final boolean flying, repairing;
        final NavigationContextContract.Host host = new NavigationContextContract.Host();
        final NavigationContext context;
        final AgentPlanRequest request;
        NavigationPlan plan;
        NavigationSession session;
        Setup(boolean flying, boolean repairing, SteeringRegistry registry, boolean useProgram) {
            this(flying, repairing, registry, useProgram, IncrementalStrategy.LPA_STAR);
        }
        Setup(boolean flying, boolean repairing, SteeringRegistry registry, boolean useProgram,
              IncrementalStrategy repairStrategy) {
            this(flying, repairing, registry, useProgram, repairStrategy, null);
        }
        Setup(boolean flying, boolean repairing, SteeringRegistry registry, boolean useProgram,
              IncrementalStrategy repairStrategy, AdaptiveSettings adaptive) {
            this.flying = flying;
            this.repairing = repairing;
            host.upperVolumeBlocked = flying;
            context = NavigationContextContract.context(
                flying, host, new NavigationContext.Limits(0, 0, 1, 65536, WORK, 1024, 8192));
            AgentPlanRequest created = null;
            try (var builder = NavigationContextContract.profileBuilder(
                     flying, NavigationContextContract.chainSettings(WORK, 65536, 1, 65536), 4);
                 var selected = useProgram ? program(registry, flying) : null) {
                builder.routing()
                    .repair(new RepairSettings(new Revision(202, 1), repairStrategy, 1 << 20, 128))
                    .end();
                var steering = builder.steering(ProfileCompositionContract.steeringSettings());
                if (selected != null)
                    steering.program(selected);
                var following = steering.end().following(new ProfileFollowing.Parameters(
                    1, 64, new ProfileFollowing.Limits(2, 4, 8, 1, 128, 65536, 65536),
                    Optional.empty()));
                if (selected != null)
                    following.useSteeringProgram();
                else
                    following.linear("host.preference");
                if (adaptive != null)
                    following.adaptive(adaptive);
                following.weights(List.of(1.))
                    .guideRecovery(4)
                    .end()
                    .execution(new Execution(1e-6, 1e-6, 1e-6, .125, 65536))
                    .end();
                try (var profile = builder.resolve(new Revision(201, 1))) {
                    created = context.agent(42, new AgentPlanRequest.Limits(4096));
                    request = created;
                    request.usingProfile(profile)
                        .in(NavigationContextContract.world(flying, host))
                        .from(NavigationContextContract.initial(flying))
                        .goal(NavigationContextContract.terminal(flying));
                    if (repairing) {
                        request.planning(NavigationContextContract.world(flying, host));
                        session = request.openSession(REVISIONS, WORK);
                        NavigationContextContract.ready(session);
                    } else {
                        plan = request.open(REQUEST, WORK);
                        NavigationContextContract.ready(plan);
                    }
                }
            } catch (RuntimeException | Error failure) {
                if (session != null)
                    session.close();
                if (plan != null)
                    plan.close();
                if (created != null)
                    created.close();
                context.close();
                throw failure;
            }
        }
        PathFollowing.Guide guide() {
            var guide = repairing ? session.followingGuide().orElseThrow()
                                  : plan.followingGuide().orElseThrow();
            var report = repairing ? session.report().plan() : plan.report();
            require(guide.phaseCount() == report.phases() && guide.phaseCount() > 0 &&
                        guide.episode() == (repairing ? session.report().episode() : 0),
                    "guide reports the ready plan or session episode");
            return guide;
        }
        PathFollowing.Request admission(SteeringRegistry registry, Source source) {
            return admission(guide(), registry, source);
        }
        PathFollowing.Request admission(PathFollowing.Guide guide, SteeringRegistry registry,
                                        Source source) {
            var request = new PathFollowing.Request(
                new PathFollowing.Permissions(guide, new Revision(44, 1), List.of(0L), List.of()),
                new Revision(46, 1), new Revision(45, 1), 65536, 65536, WORK,
                source == null ? Optional.empty()
                               : Optional.of(new PathFollowing.ProgramSource(source, 8192)));
            return registry == null ? request : request.usingRegistry(registry);
        }
        PathFollowing.Admission follow(PathFollowing.Request request) {
            return repairing ? session.follow(request) : plan.follow(request);
        }
        MovementExecution admit(SteeringRegistry registry, Source source) {
            var input = admission(registry, source);
            var result = follow(input);
            require(result.committed() && result.status() == Status.READY,
                    "registered policy admitted: " + result);
            var policy = result.policy().orElseThrow();
            require(policy.status() == Status.READY &&
                        policy.guide().equals(input.permissions().guide().revision()) &&
                        policy.permissions().equals(input.permissions().revision()) &&
                        policy.revision().equals(input.policy()) && policy.residentBytes() > 0 &&
                        result.report().orElseThrow().authority() == MovementExecution.Authority.FREE,
                    "native policy identifies its exact guide, permissions and execution state");
            return result.execution().orElseThrow();
        }
        ExecutionDriver physical() {
            return new ExecutionDriver(42, WORLD, NavigationContextContract.initial(flying));
        }
        @Override
        public void close() {
            if (session != null)
                session.close();
            if (plan != null)
                plan.close();
            request.close();
            context.close();
        }
    }
    private static void adaptiveGuide() {
        var algorithm = new Algorithm();
        var manual = new Source();
        var automatic = new Source();
        try (var registry = registry(algorithm);
             var fixed = new Setup(false, false, registry, true);
             var adapted = new Setup(false,
                                     false,
                                     registry,
                                     true,
                                     IncrementalStrategy.LPA_STAR,
                                     new AdaptiveSettings(.125, .125, 3))) {
            NavigationContextContract.drive(fixed.admit(registry, manual), fixed.physical());
            NavigationContextContract.drive(adapted.admit(registry, automatic), adapted.physical());
            require(manual.firstGuide != null && automatic.firstGuide != null &&
                        !manual.firstGuide.equals(automatic.firstGuide),
                    "Java opt-in changes the native guide sampled by the existing program");
        }
    }
    private static void journeys() {
        for (boolean flying : List.of(false, true))
            for (boolean repairing : List.of(false, true))
                for (boolean program : List.of(false, true)) {
                    var algorithm = new Algorithm();
                    try (var registry = registry(algorithm)) {
                        try (var setup = new Setup(flying, repairing, registry, program)) {
                            var source = program ? new Source() : null;
                            var execution = setup.admit(registry, source);
                            require(algorithm.calls == 0,
                                    "admission does not run steering calculations eagerly");
                            closeFacade(registry);
                            setup.request.close();
                            NavigationContextContract.drive(execution, setup.physical());
                            require(algorithm.calls > 0 && (!program || source.calls > 0),
                                    "commands used retained Java callbacks");
                        }
                        registry.close();
                    } catch (RuntimeException | Error failure) {
                        throw new AssertionError("following journey flying=" + flying +
                                                     ", session=" + repairing +
                                                     ", program=" + program,
                                                 failure);
                    }
                }
    }

    private static void admission() {
        for (boolean repairing : List.of(false, true)) {
            var algorithm = new Algorithm();
            try (var registry = registry(algorithm);
                 var setup = new Setup(false, repairing, registry, false)) {
                var guide = setup.guide();
                var different = new Revision(guide.revision().identity(),
                                             guide.revision().revision() + 1);
                for (var old : List.of(
                         new PathFollowing.Guide(different, guide.phaseCount(), guide.episode()),
                         new PathFollowing.Guide(guide.revision(), guide.phaseCount(),
                                                 guide.episode() + 1))) {
                    var refused = setup.follow(setup.admission(old, registry, null));
                    require(refused.status() == Status.STALE && !refused.committed() &&
                                refused.execution().isEmpty() && refused.policy().isEmpty() &&
                                refused.work() == 0 && algorithm.calls == 0 &&
                                setup.guide().equals(guide),
                            "stale guide is refused before work and preserves the proposal");
                }
                NavigationContextContract.drive(setup.admit(registry, null), setup.physical());
            }
        }
        boolean replacementCalculated = false;
        for (boolean flying : List.of(false, true)) {
            var algorithm = new Algorithm();
            try (var registry = registry(algorithm);
                 var setup = new Setup(flying, true, registry, false)) {
                NavigationContextContract.drive(setup.admit(registry, null), setup.physical());
                var states = new long[32];
                var path = setup.session.copyPath(states, 4096);
                require(path.status() == Status.READY && path.states() >= 3,
                        "intermediate departure for LPA* refusal");
                var refused = setup.session.reanchor(
                    new NavigationSession.Departure(path.source(), path.graph(), path.request(),
                                                    new Revision(22, 2), states[1], WORK));
                require(!refused.committed() && refused.status() == Status.UNSUPPORTED &&
                            refused.disposition() == NavigationSession.Disposition.RESTART_REQUIRED,
                        "LPA* preserves its fixed-start restart requirement on either domain");
            }
        }
        for (boolean flying : List.of(false, true)) {
            var original = new Algorithm();
            var replacement = new Algorithm();
            try (var first = registry(original); var second = registry(replacement);
                 var missing = SteeringRegistry.create(REGISTRY).registry().orElseThrow();
                 var setup =
                     new Setup(flying, true, first, true, IncrementalStrategy.D_STAR_LITE)) {
                var source = new Source();
                var candidate = new Source();
                var refused = setup.follow(setup.admission(missing, candidate));
                require(!refused.committed() && refused.status() != Status.READY &&
                            candidate.calls == 0,
                        "missing strategy does not publish candidate source/registry");
                missing.close();
                var oldGuide = setup.guide();
                var execution = setup.admit(first, source);
                require(!setup.follow(setup.admission(oldGuide, second, candidate)).committed() &&
                            candidate.calls == 0 && replacement.calls == 0,
                        "refused replacement keeps the first program/registry");
                require(
                    !setup.follow(setup.admission(oldGuide, first, candidate)).committed(),
                    "same-registry refused admission reuses the current scope without reentrance");
                var physical = setup.physical();
                NavigationContextContract.drive(execution, physical);
                int oldCalls = original.calls, oldSourceCalls = source.calls;
                var states = new long[32];
                var path = setup.session.copyPath(states, 4096);
                require(path.status() == Status.READY && path.states() >= 3,
                        "source has an intermediate departure before its goal: " + path);
                var moved = setup.session.reanchor(
                    new NavigationSession.Departure(path.source(), path.graph(), path.request(),
                                                    new Revision(22, 2), states[1], WORK));
                require(moved.committed(), "observed arrival allows explicit reanchor: " + moved);
                var report = setup.session.report().plan();
                for (int tick = 0; tick < 10000 && report.status() == Status.PLANNING; ++tick)
                    report = setup.session.advance(64).plan();
                require(report.status() == Status.READY && report.phases() >= 1,
                        "repair ready while the old registry remains retained");
                var deniedPlain = setup.session.admit(new Revision(55, 1), WORK);
                require(!deniedPlain.committed(),
                        "a required program cannot be bypassed by plain admission");
                var nextGuide = setup.guide();
                var selected = setup.admission(nextGuide, second, candidate);
                var nextRequest = new PathFollowing.Request(
                    selected.permissions(), selected.policy(), new Revision(45, 2),
                    selected.maximumPermissionBytes(), selected.maximumWireBytes(), selected.work(),
                    selected.programSource(), selected.registry());
                var start = setup.session.phase(0).orElseThrow().initial();
                var admitted = setup.follow(nextRequest);
                require(admitted.committed() && !nextGuide.equals(oldGuide),
                        "replacement registry/source committed to new guide");
                first.close();
                closeFacade(second);
                var next = new ExecutionDriver(42, WORLD, start);
                next.current = new Observation(42, WORLD, physical.current.version() + 1,
                                               physical.current.time(), start, Optional.empty());
                NavigationContextContract.drive(setup.session.execution(), next);
                require(original.calls == oldCalls && source.calls == oldSourceCalls,
                        "replacement flying=" + flying + ", phases=" + report.phases() + ", new=" +
                            replacement.calls + "/" + candidate.calls + ", old=" + original.calls +
                            "/" + source.calls + ", before=" + oldCalls + "/" + oldSourceCalls);
                if (report.phases() == 1) {
                    require(
                        replacement.calls == 0 && candidate.calls == 0,
                        "a protected terminal-only suffix keeps its admitted original movement");
                } else {
                    require(
                        replacement.calls > 0 && candidate.calls > 0,
                        "editable repaired suffix executes the replacement calculation and source");
                    replacementCalculated = true;
                }
            }
        }
        require(replacementCalculated,
                "qualification includes a genuinely recalculated replacement suffix");
        var algorithm = new Algorithm();
        try (var registry = registry(algorithm);
             var setup = new Setup(true, true, registry, false, IncrementalStrategy.D_STAR_LITE)) {
            var physical = setup.physical();
            NavigationContextContract.drive(setup.admit(registry, null), physical);
            int calls = algorithm.calls;
            var states = new long[32];
            var path = setup.session.copyPath(states, 4096);
            require(path.status() == Status.READY && path.states() >= 3,
                    "plain transition has an intermediate departure");
            var moved = setup.session.reanchor(new NavigationSession.Departure(
                path.source(), path.graph(), path.request(), new Revision(22, 2), states[1], WORK));
            require(moved.committed(), "reanchor before explicit plain admission");
            var report = setup.session.report().plan();
            for (int tick = 0; tick < 10000 && report.status() == Status.PLANNING; ++tick)
                report = setup.session.advance(64).plan();
            require(report.status() == Status.READY, "plain transition prepared");
            var start = setup.session.phase(0).orElseThrow().initial();
            var admitted = setup.session.admit(new Revision(55, 1), WORK);
            require(admitted.committed(),
                    "explicit native admission without following succeeds where permitted");
            registry.close();
            var next = new ExecutionDriver(42, WORLD, start);
            next.current = new Observation(42, WORLD, physical.current.version() + 1,
                                           physical.current.time(), start, Optional.empty());
            NavigationContextContract.drive(setup.session.execution(), next);
            require(algorithm.calls == calls,
                    "retired registry is not borrowed or invoked by plain execution");
        }
    }

    private static void callbacks() {
        var algorithm = new Algorithm();
        try (var registry = registry(algorithm);
             var first = new Setup(false, false, registry, false);
             var second = new Setup(false, false, registry, false)) {
            var a = first.admit(registry, null);
            var b = second.admit(registry, null);
            var marker = new IllegalStateException("physical steering callback failure");
            algorithm.error = marker;
            try {
                a.propose(first.physical().current, .125);
                throw new AssertionError("callback exception lost");
            } catch (MovementExecution.ExecutionException expected) {
                require(expected.status() == Status.CALLBACK_FAILURE &&
                            expected.getCause() == marker &&
                            a.report().authority() == MovementExecution.Authority.FREE,
                        "exact failure cause and no authority");
            }
            algorithm.error = null;
            var physical = second.physical();
            NavigationContextContract.drive(b, physical);
            require(
                a.propose(first.physical().current, .125).command().isEmpty(),
                "failed execution publishes no retry and inherits no error from the second plan");
            try (var third = new Setup(false, false, registry, false)) {
                var c = third.admit(registry, null);
                algorithm.reenter = () -> {
                    try {
                        b.propose(physical.current, .125);
                        throw new AssertionError("shared registry reentered");
                    } catch (ExecutionException expected) {
                        require(expected.status() == Status.REENTRANT,
                                "cross-plan call refused before clearing diagnostics");
                    }
                    try {
                        registry.close();
                        throw new AssertionError("active stubs retired");
                    } catch (RegistryException expected) {
                        require(expected.status() == Status.REENTRANT, "callback closure refused");
                    }
                };
                NavigationContextContract.drive(c, third.physical());
            }
        }
        // Source errors still use the plan's original host sink, alongside the registry sink.
        algorithm = new Algorithm();
        try (var registry = registry(algorithm);
             var setup = new Setup(false, false, registry, true)) {
            var source = new Source();
            source.error = new IllegalStateException("physical acquisition failed");
            var execution = setup.admit(registry, source);
            try {
                execution.propose(setup.physical().current, .125);
                throw new AssertionError("source exception lost");
            } catch (MovementExecution.ExecutionException expected) {
                require(expected.getCause() == source.error && algorithm.calls == 0,
                        "source failure precedes calculation");
            }
        }
    }

    private static void resources() {
        for (var failure : List.of("work", "scratch", "metadata", "observation", "stale")) {
            var algorithm = new Algorithm();
            algorithm.workFailure = failure.equals("work");
            algorithm.memoryFailure = failure.equals("scratch");
            var limits = failure.equals("metadata")
                             ? new SteeringRegistry.Limits(2, 128, 4096, 8192, 16)
                             : REGISTRY;
            try (var registry = registry(algorithm, limits);
                 var setup = new Setup(false, false, registry,
                                       failure.equals("observation") || failure.equals("stale"))) {
                var source =
                    failure.equals("observation") || failure.equals("stale") ? new Source() : null;
                if (source != null)
                    source.stale = failure.equals("stale");
                var input = setup.admission(registry, source);
                if (failure.equals("observation"))
                    input = new PathFollowing.Request(
                        input.permissions(), input.policy(), input.execution(),
                        input.maximumPermissionBytes(), input.maximumWireBytes(), input.work(),
                        Optional.of(new PathFollowing.ProgramSource(source, 0)), input.registry());
                var admitted = setup.follow(input);
                require(admitted.committed(),
                        "per-phase failure is not an eager admission calculation");
                var physical = setup.physical();
                var proposal = admitted.execution().orElseThrow().propose(physical.current, .125);
                var expected = failure.equals("work")    ? Status.WORK_LIMIT
                               : failure.equals("stale") ? Status.STALE
                                                         : Status.MEMORY_LIMIT;
                require(proposal.command().isEmpty() && proposal.report().movement() == expected &&
                            proposal.report().authority() == MovementExecution.Authority.FREE &&
                            physical.effects == 0,
                        "phase refusal preserves authority and publishes no effect: " + failure +
                            " / " + proposal);
                require(algorithm.calls ==
                            (failure.equals("work") || failure.equals("scratch") ? 1 : 0),
                        "preflight failure does not call the host algorithm");
            }
        }
        var algorithm = new Algorithm();
        try (var registry = registry(algorithm);
             var setup = new Setup(false, false, registry, false)) {
            var request = setup.admission(registry, null);
            var refused = setup.follow(new PathFollowing.Request(
                request.permissions(), request.policy(), request.execution(), 0,
                request.maximumWireBytes(), request.work(), request.programSource(),
                request.registry()));
            require(!refused.committed() && refused.status() == Status.MEMORY_LIMIT &&
                        algorithm.calls == 0,
                    "permission quota refusal cannot publish callback ownership");
            registry.close();
        }
    }

    private static void ownership() throws InterruptedException {
        var algorithm = new Algorithm();
        try (var registry = registry(algorithm);
             var first = new Setup(false, false, registry, false);
             var second = new Setup(true, true, registry, false)) {
            first.admit(registry, null);
            var execution = second.admit(registry, null);
            var physical = second.physical();
            var foreign = new AtomicReference<Throwable>();
            var thread = new Thread(() -> {
                try {
                    execution.propose(physical.current, .125);
                    foreign.set(new AssertionError("plan used from another thread"));
                } catch (Throwable error) {
                    foreign.set(error);
                }
            });
            thread.start();
            thread.join();
            require(foreign.get() instanceof ExecutionException failure &&
                        failure.status() == Status.WRONG_THREAD &&
                        failure.getCause() instanceof WrongThreadException && algorithm.calls == 0,
                    "thread refusal runs no native calculation");
            first.close();
            closeFacade(registry);
            NavigationContextContract.drive(execution, physical);
            require(algorithm.calls > 0, "remaining plan keeps the same registered calculation");
            try {
                algorithm.expired.remainingWork();
                throw new AssertionError("physical callback context escaped");
            } catch (IllegalStateException expected) {
            }
            require(!algorithm.scratch.scope().isAlive(), "physical callback scratch scope ended");
            second.close();
            registry.close();
            try {
                registry.inspect();
                throw new AssertionError("closed registry still usable");
            } catch (IllegalStateException expected) {
            }
        }
    }
    public static void main(String[] args) throws Exception {
        if (args.length == 3)
            BindingPackageContract.verifyPackage(new String[] {args[0], args[1]});
        NavigationContext.load(Path.of(args[0]));
        var category = args[args.length - 1];
        switch (category) {
        case "adaptive-guide" -> adaptiveGuide();
        case "journeys" -> journeys();
        case "admission" -> admission();
        case "callbacks" -> callbacks();
        case "resources" -> resources();
        case "ownership" -> ownership();
        default ->
            throw new IllegalArgumentException("Unknown following registry category: " + category);
        }
        System.out.println("PASS following registry " + category);
    }
}
