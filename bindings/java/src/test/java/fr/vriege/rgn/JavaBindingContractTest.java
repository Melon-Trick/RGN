package fr.vriege.rgn;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.NavigationActions;
import fr.vriege.rgn.navigation.NavigationDomains;
import fr.vriege.rgn.navigation.SearchAlgorithm;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementPredictionMode;
import fr.vriege.rgn.navigation.movement.MovementProgressStatus;
import fr.vriege.rgn.navigation.query.AsyncPathQuery;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.query.QueryState;
import fr.vriege.rgn.navigation.scheduler.SchedulerConfig;
import fr.vriege.rgn.navigation.trajectory.MotionPlanConfig;
import fr.vriege.rgn.navigation.trajectory.MotionPlanDiagnostics;
import fr.vriege.rgn.navigation.trajectory.MotionPlanStatus;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConfig;
import fr.vriege.rgn.navigation.trajectory.TrajectoryFittingStatus;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.nio.file.Path;
import java.time.Duration;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

/** Dependency-free unit contract checks for immutable Java-side API values. */
public final class JavaBindingContractTest {
    private JavaBindingContractTest() {}

    /** Runs all Java-only API contract checks. */
    public static void main(String[] arguments) {
        run();
        System.out.println("RGN Java API contract tests passed");
    }

