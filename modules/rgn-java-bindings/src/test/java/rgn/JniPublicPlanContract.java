// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.nio.file.Path;
import java.util.AbstractList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalDouble;
import java.util.concurrent.atomic.AtomicReference;
import rgn.coordination.PhaseCoordination;
import rgn.geometry.Vec3;
import rgn.internal.jni.motion.smoothing.BoundSmoothingRegistry;
import rgn.internal.jni.motion.steering.BoundSteeringRegistry;
import rgn.internal.jni.motion.steering.NativeInputs;
import rgn.internal.jni.motion.steering.NativeRegistry;
import rgn.internal.jni.navigation.execution.BoundExecution;
import rgn.internal.jni.navigation.plan.BoundPlan;
import rgn.internal.jni.navigation.steering.NativeSteeringExecution;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.SmoothingRegistry;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.motion.steering.Steering;
import rgn.motion.steering.SteeringRegistry;
import rgn.motion.steering.SteeringAlgorithm;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationFrame;
import rgn.internal.jni.navigation.plan.NativePlan;
import rgn.navigation.execution.MovementExecution;
import rgn.navigation.execution.MovementExecution.Phase;
import rgn.navigation.execution.NavigationStop;
import rgn.movement.MovementEngagement;
import rgn.support.Revision;
import rgn.support.Status;

