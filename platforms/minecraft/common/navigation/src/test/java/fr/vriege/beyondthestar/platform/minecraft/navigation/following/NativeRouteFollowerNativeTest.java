package fr.vriege.beyondthestar.platform.minecraft.navigation.following;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.engine.NavigationEngine;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.beyondthestar.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.movement.MovementSupport;
import fr.vriege.beyondthestar.navigation.trajectory.MotionPlanStatus;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.platform.minecraft.contract.config.MinecraftNavigationSettings;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementIntent;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.MovementMode;
import fr.vriege.beyondthestar.platform.minecraft.contract.movement.PlayerMovementCapabilities;
import fr.vriege.beyondthestar.platform.minecraft.contract.player.PlayerFrame;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementGuidanceEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.movement.MovementIntentEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationCompletedEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.navigation.NavigationFailureEvent;
import fr.vriege.beyondthestar.platform.minecraft.event.player.PlayerFrameEvent;
import fr.vriege.beyondthestar.platform.minecraft.navigation.bootstrap.NativeLibraryBootstrap;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.MinecraftNavigationProfile;
import fr.vriege.beyondthestar.platform.minecraft.navigation.config.RouteFollowerConfig;
import fr.vriege.beyondthestar.platform.minecraft.runtime.EventRouter;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Tag;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.EnumSource;
import org.junit.jupiter.params.provider.ValueSource;

/** Real ABI/Engine and event routing, simulated positions: not a test of Minecraft's physics. */
@Tag("native")
final class NativeRouteFollowerNativeTest {
    @ParameterizedTest
    @ValueSource(booleans = {false, true})
    void previewPreservesATurnAndTheExplicitDiscreteFallback(boolean exhaustFitting) {
        try (NavigationEngine engine = NativeLibraryBootstrap.load().createNavigationEngine()) {
            engine.buildGround(
                    new TriangleMesh(new float[] {
                        -4, -2, 0, 2, 2, 0, -4, 2, 0, -4, -2, 0, 2, -2, 0, 2, 2, 0,
                        -2, 2, 0, 2, 8, 0, -2, 8, 0, -2, 2, 0, 2, 2, 0, 2, 8, 0
                    }),
                    new Bounds3(new Vec3(-4, -2, -1), new Vec3(2, 8, 3)),
                    config().withMaximumGeneratedLinks(0));
            var controller = MovementControllerConfig.defaults();
            if (exhaustFitting) {
                var fitting = controller.motionPlan().fitting();
                controller = controller.withMotionPlan(controller
                        .motionPlan()
                        .withFitting(new TrajectoryConfig(
                                fitting.agentRadius(),
                                fitting.tangentScale(),
                                fitting.maximumChordLength(),
                                fitting.maximumCurveDeviation(),
                                2,
                                fitting.maximumRepairIterations())));
            }
            try (var agent = engine.createAgent(MinecraftNavigationProfile.agent(config()), controller)) {
                agent.navigate(new Vec3(-3, 0, 0), new Vec3(0, 7, 0));
                try (var plan = agent.motionPlan();
                        var leaf = plan.segment(0)) {
                    assertEquals(1, plan.segmentCount());
                    var preview = MinecraftMotionPlanMapper.capture(
                            plan,
                            PlayerMovementCapabilities.vanilla(),
                            new MinecraftNavigationSettings.Preview(0.1F, 256));
                    assertFalse(preview.truncated());
                    assertEquals(1, preview.segments().size());
                    var points = preview.segments().getFirst().points();
                    if (exhaustFitting || leaf.plan().info().status() == MotionPlanStatus.FITTING_FAILED) {
                        assertFalse(preview.segments().getFirst().curveSamples());
                        assertEquals(
                                MotionPlanStatus.FITTING_FAILED,
                                leaf.plan().info().status());
                        assertEquals(preview.route(), points, "fallback must preserve the original route verbatim");
                    } else {
                        assertEquals(
                                MotionPlanStatus.CERTIFIED_GROUND,
                                leaf.plan().info().status(),
                                leaf.plan().diagnostics() + " route=" + preview.route());
                        boolean curved = false;
                        for (int sample = 0; sample < points.size() - 1; sample++) {
                            var nativeSample = leaf.plan().sample((float) (sample * (double) 0.1F));
                            assertEquals(point(nativeSample.position()), points.get(sample));
                            curved |= nativeSample.curvature() > 0.001F;
                        }
                        assertTrue(curved, "the fixture must actually exercise a curved native turn");
                    }
                }
            }
        }
    }

