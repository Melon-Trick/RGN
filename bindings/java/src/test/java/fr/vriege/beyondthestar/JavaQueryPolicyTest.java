package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.NavigationDomains;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryState;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.time.Duration;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaQueryPolicyTest {
    private JavaQueryPolicyTest() {}

    private static final Vec3 START = new Vec3(-2, -1, 0);
    private static final Vec3 GOAL = new Vec3(2, 1, 0);

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(new Vec3(-4, -4, -2), new Vec3(4, 4, 2));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var world = sdk.createWorld()) {
            contract(volume);
            world.addVolume(volume);
            try (var snapshot = world.captureSnapshot();
                    var scheduler = sdk.createScheduler(new SchedulerConfig(1, 8))) {
                CountDownLatch entered = new CountDownLatch(1);
                CountDownLatch resume = new CountDownLatch(1);
                var request = PathQuery.between(
                        START,
                        GOAL,
                        q -> q.callbacks(p -> p.filter(c -> {
                            entered.countDown();
                            await(resume);
                            return true;
                        })));
                try (var pending = scheduler.submit(snapshot, AsyncPathQuery.of(request))) {
                    await(entered);
                    // submit() already closed its Java native-handle owner; the worker must retain it.
                    resume.countDown();
                    check(pending.await(Duration.ofSeconds(5)), "queued callback did not complete");
                    check(pending.state() == QueryState.SUCCEEDED, "queued callback lost its owner");
                    try (var result = pending.result()) {
                        check(result.pointCount() >= 2, "queued path missing");
                    }
                } finally {
                    resume.countDown();
                }
            }
        }
        var surfaceFloor = new TriangleMesh(new float[] {-4, -4, 0, 4, -4, 0, 4, 4, 0, -4, -4, 0, 4, 4, 0, -4, 4, 0});
        try (var engine = sdk.createNavigationEngine()) {
            engine.buildSurface(surfaceFloor, SurfaceNavigationConfig.defaults());
            var profile = AgentProfile.defaults().withDomains(List.of(NavigationDomains.SURFACE));
            try (var agent = engine.createAgent(profile, MovementControllerConfig.defaults())) {
                AtomicInteger calls = new AtomicInteger();
                AtomicBoolean allowed = new AtomicBoolean(true);
                var query = PathQuery.between(
                        START,
                        GOAL,
                        q -> q.callbacks(p -> p.filter(c -> {
                            calls.incrementAndGet();
                            check(c.domain() == NavigationDomains.SURFACE, "Surface callback domain");
                            return allowed.get();
                        })));
                agent.navigate(query);
                try (var route = agent.route()) {
                    check(route.pointCount() > 0 && calls.get() > 0, "Surface callback missing");
                }
                allowed.set(false);
                try {
                    agent.navigate(query);
                    throw new AssertionError("managed cache bypassed changed host restrictions");
                } catch (NativeException expected) {
                    check(expected.status() == NativeStatus.NO_PATH, "wrong Surface rejection status");
                }
            }
        }
        if (JavaBindingTestSuite.groundAvailable(sdk)) {
            var floor = new TriangleMesh(new float[] {-4, -4, 0, 4, -4, 0, 4, 4, 0, -4, -4, 0, 4, 4, 0, -4, 4, 0});
            try (var ground = sdk.createGroundNavigation(floor, bounds, GroundNavigationConfig.defaults())) {
                contract(ground);
            }
        }
    }

    private static void contract(QueryableNavigation source) {
        AtomicInteger costs = new AtomicInteger();
        AtomicInteger heuristics = new AtomicInteger();
        var request = PathQuery.between(
                START,
                GOAL,
                q -> q.algorithm(SearchAlgorithm.DIJKSTRA)
                        .callbacks(p -> p.filter(c -> true)
                                .traversalCost(c -> {
                                    costs.incrementAndGet();
                                    return 0F;
                                })
                                .heuristic(c -> {
                                    heuristics.incrementAndGet();
                                    return 0F;
                                })));
        try (var path = source.findPath(request.withAgentRadius(0).withMaximumExpandedNodes(4096))) {
            check(path.pointCount() >= 2 && costs.get() > 0 && heuristics.get() == 0, "callbacks or builder copy lost");
        }
        var denied = PathQuery.between(START, GOAL, q -> q.callbacks(p -> p.filter(c -> false)));
        try (var path = source.findPath(denied)) {
            throw new AssertionError("filter ignored: " + path.pointCount());
        } catch (NativeException expected) {
            check(expected.status() == NativeStatus.NO_PATH, "wrong rejection status");
        }
        var fault = PathQuery.between(
                START,
                GOAL,
                q -> q.callbacks(p -> p.filter(c -> {
                    throw new IllegalArgumentException("host sentinel");
                })));
        try (var path = source.findPath(fault)) {
            throw new AssertionError("callback failure ignored: " + path.pointCount());
        } catch (IllegalStateException expected) {
            check(expected.getCause() instanceof IllegalArgumentException, "host exception lost");
        }
        try (var path = source.findPath(request.withCustomPolicy(null))) {
            check(path.pointCount() > 0, "policy removal failed");
        }
    }

    private static void await(CountDownLatch latch) {
        try {
            check(latch.await(5, TimeUnit.SECONDS), "callback synchronization timeout");
        } catch (InterruptedException failure) {
            Thread.currentThread().interrupt();
            throw new AssertionError(failure);
        }
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