/** Public interfaces exercising real owners/effects; global factory cutover remains separate. */
public final class JniPublicPlanContract {
    private static final long BYTES = 1 << 20, WORK = 1_000_000, BODY = Long.MIN_VALUE + 42;
    private static final Revision WORLD = new Revision(7, 2), EXECUTION = new Revision(500, 1);
    private static void require(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }
    private static void expect(Class<? extends Throwable> type, Runnable call) {
        try {
            call.run();
        } catch (Throwable failure) {
            if (type.isInstance(failure))
                return;
            throw failure;
        }
        throw new AssertionError("Expected " + type.getSimpleName());
    }
    private static ExecutionDriver driver() {
        var driver = new ExecutionDriver(BODY, WORLD, JniMovementSourceContract.state(0));
        driver.acceptRetarget = true;
        return driver;
    }
    private static void apply(MovementExecution owner, ExecutionDriver driver,
                              MovementExecution.Command command) {
        MovementExecution.References references = null;
        if (command.kind() == MovementExecution.CommandKind.ADVANCE) {
            var samples = owner.samplePending(command.sequence(), driver.current.source(), 64);
            require(samples.status() == Status.READY && samples.work() > 0, "public samples");
            references = samples.references().orElseThrow();
        }
        owner.acknowledge(driver.apply(command, references));
    }
    static void journey(MovementExecution owner, ExecutionDriver driver) {
        for (int i = 0; i < 128 && owner.report().phase() != Phase.COMPLETED; i++) {
            var proposal = owner.propose(driver.current, .25);
            require(proposal.command().isPresent(), "public journey " + proposal);
            apply(owner, driver, proposal.command().orElseThrow());
        }
        require(owner.report().phase() == Phase.COMPLETED && driver.current.owner().isEmpty(),
                "public journey completes through observed receipts");
    }
    static void ready(NavigationPlan plan) {
        var report = plan.report();
        for (int i = 0; report.status() == Status.PLANNING && i < 32; i++)
            report = plan.advance(1024);
        require(report.status() == Status.READY, "public prepared plan " + report);
    }
    private static PathFollowing.Request follow(BoundPlan plan) {
        return new PathFollowing.Request(
            new PathFollowing.Permissions(plan.followingGuide().orElseThrow(), new Revision(700, 1),
                                          List.of(0L), List.of()),
            new Revision(701, 1), EXECUTION, BYTES, BYTES, WORK);
    }
    private static Steering.Input input(long wire, long conversion, long work) {
        return new Steering.Input(JniMovementSourceContract.state(0), new Revision(12, 1), null, .1,
                                  new Steering.Settings(4, 100, 0, 2, OptionalDouble.empty(), null,
                                                        null, OptionalDouble.empty(), null),
                                  new Steering.Limits(16, 4096, wire, conversion, BYTES, work));
    }
    private static Steering.Term seek(String key) {
        return new Steering.Term(key, new Steering.Target(new Vec3(10, 0, 0), null), 1);
    }
    private static void frames() {
        for (String strategy : List.of("rgn.astar", "rgn.dijkstra")) {
            try (var context =
                     JniMovementSourceContract.context(new JniMovementSourceContract.Host());
                 var profile = JniMovementSourceContract.profile(strategy);
                 var plan = BoundPlan.adopt(JniMovementSourceContract
                                                .open(context, profile,
                                                      new JniMovementSourceContract.World(),
                                                      new NativePlan.Limits(WORK, BYTES, BYTES))
                                                .plan()
                                                .orElseThrow())) {
                long before = plan.report().work();
                for (var limits : List.of(new NavigationFrame.Limits(2, 0),
                                          new NavigationFrame.Limits(0, 1000000000),
                                          new NavigationFrame.Limits(1, -1))) {
                    var paused = plan.advanceFrame(limits);
                    var frame = paused.frame();
                    var reason = limits.maximumSteps() == 0 ? NavigationFrame.Stop.STEP_LIMIT
                                 : limits.maximumElapsedNanos() < 0
                                     ? NavigationFrame.Stop.INVALID_LIMITS
                                     : NavigationFrame.Stop.TIME_LIMIT;
                    require(frame.steps() == 0 && frame.stop() == reason &&
                                frame.limits().equals(limits) && frame.workUsed() == before &&
                                paused.report().status() == Status.PLANNING &&
                                plan.phase(0).isEmpty(),
                            "paused static plan");
                }
                var slice = plan.advanceFrame(new NavigationFrame.Limits(1, 1000000000));
                require(slice.frame().stop() == NavigationFrame.Stop.STEP_LIMIT &&
                            slice.frame().preparation().credits() ==
                                slice.report().work() - before &&
                            slice.frame().memory().orElseThrow().limit() == BYTES,
                        "one expansion");
                var end = plan.advanceFrame(new NavigationFrame.Limits(64, 1000000000));
                require(end.frame().stop() == NavigationFrame.Stop.SETTLED &&
                            end.report().status() == Status.READY && end.report().phases() == 2 &&
                            end.frame().validation().credits() > 0 &&
                            end.frame().repair().credits() == 0 &&
                            end.frame().workLimit() == WORK &&
                            end.frame().workUsed() == end.report().work(),
                        "timed plan publishes after validation");
            }
        }
    }
    private static void composition() {
        frames();
        try (var fixture = new JniStaticExecutionContract.Fixture(false, false,
                                                                  new JniSessionContract.World());
             var plan = BoundPlan.adopt(fixture.plan)) {
            var report = plan.report();
            require(report.status() == Status.READY && report.phases() == 3 &&
                        report.duration() > 0 && plan.phase(0).isPresent() &&
                        plan.preparation().isEmpty() && plan.sourceComposition().isEmpty() &&
                        plan.smoothingRevision().isPresent(),
                    "copied public preparation facts " + report);
            var execution = plan.admit(EXECUTION);
            var transferred = plan.report();
            require(transferred.phases() == report.phases() && transferred.cost() == report.cost() &&
                        transferred.duration() == report.duration() && plan.phase(0).isEmpty() &&
                        plan.smoothingRevision().isEmpty() && transferred.partialRoute().isEmpty(),
                    "preparation facts survive transfer");
            var driver = driver();
            journey(execution, driver);
            require(driver.current.state().position().x() == 3, "actual static destination");
        }
        for (boolean explicit : List.of(false, true)) {
            try (var rawRegistry = JniSteeringExecutionContract.registry();
                 var registry = BoundSteeringRegistry.adopt(rawRegistry);
                 var fixture = new JniStaticExecutionContract.Fixture(
                     true, false, new JniFollowingContract.World());
                 var plan = BoundPlan.adopt(fixture.plan)) {
                var request = follow(plan);
                var admission = plan.follow(explicit ? request.usingRegistry(registry) : request);
                require(admission.committed() && admission.status() == Status.READY &&
                            admission.policy().isPresent() && admission.report().isPresent(),
                        "public following");
                registry.close();
                journey(admission.execution().orElseThrow(), driver());
            }
        }
        try (var fixture = new JniSessionContract.Fixture("rgn.lpastar")) {
            var session = fixture.open();
            JniExecutionContract.ready(session);
            JniExecutionContract.admit(session);
            journey(BoundExecution.view(session), driver());
        }
        try (var registry = JniSteeringExecutionContract.registry();
             var model = JniSteeringExecutionContract.model()) {
            var driver = JniSteeringExecutionContract.driver(false);
            try (var peer =
                     NativeSteeringExecution
                         .createLocal(
                             JniStandaloneSteeringContract.configuration(Optional.empty()),
                             registry, model, new JniSteeringExecutionContract.World(),
                             new NativeSteeringExecution.Attempt(
                                 driver.current, 1, EXECUTION, Optional.empty(),
                                 JniSteeringExecutionContract.direct("rgn.seek", driver.current)),
                             new NativeSteeringExecution.Limits(WORK, BYTES, BYTES),
                             new NativeInputs.Limits(16, 4096, BYTES, BYTES))
                         .execution()
                         .orElseThrow()) {
                journey(BoundExecution.view(peer), driver);
            }
        }
    }
    private static void contracts() {
        try (var fixture = new JniRegionalPlanContract.Fixture();
             var profile = fixture.selectedProfile();
             var guide = JniRegionalPlanContract.localSourceGuide();
             var window = fixture.sourceWindow(guide, profile, 0)) {
            var plan = window.plan();
            require(plan.cancel().status() == Status.CANCELLED &&
                        plan.advance(1).status() == Status.CANCELLED &&
                        plan.report().status() == Status.CANCELLED && plan.report().phases() == 0,
                    "public cancellation keeps native preparation facts empty");
        }
        try (var fixture = new JniStaticExecutionContract.Fixture(false, false,
                                                                  new JniSessionContract.World());
             var plan = BoundPlan.adopt(fixture.plan)) {
            expect(IllegalArgumentException.class, () -> plan.phase(-1));
            try {
                plan.admit(new Revision(0, 1));
                throw new AssertionError("Invalid revision admitted");
            } catch (MovementExecution.ExecutionException failure) {
                require(failure.status() == Status.INVALID, "actual admission refusal");
            }
            require(plan.smoothingRevision().isPresent(), "refusal keeps sequence");
            var execution = plan.admit(EXECUTION);
            require(execution.stageRegional(plan, EXECUTION, BYTES) == Status.INVALID,
                    "self transfer");
            expect(IllegalStateException.class, () -> plan.advance(1));
            expect(IllegalStateException.class, plan::cancel);
            journey(execution, driver());
            plan.close();
            expect(IllegalStateException.class, execution::report);
            expect(IllegalStateException.class, plan::preparation);
        }
        try (var peer = JniSteeringExecutionContract.registry();
             var registry = BoundSteeringRegistry.adopt(peer)) {
            var unknown = registry.evaluate(input(BYTES, BYTES, WORK), List.of(seek("missing")));
            require(unknown.preference().preference().status() == Status.UNSUPPORTED &&
                        unknown.preference().preference().issue() ==
                            Steering.Issue.UNKNOWN_STRATEGY,
                    "native issue mapping");
            var invalid = input(BYTES, BYTES, WORK);
            invalid = new Steering.Input(invalid.observed(), new Revision(0, 1), invalid.epoch(),
                                         invalid.interval(), invalid.settings(), invalid.limits());
            require(registry.evaluate(invalid, List.of(seek("rgn.seek")))
                            .preference()
                            .preference()
                            .status() == Status.INVALID,
                    "revision checked natively");
        }
    }
    private static void ownership() throws Exception {
        var world = new JniSessionContract.World();
        try (var fixture = new JniStaticExecutionContract.Fixture(false, false, world);
             var plan = BoundPlan.adopt(fixture.plan)) {
            var error = new AtomicReference<Throwable>();
            Thread.ofVirtual()
                .start(() -> {
                    try {
                        plan.report();
                    } catch (Throwable failure) {
                        error.set(failure);
                    }
                })
                .join();
            require(error.get() instanceof NavigationPlan.PlanningException failure &&
                        failure.report().status() == Status.WRONG_THREAD,
                    "public plan thread diagnostic");
            var execution = plan.admit(EXECUTION);
            world.callback = () -> {
                try {
                    execution.report();
                    throw new AssertionError("Nested authority read");
                } catch (MovementExecution.ExecutionException failure) {
                    require(failure.status() == Status.REENTRANT, "public reentrance diagnostic");
                }
            };
            var driver = driver();
            journey(execution, driver);
            world.callback = null;
        }
        try (var fixture = new JniStaticExecutionContract.Fixture(false, false,
                                                                  new JniSessionContract.World());
             var plan = BoundPlan.adopt(fixture.plan)) {
            var execution = plan.admit(EXECUTION);
            var driver = driver();
            apply(execution, driver,
                  execution.propose(driver.current, .25).command().orElseThrow());
            try (var capture = execution.engagement(new MovementEngagement.Limits(BYTES, BYTES))
                                   .orElseThrow()) {
                require(capture.info().observation().equals(driver.current),
                        "public applied engagement");
                require(execution.stopped(new NavigationStop.Limits(BYTES, BYTES)).isEmpty(),
                        "active authority has no stop proof");
                execution.requestInterruption();
                apply(execution, driver,
                      execution.propose(driver.current, .25).command().orElseThrow());
                try (var stopped =
                         execution.stopped(new NavigationStop.Limits(BYTES, BYTES)).orElseThrow()) {
                    plan.close();
                    require(stopped.info().observation().equals(driver.current) &&
                                capture.info().observation().owner().isPresent(),
                            "real snapshots survive owner retirement without renewing authority");
                }
            }
        }
        try (var peer = JniSteeringExecutionContract.registry();
             var registry = BoundSteeringRegistry.adopt(peer)) {
            var cause = new IllegalStateException("original public steering cause");
            require(registry.add("host.throw", SteeringRegistry.Axis.LINEAR,
                                 (observed, settings, context) -> { throw cause; })
                            .status() == Status.READY,
                    "public host entry");
            var result = registry.evaluate(input(BYTES, BYTES, WORK), List.of(seek("host.throw")));
            require(result.callbackFailure().orElseThrow() == cause &&
                        result.preference().preference().status() == Status.CALLBACK_FAILURE,
                    "original callback cause survives public registry");
            var response =
                new Steering.CompositionSettings(OptionalDouble.of(3), OptionalDouble.of(4));
            require(registry.add("host.responses", SteeringRegistry.Axis.LINEAR,
                                 (observed, settings, context) -> {
                                     require(
                                         settings.planeResponseTime().orElseThrow() == 3 &&
                                             settings.rendezvousResponseTime().orElseThrow() == 4 &&
                                             settings.spring().stiffness() == 5,
                                         "settings come from this public composition and spring");
                                     context.consume(1);
                                     return SteeringAlgorithm.Result.velocity(new Vec3(1, 0, 0));
                                 })
                            .status() == Status.READY,
                    "public composition host entry");
            var composed = new Steering.ExtendedComposition(
                new Steering.Composition(new Steering.Target(new Vec3(10, 0, 0), null), null, null,
                                         null, null),
                "host.responses", null, null, OptionalDouble.empty(), null, null, null, null,
                response);
            require(registry.compose(input(BYTES, BYTES, WORK), composed,
                                     new Steering.SpringSettings(5, 2, 1, OptionalDouble.empty()))
                            .preference()
                            .preference()
                            .status() == Status.READY,
                    "actual public composition");
        }
    }
    private static void resources() throws Exception {
        try (var peer = JniSteeringExecutionContract.registry();
             var registry = BoundSteeringRegistry.adopt(peer)) {
            var baseline = registry.evaluate(input(BYTES, BYTES, WORK), List.of(seek("rgn.seek")))
                               .preference()
                               .preference();
            require(baseline.status() == Status.READY && baseline.wireBytes() > 0 &&
                        baseline.configuration().orElseThrow().equals(new Revision(12, 1)),
                    "native metadata");
            long bytes = baseline.wireBytes();
            System.out.println("public steering logical input=" + bytes + ", conversion peak=" +
                               baseline.conversionPeakBytes() + ", work=" + baseline.work());
            require(registry.evaluate(input(bytes, BYTES, WORK), List.of(seek("rgn.seek")))
                            .preference()
                            .preference()
                            .status() == Status.READY,
                    "exact logical input cap");
            require(registry.evaluate(input(bytes - 1, BYTES, WORK), List.of(seek("rgn.seek")))
                            .preference()
                            .preference()
                            .status() == Status.MEMORY_LIMIT,
                    "short logical cap");
            require(registry.evaluate(input(BYTES, 0, WORK), List.of(seek("rgn.seek")))
                            .preference()
                            .preference()
                            .status() == Status.MEMORY_LIMIT,
                    "separate conversion cap");
            require(registry.evaluate(input(BYTES, BYTES, 0), List.of(seek("rgn.seek")))
                            .preference()
                            .preference()
                            .status() == Status.WORK_LIMIT,
                    "no implicit work growth");
        }
        coordinated(true);
    }
    private static void coordinated(boolean limited) throws Exception {
        try (var fixture = new JniAvoidingExecutionContract.Fixture(0)) {
            var owner = BoundExecution.view(fixture.owner);
            var input = fixture.coordinated().permit().orElseThrow();
            var facts = input.peers().get(0);
            var offered = new PhaseCoordination.Peer(
                BoundExecution.view(fixture.peers.peer), facts.execution(), 1, facts.body(),
                facts.observationVersion(), facts.receiptSequence(), facts.trackingError());
            int[] reads = {0};
            List<PhaseCoordination.Peer> peers = new AbstractList<>() {
                @Override public int size() {
                    return 1;
                }
                @Override public PhaseCoordination.Peer get(int index) {
                    require(!limited && index == 0 && ++reads[0] == 1,
                            "Only one peer read after native byte preflight");
                    return offered;
                }
            };
            long wireBytes = 112 + 64; // Public x64 header and one peer record.
            var limits =
                new PhaseCoordination.Limits(1, BYTES, limited ? wireBytes - 1 : wireBytes);
            var permit = new PhaseCoordination.Permit(
                input.revision(), input.population(), input.frame(), input.body(),
                input.observationVersion(), input.sampledAt(), input.duration(), peers, limits);
            if (!limited) {
                var stale = new PhaseCoordination.Permit(
                    input.revision(),
                    new Revision(input.population().identity(), input.population().revision() + 1),
                    input.frame(), input.body(), input.observationVersion(), input.sampledAt(),
                    input.duration(), peers, limits);
                try {
                    owner.proposeCoordinated(fixture.driver.current, .25, fixture.peers.population,
                                             0, true, null, stale);
                    throw new AssertionError("stale permit passed the public input boundary");
                } catch (MovementExecution.ExecutionException failure) {
                    require(failure.status() == Status.STALE && reads[0] == 0 &&
                                fixture.driver.effects == 0,
                            "stale proof refused before traversal or effect");
                }
            }
            try {
                var result = owner.proposeCoordinated(
                    fixture.driver.current, .25, fixture.peers.population, 0, true, null, permit);
                require(!limited && reads[0] == 1 && result.conversionWork() == 1 &&
                            result.conversionPeakBytes() > 0,
                        "real coordinated public proposal and separate conversion metrics");
                apply(owner, fixture.driver, result.proposal().command().orElseThrow());
            } catch (MovementExecution.ExecutionException failure) {
                require(limited && failure.status() == Status.MEMORY_LIMIT &&
                            fixture.driver.effects == 0,
                        "public byte refusal before peers/effects");
            }
        }
    }
    private static void consumers() throws Exception {
        coordinated(false);
        try (var fixture = new JniAvoidingExecutionContract.Fixture(0)) {
            var execution = BoundExecution.view(fixture.owner);
            var proposal = execution.proposeAvoiding(fixture.driver.current, .25,
                                                     fixture.peers.population, 0, true);
            apply(execution, fixture.driver, proposal.command().orElseThrow());
        }
        for (int form = 0; form < 3; form++) {
            String key = form == 0   ? "rgn.greedy-shortcut"
                         : form == 1 ? "rgn.binding-host"
                                     : "host.bound-smoothing";
            try (var fixture = new JniSmoothingContract.Fixture(List.of(key), false);
                 var plan = BoundPlan.adopt(fixture.plan())) {
                var input = JniSmoothingContract.input(fixture.plan.sequence().orElseThrow(), false,
                                                       WORK, BYTES, List.of());
                var result =
                    form == 0 ? plan.smooth(input)
                    : form == 1
                        ? plan.smooth(input, (pass, maximumWork) -> JniSmoothingContract.keep(pass))
                        : withRegistry(plan, input);
                require(result.committed(), "all public smoothing call forms " + result);
            }
        }
        try (var fixture = new JniRegionalPlanContract.Fixture();
             var profile = fixture.selectedProfile();
             var guide = JniRegionalPlanContract.sourceGuide(2);
             var first = fixture.sourceWindow(guide, profile, 0)) {
            var plan = first.plan();
            ready(plan);
            var execution = plan.admit(EXECUTION);
            var permit = new Revision(801, 1);
            try (var next = fixture.sourceWindow(guide, profile, 1)) {
                ready(next.plan());
                require(execution.stageRegional(next.plan(), permit, BYTES) == Status.READY,
                        "public staging");
                expect(IllegalStateException.class, next.plan()::report);
            }
            var driver = driver();
            for (int step = 0; execution.regionalFrontier().isEmpty() && step < 32; step++)
                apply(execution, driver,
                      execution.propose(driver.current, .25).command().orElseThrow());
            require(execution.regionalFrontier().orElseThrow().permit().equals(permit),
                    "public settled regional frontier");
            JniRegionalPlanContract.disturbRegionalFrontier(driver);
            var renewed = new Revision(permit.identity(), permit.revision() + 1);
            var transfer = execution.proposeRegionalContinuation(driver.current, renewed);
            require(transfer.command().isPresent(), "renewal from observed deviation");
            apply(execution, driver, transfer.command().orElseThrow());
            journey(execution, driver);
            require(driver.current.state().position().x() == 4 &&
                        execution.regionalResidentBytes() == 0,
                    "consumed plan closes while windows stay valid until arrival");
        }
    }
    private static PlanSmoothing.Report withRegistry(BoundPlan plan, PlanSmoothing.Input input) {
        try (var registry = BoundSmoothingRegistry
                                .create(new SmoothingRegistry.Limits(8, 4096, BYTES, WORK, BYTES))
                                .registry()
                                .orElseThrow()) {
            require(registry.add("host.bound-smoothing",
                                 (pass, maximumWork) -> JniSmoothingContract.keep(pass))
                            .status() == Status.READY,
                    "public smoothing host registration");
            return plan.smoothWithRegistry(input, registry);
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
        default -> throw new IllegalArgumentException("Unknown category");
        }
        System.out.println("JNI public plan " + args[1] + " passed");
    }
}