    @Test
    void previewSamplesNativeLeavesWithoutJoiningAcrossTheJump() {
        try (NavigationEngine engine = engine();
                var agent = engine.createAgent(
                        MinecraftNavigationProfile.agent(config()), MovementControllerConfig.defaults())) {
            agent.navigate(new Vec3(-2, 0, 0), new Vec3(2, 0, 0));
            try (var plan = agent.motionPlan()) {
                var settings = new MinecraftNavigationSettings.Preview(0.1F, 128);
                var preview = MinecraftMotionPlanMapper.capture(plan, PlayerMovementCapabilities.vanilla(), settings);
                assertFalse(preview.truncated());
                assertEquals(3, preview.segments().size());
                for (int index = 0; index < 2; index++) {
                    try (var leaf = plan.segment(index)) {
                        var displayed = preview.segments().get(index * 2);
                        assertTrue(displayed.curveSamples());
                        assertEquals(MovementMode.WALK, displayed.mode());
                        assertTrue(
                                displayed.points().size() > 2,
                                "the display must sample the curve, not its raw endpoints");
                        assertEquals(point(leaf.plan().sample(0).position()), displayed.from());
                        assertEquals(
                                point(leaf.plan().sample(0.1F).position()),
                                displayed.points().get(1));
                        assertEquals(
                                point(leaf.plan()
                                        .sample(leaf.plan().info().curve().length())
                                        .position()),
                                displayed.to());
                    }
                }
                var departure = plan.departure(0).orElseThrow();
                var displayedAction = preview.segments().get(1);
                assertEquals(MovementMode.JUMP, displayedAction.mode());
                assertFalse(displayedAction.curveSamples());
                assertEquals(List.of(point(departure.takeoff()), point(departure.landing())), displayedAction.points());
                assertEquals(preview.segments().get(0).to(), displayedAction.from());
                assertEquals(displayedAction.to(), preview.segments().get(2).from());

                var limited = MinecraftMotionPlanMapper.capture(
                        plan, PlayerMovementCapabilities.vanilla(), new MinecraftNavigationSettings.Preview(0.1F, 3));
                assertTrue(limited.truncated());
                assertEquals(1, limited.segments().size());
                assertEquals(
                        preview.segments().getFirst().points().subList(0, 3),
                        limited.segments().getFirst().points());
                assertTrue(agent.pendingAction().isEmpty(), "rendering must not start an action or advance execution");
                var repeated = MinecraftMotionPlanMapper.capture(plan, PlayerMovementCapabilities.vanilla(), settings);
                assertEquals(preview, repeated, "a truncated capture must not mutate the native plan");
            }
        }
    }

    @ParameterizedTest
    @CsvSource({"0,0", "90,0", "-90,0", "179,0", "-179,0", "0,30", "0,-30"})
    void preservesNativeFacingInsteadOfLookingAtTheSteeringTarget(float yaw, float pitch) {
        try (NavigationEngine engine = engine();
                var reference = engine.createAgent(
                        MinecraftNavigationProfile.agent(config()), MovementControllerConfig.defaults());
                NativeRouteFollower follower = new NativeRouteFollower(RouteFollowerConfig.defaults())) {
            var agent =
                    engine.createAgent(MinecraftNavigationProfile.agent(config()), MovementControllerConfig.defaults());
            Vec3 start = new Vec3(-2, -1, 0);
            Vec3 goal = new Vec3(-1, 1, 0);
            reference.navigate(start, goal);
            agent.navigate(start, goal);
            follower.follow(agent, 12, 5.612F, 0.35, config().cellHeight());

            double radians = Math.toRadians(yaw);
            double pitchRadians = Math.toRadians(pitch);
            var expected = reference
                    .update(
                            new MovementState(
                                    start,
                                    new Vec3(0, 0, 0),
                                    new Vec3(0, 0, 0),
                                    new Vec3(
                                            (float) (-Math.sin(radians) * Math.cos(pitchRadians)),
                                            (float) (Math.cos(radians) * Math.cos(pitchRadians)),
                                            (float) -Math.sin(pitchRadians)),
                                    new Vec3(0, 0, 1),
                                    MovementSupport.SUPPORTED),
                            0.05F)
                    .movement();
            assertTrue(expected.valid());
            WorldVector expectedFacing = point(expected.desiredForward()).normalized();
            WorldVector steeringFacing =
                    point(expected.target()).subtract(point(start)).normalized();
            assertTrue(
                    expectedFacing.subtract(steeringFacing).lengthSquared() > 0.01,
                    "fixture must separate native facing from the positional steering target");

            List<MovementIntent> intents = new ArrayList<>();
            List<NavigationFailureEvent> failures = new ArrayList<>();
            EventRouter router = new EventRouter();
            follower.install(router);
            router.subscribe(MovementIntentEvent.class, 0, (event, publisher) -> intents.add(event.intent()));
            router.subscribe(NavigationFailureEvent.class, 0, (event, publisher) -> failures.add(event));
            router.seal();
            router.publish(new PlayerFrameEvent(
                    0, new PlayerFrame(0, 0.05F, point(start), WorldVector.ZERO, yaw, pitch, true, false, true)));
            assertTrue(failures.isEmpty(), failures.toString());
            assertEquals(1, intents.size());
            var intent = intents.getFirst();
            assertTrue(intent.active());
            assertTrue(
                    intent.cameraSupportDirection().subtract(expectedFacing).lengthSquared() < 1.0E-10,
                    "Minecraft must preserve the native facing, including its turn-rate limit");
            assertTrue(
                    intent.worldDirection()
                                    .subtract(point(expected.desiredDirection()).normalizedHorizontal())
                                    .lengthSquared()
                            < 1.0E-10,
                    "camera anticipation must not replace the travel direction");
        }
    }

