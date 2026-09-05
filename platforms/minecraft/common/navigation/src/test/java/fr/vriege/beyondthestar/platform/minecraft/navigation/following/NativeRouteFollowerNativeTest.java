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

/** Real ABI/Engine and event routing, simulated positions: not a test of Minecraft's physics. */
@Tag("native")
final class NativeRouteFollowerNativeTest {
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
                var segments = MinecraftMotionPlanMapper.segments(plan, PlayerMovementCapabilities.vanilla());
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

    private static NavigationEngine engine() {
        NavigationEngine engine = NativeLibraryBootstrap.load().createNavigationEngine();
        try {
            engine.actions()
                    .register(NavigationActionTarget.DOMAIN, NavigationDomains.GROUND, NavigationActionPolicy.DEFAULT);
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
