package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.NavigationShape;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.avoidance.AvoidanceAdmission;
import fr.vriege.rgn.navigation.avoidance.AvoidanceForecastAlgorithm;
import fr.vriege.rgn.navigation.avoidance.AvoidanceIntentCaptureStart;
import fr.vriege.rgn.navigation.avoidance.AvoidanceIntentConfig;
import fr.vriege.rgn.navigation.avoidance.AvoidanceIntentExecutionThread;
import fr.vriege.rgn.navigation.avoidance.AvoidanceIntentStatus;
import fr.vriege.rgn.navigation.avoidance.AvoidanceMotionIntent;
import fr.vriege.rgn.navigation.avoidance.OrcaAgentConfig;
import fr.vriege.rgn.navigation.avoidance.OrcaAvoidance;
import fr.vriege.rgn.navigation.avoidance.PreparedAvoidanceIntents;
import fr.vriege.rgn.navigation.movement.MovementController;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeVersion;
import java.util.List;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

/** Native owning capture, owner affinity and publication controls through FFM. */
final class JavaIntentPreparationTest {
    private JavaIntentPreparationTest() {}

    private static final float STEP = 1f / 60f;
    private static final Vec3 START = new Vec3(1.5f, 1.5f, 1.5f);
    private static final AgentProfile PROFILE =
            new AgentProfile(List.of(NavigationDomains.VOLUME), List.of(), .2f, .4f, 2, 8, 8, 64, 3, false);

    private static final class Fixture implements AutoCloseable {
        final OrcaAvoidance system;
        final MovementController controller;
        final long agent;
        final List<AvoidanceMotionIntent> intents;

        Fixture(RGN sdk) {
            system = sdk.createOrcaAvoidance(c -> c.timeStep(STEP));
            controller = sdk.createMovementController(PROFILE, MovementControllerConfig.defaults());
            try (var engine = sdk.createNavigationEngine()) {
                engine.buildVolume(
                        new TriangleMesh(new float[0]),
                        VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1));
                try (var routed = engine.createAgent(PROFILE, MovementControllerConfig.defaults())) {
                    routed.navigate(START, new Vec3(6.5f, 1.5f, 1.5f));
                    try (var plan = routed.motionPlan()) {
                        controller.setMotionPlan(plan);
                    }
                }
            }
            agent = system.addAgent(START, c -> c.maximumSpeed(PROFILE.maximumSpeed()));
            system.observeMotion(agent, PROFILE, MovementState.stationaryAt(START), c -> {});
            intents = List.of(new AvoidanceMotionIntent(agent, controller, 1));
        }

        PreparedAvoidanceIntents capture(AvoidanceIntentConfig config, AvoidanceIntentExecutionThread thread) {
            var captured =
                    system.captureIntents(intents, config, AvoidanceIntentCaptureStart.CONTROLLER_OBSERVATION, thread);
            require(
                    captured.work() != null && captured.result().status() == AvoidanceIntentStatus.SUCCESS,
                    "native Volume capture owns a complete continuous controller");
            require(!captured.work().ready() && captured.work().diagnostic().isEmpty(), "pending handle has no result");
            return captured.work();
        }

        Vec3 prepareCurrentCommand() {
            var command = controller.update(MovementState.stationaryAt(START), STEP);
            require(command.valid(), "current host command is valid");
            system.setPreferredVelocity(agent, command.desiredVelocity());
            return command.desiredVelocity();
        }