    @Test
    void transfersThePreparedAgentAndExecutesALevelGapBeforeCompletingTheWholeRoute() {
        try (NavigationEngine engine = engine();
                NativeRouteFollower follower = new NativeRouteFollower(RouteFollowerConfig.defaults())) {
            var agent =
                    engine.createAgent(MinecraftNavigationProfile.agent(config()), MovementControllerConfig.defaults());
            agent.navigate(new Vec3(-2, 0, 0), new Vec3(2, 0, 0));
            try (PlannedNavigation prepared = new PlannedNavigation(agent, agent.route());
                    var plan = agent.motionPlan()) {
                assertEquals(2, plan.segmentCount());
                var segments = MinecraftMotionPlanMapper.capture(
                                plan,
                                PlayerMovementCapabilities.vanilla(),
                                MinecraftNavigationSettings.Preview.defaults())
                        .segments();
                assertEquals(
                        1,
                        segments.stream()
                                .filter(segment -> segment.mode() == MovementMode.JUMP)
                                .count());
                follower.follow(prepared.takeAgent(), 9, 5.612F, 0.35, config().cellHeight());
            }
            assertFalse(agent.isClosed(), "closing a consumed planning result must not destroy the follower agent");

            List<MovementIntent> intents = new ArrayList<>();
            List<MovementGuidanceEvent> guidance = new ArrayList<>();
            List<NavigationFailureEvent> failures = new ArrayList<>();
            List<NavigationCompletedEvent> completed = new ArrayList<>();
            EventRouter router = new EventRouter();
            follower.install(router);
            router.subscribe(MovementIntentEvent.class, 0, (event, publisher) -> intents.add(event.intent()));
            router.subscribe(MovementGuidanceEvent.class, 0, (event, publisher) -> guidance.add(event));
            router.subscribe(NavigationFailureEvent.class, 0, (event, publisher) -> failures.add(event));
            router.subscribe(NavigationCompletedEvent.class, 0, (event, publisher) -> completed.add(event));
            router.seal();
            Vec3 position = new Vec3(-2, 0, 0);
            boolean onGround = true;
            boolean observedAir = false;
            List<String> trace = new ArrayList<>();
            for (int tick = 0; tick < 100 && completed.isEmpty() && failures.isEmpty(); tick++) {
                router.publish(new PlayerFrameEvent(
                        tick,
                        new PlayerFrame(
                                tick, 0.05F, point(position), WorldVector.ZERO, 0, 0, onGround, false, onGround)));
                if (agent.isClosed()) {
                    break;
                }
                trace.add(agent.status().toString());
                var action = agent.pendingAction();
                if (action.isPresent()) {
                    assertTrue(completed.isEmpty(), "the first continuous segment is not the whole route");
                    Vec3 landing = action.orElseThrow().traversal().landing();
                    // Real collision feet are at z=0, not at the rasterized navmesh support height.
                    position = new Vec3(landing.x(), landing.y(), observedAir ? 0 : 0.5F);
                    onGround = observedAir;
                    observedAir = true;
                } else if (!guidance.isEmpty()) {
                    WorldVector target = guidance.getLast().guidance().nativeTarget();
                    position = new Vec3((float) target.x(), (float) target.z(), 0);
                    onGround = true;
                }
            }
            assertTrue(failures.isEmpty(), failures.toString());
            assertTrue(observedAir, "the test must actually reach an external Ground action: " + trace);
            assertTrue(intents.stream().anyMatch(MovementIntent::jump), "only actual selected links request jump");
            assertTrue(
                    guidance.stream()
                            .noneMatch(event -> event.guidance().nativeTarget().equals(WorldVector.ZERO)),
                    "the idle publication boundary must not manufacture a target at the world origin");
            assertEquals(
                    1,
                    completed.size(),
                    "last guidance: " + guidance.getLast() + " trace: "
                            + trace.subList(Math.max(0, trace.size() - 4), trace.size()));
            assertTrue(agent.isClosed(), "terminal following releases the transferred agent");
            assertFalse(intents.getLast().active());
        }
    }

