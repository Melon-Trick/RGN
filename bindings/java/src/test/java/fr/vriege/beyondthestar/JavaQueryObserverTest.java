package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryObserver;
import fr.vriege.beyondthestar.navigation.query.QueryState;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.time.Duration;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

final class JavaQueryObserverTest {
    private JavaQueryObserverTest() {}

    @SuppressWarnings("try") // Closing an admitted observer is the lifetime contract under test.
    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        var start = new Vec3(1.5F, 1.5F, 1.5F);
        var goal = new Vec3(6.5F, 6.5F, 6.5F);
        var calls = new AtomicInteger();
        try (var observer = sdk.observer((source, voxel, cost) -> {
                    check(source != 0 && Float.isFinite(cost) && cost >= 0 && voxel.x() >= 0, "expansion provenance");
                    calls.incrementAndGet();
                });
                var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var world = sdk.createWorld()) {
            for (var algorithm : SearchAlgorithm.values()) {
                for (var query : List.of(PathQuery.between(start, goal), PathQuery.between(goal, start))) {
                    var request = query.withObserver(observer)
                            .withAlgorithm(algorithm)
                            .withMaximumExpandedNodes(4096);
                    int before = calls.get();
                    try (var result = volume.findPath(request)) {
                        check(
                                result.pointCount() >= 2 && calls.get() > before,
                                "observer absent from algorithm " + algorithm);
                    }
                }
            }
            observer.checkFailure();
            var entered = new CountDownLatch(1);
            var resume = new CountDownLatch(1);
            world.addVolume(volume);
            try (var queuedObserver = sdk.observer((source, voxel, cost) -> {
                        entered.countDown();
                        await(resume);
                    });
                    var snapshot = world.captureSnapshot();
                    var scheduler = sdk.createScheduler(new SchedulerConfig(1, 8))) {
                var query = PathQuery.between(start, goal, q -> q.observer(queuedObserver));
                try (var pending = scheduler.submit(snapshot, AsyncPathQuery.of(query))) {
                    try {
                        await(entered);
                        queuedObserver.close();
                    } finally {
                        resume.countDown();
                    }
                    check(
                            pending.await(Duration.ofSeconds(5)) && pending.state() == QueryState.SUCCEEDED,
                            "queued owner lost");
                    queuedObserver.checkFailure();
                }
            }
            var self = new AtomicReference<QueryObserver>();
            try (var reentrant =
                    sdk.observer((source, voxel, cost) -> self.get().close())) {
                self.set(reentrant);
                try (var result = volume.findPath(PathQuery.between(start, goal).withObserver(reentrant))) {
                    check(result.pointCount() > 0 && !reentrant.isClosed(), "reentrant close escaped guard");
                }
                try {
                    reentrant.checkFailure();
                    throw new AssertionError("callback error lost");
                } catch (IllegalStateException expected) {
                    check(expected.getCause() instanceof IllegalStateException, "error cause");
                }
            }
            try (var other = BeyondTheStars.loadDefault().observer((source, voxel, cost) -> {})) {
                try (var unexpected =
                        volume.findPath(PathQuery.between(start, goal).withObserver(other))) {
                    throw new AssertionError("cross runtime observer accepted " + unexpected.pointCount());
                } catch (IllegalArgumentException expected) {
                }
            }
            if (JavaBindingTestSuite.groundAvailable(sdk)) {
                var mesh = new TriangleMesh(new float[] {0, 0, 0, 8, 0, 0, 8, 8, 0, 0, 0, 0, 8, 8, 0, 0, 8, 0});
                try (var ground = sdk.createGroundNavigation(
                        mesh, new Bounds3(new Vec3(0, 0, -1), new Vec3(8, 8, 1)), GroundNavigationConfig.defaults())) {
                    try (var unexpected = ground.findPath(PathQuery.between(new Vec3(1, 1, 0), new Vec3(6, 6, 0))
                            .withObserver(observer))) {
                        throw new AssertionError("unsupported observation silently ignored " + unexpected.pointCount());
                    } catch (NativeException expected) {
                    }
                }
            }
        }
    }

    private static void await(CountDownLatch latch) {
        try {
            check(latch.await(5, TimeUnit.SECONDS), "callback timeout");
        } catch (InterruptedException failure) {
            Thread.currentThread().interrupt();
            throw new AssertionError(failure);
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