        @Override
        public void close() {
            controller.close();
            system.close();
        }
    }

    public static void main(String[] args) {
        run();
    }

    static void run() {
        var sdk = RGN.loadDefault();
        if (!sdk.version().capabilities().contains(NativeVersion.Capability.AVOIDANCE)) return;
        forecastStrategies(sdk);
        owningWorker(sdk);
        virtualOwnerIsRefused(sdk);
        callbackAffinityAndBorrow(sdk);
        cancellationAndRetention(sdk);
        staleAndAdmitted(sdk);
        correctedInitialAdmission(sdk);
        JavaNominalIntentSupportTest.run(sdk);
        requiredSteps(sdk);
        System.out.println(
                "Java intent preparation: owning worker, affinity, borrow, cancellation, retain and exact admission passed");
    }

    private static void forecastStrategies(RGN sdk) {
        long destinationSteps = 0;
        for (var algorithm : AvoidanceForecastAlgorithm.values()) {
            var config = AvoidanceIntentConfig.configured(c -> c.forecast(algorithm));
            require(config.forecastAlgorithm() == algorithm, "fluent forecast selection is retained");
            try (var fixture = new Fixture(sdk);
                    var job = fixture.capture(config, AvoidanceIntentExecutionThread.OWNER)) {
                job.execute();
                var result = job.diagnostic().orElseThrow();
                require(result.status() == AvoidanceIntentStatus.SUCCESS, "native forecast strategy succeeds");
                if (algorithm == AvoidanceForecastAlgorithm.DESTINATION) destinationSteps = result.forecastSteps();
                else
                    require(
                            result.forecastSteps() < destinationSteps,
                            "Java selects the shorter stopping rollout in native code");
            }
        }
    }

    private static void requiredSteps(RGN sdk) {
        try (var fixture = new Fixture(sdk)) {
            fixture.prepareCurrentCommand();
            var started =
                    fixture.system.beginIntentStep(fixture.intents, c -> {}, AvoidanceIntentExecutionThread.WORKER);
            require(
                    started.work() == null && started.result().applied(),
                    "fast physical step completes without a forecast job through FFM");
        }
        for (boolean stale : new boolean[] {false, true}) {
            try (var fixture = new Fixture(sdk)) {
                fixture.prepareCurrentCommand();
                long obstacle =
                        fixture.system.addAgent(START, c -> c.maximumSpeed(0).shape(NavigationShape.sphere(.2f)));
                var sources = List.of(fixture.intents.getFirst(), new AvoidanceMotionIntent(obstacle, null, 1));
                var started = fixture.system.beginIntentStep(sources, c -> {}, AvoidanceIntentExecutionThread.WORKER);
                require(
                        started.work() != null && !started.result().applied(),
                        "blocked required step returns owned pending work");
                try (var work = started.work()) {
                    onWorker(work::execute);
                    if (stale) fixture.system.setPosition(fixture.agent, START);
                    var finished = work.finishStepIn(fixture.system, sources, c -> {});
                    require(!finished.applied(), "conflicting or invalidated step cannot move bodies");
                    require(
                            !stale || finished.status() == AvoidanceIntentStatus.STALE,
                            "even restoring the same position invalidates a suspended step");
                    require(
                            fixture.system.motionState(fixture.agent).position().equals(START),
                            "required work never publishes partial movement through FFM");
                }
            }
        }
    }

    private static void owningWorker(RGN sdk) {
        PreparedAvoidanceIntents captured;
        try (var fixture = new Fixture(sdk)) {
            captured = fixture.capture(AvoidanceIntentConfig.defaults(), AvoidanceIntentExecutionThread.WORKER);
        }
        try (var job = captured) {
            onWorker(() -> {
                rejectedClose(job);
                job.execute();
                rejectedClose(job);
            });
            require(
                    job.ready() && job.diagnostic().orElseThrow().status() == AvoidanceIntentStatus.SUCCESS,
                    "worker executes after source solver/controller/plan/provider handles close");
        }
        captured.close();
        try {
            captured.execute();
            throw new AssertionError("execution borrowed a closed handle");
        } catch (IllegalStateException expected) {
        }
    }

    private static void virtualOwnerIsRefused(RGN sdk) {
        try (var fixture = new Fixture(sdk)) {
            onVirtualThread(() -> {
                try {
                    fixture.system.captureIntents(
                            fixture.intents,
                            AvoidanceIntentConfig.defaults(),
                            AvoidanceIntentCaptureStart.CONTROLLER_OBSERVATION,
                            AvoidanceIntentExecutionThread.WORKER);
                    throw new AssertionError("virtual owner reached native capture");
                } catch (IllegalStateException expected) {
                    require(expected.getMessage().contains("platform thread"), "owner refusal precedes native capture");
                }
            });
            require(
                    fixture.system.motionState(fixture.agent).position().equals(START),
                    "virtual owner refusal has no movement");
            try (var job = fixture.capture(AvoidanceIntentConfig.defaults(), AvoidanceIntentExecutionThread.WORKER)) {
                onVirtualThread(job::execute);
                require(
                        job.diagnostic().orElseThrow().status() == AvoidanceIntentStatus.SUCCESS,
                        "explicit worker execution allows a virtual worker with a platform owner");
            }
        }
    }

    private static void callbackAffinityAndBorrow(RGN sdk) {
        var executing = new AtomicReference<PreparedAvoidanceIntents>();
        var refusedCloses = new AtomicInteger();
        var oracle = new TrajectoryConstraint() {
            public TrajectoryConstraintStamp stamp() {
                return new TrajectoryConstraintStamp(NavigationDomains.VOLUME, 991, 1);
            }

            public boolean contains(Vec3 point) {
                return true;
            }

            public boolean permitsSegment(Vec3 from, Vec3 to, float radius) {
                var borrowed = executing.get();
                if (borrowed != null) {
                    rejectedClose(borrowed);
                    refusedCloses.incrementAndGet();
                }
                return true;
            }
        };
        try (var fixture = new Fixture(sdk);
                var support = sdk.retainConstraint(oracle)) {
            fixture.system.observeMotion(
                    fixture.agent,
                    PROFILE,
                    MovementState.stationaryAt(START),
                    c -> c.support(support, PROFILE.radius()));
            var denied = fixture.system.captureIntents(
                    fixture.intents,
                    AvoidanceIntentConfig.defaults(),
                    AvoidanceIntentCaptureStart.CONTROLLER_OBSERVATION,
                    AvoidanceIntentExecutionThread.WORKER);
            require(
                    denied.work() == null && denied.result().status() == AvoidanceIntentStatus.UNSUPPORTED_CAPABILITY,
                    "host callback without concurrent capability is refused before worker scheduling");
            try (var ownerJob =
                    fixture.capture(AvoidanceIntentConfig.defaults(), AvoidanceIntentExecutionThread.OWNER)) {
                executing.set(ownerJob);
                ownerJob.execute();
                executing.set(null);
                require(
                        ownerJob.diagnostic().orElseThrow().status() == AvoidanceIntentStatus.SUCCESS
                                && refusedCloses.get() > 0
                                && !ownerJob.isClosed(),
                        "callback cannot close owner handle during its execute borrow");
            }
        }
    }

    private static void cancellationAndRetention(RGN sdk) {
        for (boolean cancelBeforeRetain : new boolean[] {true, false}) {
            try (var fixture = new Fixture(sdk);
                    var cancellation = sdk.cancellationToken()) {
                var config = AvoidanceIntentConfig.configured(
                        c -> c.control(ExecutionControl.defaults().cancellation(cancellation)));
                try (var job = fixture.capture(config, AvoidanceIntentExecutionThread.WORKER)) {
                    onWorker(job::execute);
                    fixture.prepareCurrentCommand();
                    if (cancelBeforeRetain) cancellation.cancel();
                    require(
                            job.retainIn(fixture.system) != cancelBeforeRetain,
                            "preparation cancellation applies until successful retain");
                    require(
                            fixture.system.motionState(fixture.agent).position().equals(START),
                            "retain never moves body");
                    if (!cancelBeforeRetain) {
                        cancellation.cancel();
                        try (var liveCancellation = sdk.cancellationToken()) {
                            liveCancellation.cancel();
                            var blocked = fixture.system.stepWithIntents(
                                    fixture.intents,
                                    c -> c.control(ExecutionControl.defaults().cancellation(liveCancellation)));
                            require(
                                    !blocked.applied()
                                            && blocked.status() == AvoidanceIntentStatus.INTERRUPTED
                                            && fixture.system
                                                    .motionState(fixture.agent)
                                                    .position()
                                                    .equals(START),
                                    "live step cancellation blocks a previously retained candidate");
                        }
                        var step = fixture.system.stepWithIntents(fixture.intents, AvoidanceIntentConfig.defaults());
                        require(
                                step.applied() && step.status() != AvoidanceIntentStatus.INTERRUPTED,
                                "job cancellation after retain does not revoke published candidate");
                    }
                }
            }
        }
        try (var fixture = new Fixture(sdk);
                var cancellation = sdk.cancellationToken()) {
            var config = AvoidanceIntentConfig.configured(
                    c -> c.control(ExecutionControl.defaults().cancellation(cancellation)));
            try (var job = fixture.capture(config, AvoidanceIntentExecutionThread.WORKER)) {
                onWorker(job::execute);
                fixture.prepareCurrentCommand();
                cancellation.cancel();
                var refused = job.admitIn(fixture.system, fixture.intents, AvoidanceIntentConfig.defaults(), 0);
                require(
                        !refused.applied()
                                && refused.status() == AvoidanceIntentStatus.INTERRUPTED
                                && fixture.system
                                        .motionState(fixture.agent)
                                        .position()
                                        .equals(START),
                        "explicit physical admission retains job cancellation until commit");
            }
            var refused = fixture.system.captureIntents(
                    fixture.intents,
                    config,
                    AvoidanceIntentCaptureStart.PREPARED_COMMAND,
                    AvoidanceIntentExecutionThread.WORKER);
            require(
                    refused.work() == null && refused.result().status() == AvoidanceIntentStatus.INTERRUPTED,
                    "cancelled capture publishes no owning handle");
        }
    }

    private static void correctedInitialAdmission(RGN sdk) {
        var config = AvoidanceIntentConfig.configured(c -> c.forecast(AvoidanceForecastAlgorithm.STOPPING));
        for (boolean changedPreference : new boolean[] {false, true}) {
            try (var fixture = new Fixture(sdk)) {
                var requested = fixture.prepareCurrentCommand();
                var fixedPosition = new Vec3(
                        START.x() + OrcaAgentConfig.defaults().shape().radius() + PROFILE.radius() + .0001f,
                        START.y(),
                        START.z());
                long fixed = fixture.system.addAgent(
                        fixedPosition,
                        c -> c.shape(NavigationShape.sphere(PROFILE.radius())).maximumSpeed(0));
                fixture.system.observeMotion(fixed, PROFILE, MovementState.stationaryAt(fixedPosition), c -> {});
                var sources = List.of(fixture.intents.getFirst(), new AvoidanceMotionIntent(fixed, null, 1));
                var captured = fixture.system.captureIntents(
                        sources,
                        config,
                        AvoidanceIntentCaptureStart.PREPARED_COMMAND,
                        AvoidanceIntentExecutionThread.OWNER);
                require(captured.work() != null, "Java captures the corrected group");
                try (var work = captured.work()) {
                    work.execute();
                    require(
                            work.diagnostic().orElseThrow().status() == AvoidanceIntentStatus.SUCCESS,
                            "native corrected forecast succeeds through FFM: "
                                    + work.diagnostic().orElseThrow());
                    if (changedPreference) fixture.system.setPreferredVelocity(fixture.agent, Vec3.ZERO);
                    var result = work.admitIn(fixture.system, sources, config, 0);
                    if (changedPreference)
                        require(
                                !result.applied()
                                        && result.status() == AvoidanceIntentStatus.STALE
                                        && fixture.system
                                                .motionState(fixture.agent)
                                                .position()
                                                .equals(START),
                                "Java preference mutation refuses without physical publication");
                    else
                        require(
                                result.admission() == AvoidanceAdmission.FORECAST
                                        && !fixture.system
                                                .motionState(fixture.agent)
                                                .velocity()
                                                .equals(requested),
                                "Java admits a certified correction of an unchanged request");
                    require(
                            fixture.system.motionState(fixed).position().equals(fixedPosition)
                                    && fixture.system
                                            .motionState(fixed)
                                            .velocity()
                                            .equals(Vec3.ZERO),
                            "Java fixed neighbour remains stationary");
                }
            }
        }
        System.out.println("java_corrected_initial_admissions=2");
    }

    private static void staleAndAdmitted(RGN sdk) {
        for (boolean stale : new boolean[] {true, false}) {
            try (var fixture = new Fixture(sdk);
                    var job =
                            fixture.capture(AvoidanceIntentConfig.defaults(), AvoidanceIntentExecutionThread.WORKER)) {
                onWorker(job::execute);
                fixture.prepareCurrentCommand();
                var intents = stale
                        ? List.of(new AvoidanceMotionIntent(fixture.agent, fixture.controller, 2))
                        : fixture.intents;
                var result = job.admitIn(fixture.system, intents, AvoidanceIntentConfig.defaults(), 0);
                if (stale)
                    require(
                            !result.applied()
                                    && result.status() == AvoidanceIntentStatus.STALE
                                    && fixture.system
                                            .motionState(fixture.agent)
                                            .position()
                                            .equals(START),
                            "revision mismatch refuses atomically");
                else
                    require(
                            result.applied()
                                    && result.admission() == AvoidanceAdmission.FORECAST
                                    && !fixture.system
                                            .motionState(fixture.agent)
                                            .position()
                                            .equals(START),
                            "exact current suffix publishes one native physical group step");
            }
        }
    }

    private static void onVirtualThread(Runnable operation) {
        var failure = new AtomicReference<Throwable>();
        Thread thread = Thread.ofVirtual().start(() -> {
            try {
                operation.run();
            } catch (Throwable error) {
                failure.set(error);
            }
        });
        try {
            thread.join();
        } catch (InterruptedException error) {
            Thread.currentThread().interrupt();
            throw new AssertionError("interrupted while joining virtual owner contract", error);
        }
        if (failure.get() != null) throw new AssertionError("virtual thread contract", failure.get());
    }

    private static void onWorker(Runnable operation) {
        try (var executor = Executors.newSingleThreadExecutor()) {
            executor.submit(operation).get(30, TimeUnit.SECONDS);
        } catch (Exception failure) {
            throw new AssertionError("worker contract", failure);
        }
    }

    private static void rejectedClose(PreparedAvoidanceIntents work) {
        try {
            work.close();
            throw new AssertionError("wrong-thread or borrowed close was accepted");
        } catch (IllegalStateException expected) {
            require(!work.isClosed(), "rejected close preserves live handle");
        }
    }

    private static void require(boolean condition, String why) {
        if (!condition) throw new AssertionError(why);
    }
}