    @Test
    void abandoningOrCancellingReleasesTheOwnedAgent() {
        try (NavigationEngine engine = engine();
                NativeRouteFollower follower = new NativeRouteFollower(RouteFollowerConfig.defaults())) {
            var abandoned =
                    engine.createAgent(MinecraftNavigationProfile.agent(config()), MovementControllerConfig.defaults());
            abandoned.navigate(new Vec3(-2, 0, 0), new Vec3(2, 0, 0));
            try (PlannedNavigation result = new PlannedNavigation(abandoned, abandoned.route())) {
                assertFalse(result.agent().isClosed());
            }
            assertTrue(abandoned.isClosed());
            var cancelled =
                    engine.createAgent(MinecraftNavigationProfile.agent(config()), MovementControllerConfig.defaults());
            cancelled.navigate(new Vec3(-2, 0, 0), new Vec3(2, 0, 0));
            follower.follow(cancelled, 10, 5.612F, 0.35, config().cellHeight());
            follower.clear();
            follower.clear();
            assertTrue(cancelled.isClosed());
        }
    }

    enum FailedLanding {
        NO_OBSERVED_TAKEOFF,
        WRONG_FLOOR,
        MISSED_LANDING,
        LEFT_SUPPORT_AFTER_ACKNOWLEDGEMENT,
        LOST_CONTACT_WITHIN_RASTER_TOLERANCE
    }