    public static void run() {
        require(
                NavigationDomains.GROUND == 0x0ef84bd5aa7b6f5dL
                        && NavigationDomains.VOLUME == 0x659c29f6bd517fc4L
                        && NavigationDomains.SURFACE == 0xa1586a09a6d2d7f1L
                        && NavigationActions.JUMP == 0x3c26be874775d41aL
                        && NavigationActions.GUIDED == 0xe68ba7275b1af162L
                        && NavigationActions.GROUND_LINK == 0x4d362970b60fb5c0L,
                "persisted built-in identities must survive product renames");
        JavaGroundZeroBoundsTest.runContracts();
        JavaGroundDomainBoundsTest.runContracts();
        JavaResourceLifecycleTest.run();
        JavaInvocationContractTest.run();
        JavaBoundedCbsContract.verifyTransport();
        MotionPlanConfig motion = MotionPlanConfig.defaults();
        expectThrows(IllegalArgumentException.class, () -> motion.withMaximumCorridorTriangles(0));
        expectThrows(IllegalArgumentException.class, () -> motion.withMaximumSteeringRefinements(-1));
        expectThrows(IllegalArgumentException.class, () -> motion.withMaximumSurfaceDeviation(Float.NaN));
        expectThrows(IllegalArgumentException.class, () -> motion.withMaximumSurfaceDeviation(Float.POSITIVE_INFINITY));
        expectThrows(IllegalArgumentException.class, () -> motion.withMaximumSurfaceDeviation(-1));
        expectThrows(NullPointerException.class, () -> motion.withFitting(null));
        expectThrows(
                NullPointerException.class,
                () -> MovementControllerConfig.defaults().withMotionPlan(null));
        MovementControllerConfig follower = new MovementControllerConfig(0.1F, 4, 3, 0.2F, 5, 0.5F);
        expectThrows(IllegalArgumentException.class, () -> follower.arrivalRadius(Float.NaN));
        expectThrows(IllegalArgumentException.class, () -> follower.arrivalRadius(-1));
        require(
                follower.arrivalRadius(6)
                                        .predictionSteps(8)
                                        .withMotionPlan(motion)
                                        .arrivalTolerance()
                                == 6
                        && follower.arrivalRadius(6).waypointTolerance() == .1F,
                "final arrival radius survives chained policies without changing waypoint tracking");
        expectThrows(IllegalArgumentException.class, () -> follower.predictionSteps(-1));
        expectThrows(NullPointerException.class, () -> follower.predictionMode(null));
        expectThrows(IllegalArgumentException.class, () -> MovementPredictionMode.fromNative(-1));
        expectThrows(IllegalArgumentException.class, () -> MovementPredictionMode.fromNative(2));
        require(
                follower.predictionMode() == MovementPredictionMode.TRACKING,
                "legacy constructors preserve tracking prediction");
        var braking = follower.predictionMode(MovementPredictionMode.BRAKING_PREFIX)
                .arrivalRadius(6)
                .predictionSteps(17)
                .withMotionPlan(motion);
        require(
                braking.predictionMode() == MovementPredictionMode.BRAKING_PREFIX,
                "all fluent policy copies retain the explicitly chosen prediction mode");
        require(
                follower.predictionSteps(0).withMotionPlan(motion).maximumPredictionSteps() == 0,
                "replacing a motion policy must preserve disabled physical prediction");
        try (var arena = Arena.ofConfined()) {
            var nativePolicy = arena.allocate(NativeAbi.Size.CONTROLLER_CONFIG, 8);
            NativeControllerCodec.writeControllerConfig(nativePolicy, follower.predictionSteps(17));
            require(
                    nativePolicy.get(JAVA_LONG, NativeAbi.ControllerConfig.MAXIMUM_PREDICTION_STEPS) == 17,
                    "physical prediction budget must reach the native layout");
            NativeControllerCodec.writeControllerConfig(nativePolicy, follower.arrivalRadius(6));
            require(
                    nativePolicy.get(JAVA_FLOAT, NativeAbi.ControllerConfig.ARRIVAL_TOLERANCE) == 6,
                    "final arrival radius must reach the native layout");
            for (var mode : MovementPredictionMode.values()) {
                require(
                        MovementPredictionMode.fromNative(mode.nativeValue()) == mode,
                        "prediction mode identities roundtrip");
                NativeControllerCodec.writeControllerConfig(nativePolicy, braking.predictionMode(mode));
                require(
                        nativePolicy.get(JAVA_INT, NativeAbi.ControllerConfig.PREDICTION_MODE) == mode.nativeValue(),
                        "explicit prediction mode reaches the native ABI tail");
            }
        }
        MovementControllerConfig changed = follower.withMotionPlan(motion.withMaximumCorridorTriangles(1));
        require(
                changed.waypointTolerance() == follower.waypointTolerance()
                        && changed.lookAheadDistance() == follower.lookAheadDistance()
                        && changed.slowdownDistance() == follower.slowdownDistance()
                        && changed.minimumProgressDistance() == follower.minimumProgressDistance()
                        && changed.stallTimeoutSeconds() == follower.stallTimeoutSeconds()
                        && changed.maximumProgressSampleSeconds() == follower.maximumProgressSampleSeconds()
                        && follower.motionPlan().equals(motion),
                "motion policy replacement must preserve every follower/progress field and the original value");
        MotionPlanStatus[] motionStatuses = {
            MotionPlanStatus.INVALID,
            MotionPlanStatus.CERTIFIED_GROUND,
            MotionPlanStatus.MISSING_CORRIDOR,
            MotionPlanStatus.REQUIRES_ACTION_SPLIT,
            MotionPlanStatus.INCOMPATIBLE_BODY,
            MotionPlanStatus.INVALID_CORRIDOR,
            MotionPlanStatus.FITTING_FAILED,
            MotionPlanStatus.COMPOSITE,
            MotionPlanStatus.CERTIFIED_PROVIDER,
            MotionPlanStatus.BUDGET_EXCEEDED,
            MotionPlanStatus.DISCRETE
        };
        TrajectoryFittingStatus[] fittingStatuses = {
            TrajectoryFittingStatus.NOT_ATTEMPTED, TrajectoryFittingStatus.SUCCESS,
            TrajectoryFittingStatus.INVALID_SETTINGS, TrajectoryFittingStatus.INVALID_PATH,
            TrajectoryFittingStatus.NO_COLLISION_FREE_CURVE, TrajectoryFittingStatus.SAMPLE_BUDGET_EXCEEDED,
            TrajectoryFittingStatus.CUSTOM_SMOOTHING_FAILED
        };
        for (int value = 0; value < fittingStatuses.length; value++) {
            require(
                    TrajectoryFittingStatus.fromNative(value) == fittingStatuses[value],
                    "fitting status must follow explicit C values");
        }
        require(
                TrajectoryFittingStatus.fromNative(-1) == TrajectoryFittingStatus.UNKNOWN
                        && TrajectoryFittingStatus.fromNative(7) == TrajectoryFittingStatus.UNKNOWN
                        && TrajectoryFittingStatus.fromNative(Integer.MAX_VALUE) == TrajectoryFittingStatus.UNKNOWN,
                "an unknown fitter result must never claim success");
        expectThrows(NullPointerException.class, () -> new MotionPlanDiagnostics(null, Optional.empty()));
        expectThrows(
                NullPointerException.class,
                () -> new MotionPlanDiagnostics(TrajectoryFittingStatus.NOT_ATTEMPTED, null));
        for (int value = 0; value < motionStatuses.length; value++) {
            require(
                    MotionPlanStatus.fromNative(value) == motionStatuses[value],
                    "motion-plan status must follow the C ABI mapping");
        }
        require(
                MotionPlanStatus.fromNative(-1) == MotionPlanStatus.UNKNOWN
                        && MotionPlanStatus.fromNative(11) == MotionPlanStatus.UNKNOWN
                        && MotionPlanStatus.fromNative(Integer.MAX_VALUE) == MotionPlanStatus.UNKNOWN,
                "an unknown motion-plan status must never claim certification");
        expectThrows(IllegalArgumentException.class, () -> new Vec3(Float.NaN, 0.0F, 0.0F));
        expectThrows(IllegalArgumentException.class, () -> new Bounds3(Vec3.FORWARD, Vec3.ZERO));
        require(new Bounds3(Vec3.ZERO, Vec3.ZERO).min().equals(Vec3.ZERO), "point bounds match native Aabb");
        var planeBounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 0));
        require(planeBounds.max().z() == 0, "planar geometry bounds match native Aabb");
        expectThrows(IllegalArgumentException.class, () -> VolumeConfig.defaults(planeBounds, 1));
        expectThrows(
                IllegalArgumentException.class,
                () -> VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(1.0F, 1.0F, 1.0F)), 0.0F));
        expectThrows(IllegalArgumentException.class, () -> new SchedulerConfig(0, 1));
        expectThrows(
                IllegalArgumentException.class,
                () -> new AsyncPathQuery(
                        PathQuery.between(Vec3.ZERO, Vec3.FORWARD), 0, Duration.ZERO, Duration.ofSeconds(-1)));
        expectThrows(
                IllegalArgumentException.class,
                () -> PathQuery.between(Vec3.ZERO, Vec3.FORWARD).withSmoothing(-1));
        expectThrows(
                IllegalArgumentException.class,
                () -> PathQuery.between(Vec3.ZERO, Vec3.FORWARD).withAgentRadius(-0.1F));
        expectThrows(IllegalArgumentException.class, () -> new TrajectoryConfig(0.0F, 1.0F, 0.0F, 0.0F, 1, 0));
        expectThrows(IllegalArgumentException.class, () -> new TrajectoryConfig(0.0F, 3.0F, 0.5F, 0.025F, 64, 12));
        expectThrows(IllegalArgumentException.class, () -> new TrajectoryConfig(0.0F, 1.0F, 0.5F, 0.0F, 64, 12));
        expectThrows(IllegalArgumentException.class, () -> new TrajectoryConfig(0.0F, 1.0F, 0.5F, 0.025F, 1, 12));
        expectThrows(IllegalArgumentException.class, () -> new TrajectoryConfig(0.0F, 1.0F, 0.5F, 0.025F, 64, 0));
        expectThrows(IllegalArgumentException.class, () -> new MovementControllerConfig(-1.0F, 0.0F, 0.0F));
        expectThrows(IllegalArgumentException.class, () -> RGN.load(Path.of("definitely-missing-native-library")));

        List<Long> mutableDomains = new ArrayList<>(List.of(7L));
        AgentProfile profile = new AgentProfile(
                mutableDomains, List.of(11L), 0.5F, 1.8F, 4.0F, 8.0F, 12.0F, 64.0F, (float) Math.PI, false);
        mutableDomains.add(9L);
        require(profile.domains().equals(List.of(7L)), "agent domains must be defensively copied");
        expectThrows(
                UnsupportedOperationException.class, () -> profile.domains().add(13L));

        PathQuery defaults = PathQuery.between(Vec3.ZERO, Vec3.FORWARD);
        require(
                defaults.algorithm() == SearchAlgorithm.LAZY_THETA_STAR,
                "default search algorithm changed unexpectedly");
        require(defaults.maximumExpandedNodes() > 0L, "default node budget must be positive");
        PathQuery sized = defaults.withAgentRadius(0.4F);
        require(sized.agentRadius() == 0.4F, "agent-radius convenience method must update the radius");
        require(sized.algorithm() == defaults.algorithm(), "agent-radius convenience method must preserve policy");
        require(
                NativeStatus.fromNative(Integer.MAX_VALUE) == NativeStatus.UNKNOWN,
                "unknown native status must remain forward compatible");
        require(
                QueryState.fromNative(Integer.MAX_VALUE) == QueryState.UNKNOWN,
                "unknown query state must remain forward compatible");
        require(
                MovementProgressStatus.fromNative(Integer.MAX_VALUE) == MovementProgressStatus.UNKNOWN,
                "unknown movement progress status must remain forward compatible");
    }

    private static void expectThrows(Class<? extends Throwable> type, ThrowingRunnable operation) {
        try {
            operation.run();
        } catch (Throwable throwable) {
            if (type.isInstance(throwable)) {
                return;
            }
            throw new AssertionError("expected " + type.getSimpleName() + " but received " + throwable, throwable);
        }
        throw new AssertionError("expected " + type.getSimpleName());
    }

    private static void require(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }

    @FunctionalInterface
    private interface ThrowingRunnable {
        void run();
    }
}