    @ParameterizedTest
    @EnumSource(FailedLanding.class)
    void failedLandingsNeverResumeWalkingOrCompleteTheRoute(FailedLanding scenario) {
        try (NavigationEngine engine = engine(new NavigationActionPolicy(1, 0.5F));
                NativeRouteFollower follower = new NativeRouteFollower(RouteFollowerConfig.defaults())) {
            var agent =
                    engine.createAgent(MinecraftNavigationProfile.agent(config()), MovementControllerConfig.defaults());
            agent.navigate(new Vec3(-2, 0, 0), new Vec3(2, 0, 0));
            follower.follow(agent, 11, 5.612F, 0.35, config().cellHeight());
            List<MovementIntent> intents = new ArrayList<>();
            List<MovementGuidanceEvent> guidance = new ArrayList<>();
            List<NavigationFailureEvent> failures = new ArrayList<>();
            List<NavigationCompletedEvent> completed = new ArrayList<>();
            EventRouter router = new EventRouter();
            follower.install(router);
            router.subscribe(MovementIntentEvent.class, 0, (event, publisher) -> intents.add(event.intent()));
            router.subscribe(MovementGuidanceEvent.class, 0, (event, publisher) -> guidance.add(event));
            router.subscribe(NavigationFailureEvent.class, 0, (event, publisher) -> failures.add(event));
            router.subscribe(NavigationCompletedEvent.class, 0, (event, publisher) -> completed.add(event));
            Vec3 position = new Vec3(-2, 0, 0);
            boolean onGround = true;
            int actionFrames = 0;
            router.seal();
            for (int tick = 0; tick < 100 && failures.isEmpty() && completed.isEmpty(); tick++) {
                router.publish(new PlayerFrameEvent(
                        tick,
                        new PlayerFrame(
                                tick, 0.05F, point(position), WorldVector.ZERO, 0, 0, onGround, false, onGround)));
                if (agent.isClosed()) {
                    break;
                }
                var pending = agent.pendingAction();
                if (pending.isPresent()) {
                    var landing = pending.orElseThrow().traversal().landing();
                    if (scenario == FailedLanding.LEFT_SUPPORT_AFTER_ACKNOWLEDGEMENT && actionFrames == 2) {
                        assertFalse(
                                intents.getLast().active(),
                                "host landing acknowledgement must release inputs pending the fresh native check");
                    }
                    boolean noTakeoff = scenario == FailedLanding.NO_OBSERVED_TAKEOFF;
                    onGround = noTakeoff || actionFrames > 0;
                    float height = onGround ? 0 : 0.5F;
                    float x = landing.x();
                    if (onGround
                            && (scenario == FailedLanding.WRONG_FLOOR
                                    || (scenario == FailedLanding.LEFT_SUPPORT_AFTER_ACKNOWLEDGEMENT
                                            && actionFrames > 1))) {
                        height = -2;
                    }
                    if (onGround && scenario == FailedLanding.MISSED_LANDING) {
                        x += 1;
                    }
                    if (scenario == FailedLanding.LOST_CONTACT_WITHIN_RASTER_TOLERANCE && actionFrames > 1) {
                        onGround = false;
                        height = 0.01F;
                    }
                    position = new Vec3(x, landing.y(), height);
                    actionFrames++;
                } else if (!guidance.isEmpty()) {
                    assertEquals(0, actionFrames, "failed landing must never activate the destination segment");
                    WorldVector target = guidance.getLast().guidance().nativeTarget();
                    position = new Vec3((float) target.x(), (float) target.z(), 0);
                }
            }
            assertTrue(actionFrames > 0, "the fixture must actually execute the selected Ground link");
            assertEquals(1, failures.size(), "failure must be reported exactly once: " + scenario);
            assertTrue(completed.isEmpty(), "contact at an invalid landing must not complete navigation");
            assertTrue(agent.isClosed(), "failed action must release the transferred agent");
            assertFalse(intents.getLast().active(), "failure must release Minecraft's movement keys");
            if (scenario != FailedLanding.LEFT_SUPPORT_AFTER_ACKNOWLEDGEMENT
                    && scenario != FailedLanding.LOST_CONTACT_WITHIN_RASTER_TOLERANCE) {
                assertTrue(
                        failures.getFirst().message().contains("TIMED_OUT"),
                        "native action timeout must survive C/Java transport: "
                                + failures.getFirst().message());
            } else {
                assertEquals(
                        3,
                        actionFrames,
                        "the first fresh observation after acknowledgement must reject the wrong floor");
                assertTrue(
                        failures.getFirst().message().contains("NO_PATH"),
                        "destination-support rejection must remain distinct from physical action timeout");
            }
        }
    }

    private static NavigationEngine engine() {
        return engine(NavigationActionPolicy.DEFAULT);
    }

    private static NavigationEngine engine(NavigationActionPolicy policy) {
        NavigationEngine engine = NativeLibraryBootstrap.load().createNavigationEngine();
        try {
            engine.actions()
                    .register(NavigationActionTarget.DOMAIN, NavigationDomains.GROUND, policy.withLandingSupport(true));
            engine.buildGround(
                    new TriangleMesh(new float[] {
                        -3, -2, 0, -0.5F, 2, 0, -3, 2, 0, -3, -2, 0, -0.5F, -2, 0, -0.5F, 2, 0, 0.5F, -2, 0, 3, 2, 0,
                        0.5F, 2, 0, 0.5F, -2, 0, 3, -2, 0, 3, 2, 0
                    }),
                    new Bounds3(new Vec3(-3, -2, -1), new Vec3(3, 2, 3)),
                    config());
            return engine;
        } catch (RuntimeException | Error failure) {
            engine.close();
            throw failure;
        }
    }

    private static GroundNavigationConfig config() {
        var base = GroundNavigationConfig.defaults();
        return new GroundNavigationConfig(
                0.25F,
                0.1F,
                base.maximumWalkableSlopeDegrees(),
                1.8F,
                0.2F,
                0.25F,
                1.25F,
                3,
                2,
                base.maximumEdgeLength(),
                base.maximumEdgeError(),
                0,
                0,
                base.maximumVerticesPerPolygon(),
                base.detailSampleDistance(),
                base.detailSampleMaximumError(),
                base.spanMergeThreshold(),
                base.maximumTriangles(),
                base.maximumCellCount(),
                base.maximumPathPolygons(),
                base.maximumStraightPathPoints(),
                64,
                base.candidateLinkOversampling(),
                base.maximumCandidateLinks(),
                base.maximumRejectedLinkDiagnostics(),
                base.regionPartitioning());
    }

    private static WorldVector point(Vec3 value) {
        return new WorldVector(value.x(), value.z(), value.y());
    }
}
