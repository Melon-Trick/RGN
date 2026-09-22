package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaPathBatchTest {
    private JavaPathBatchTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        if (JavaBindingTestSuite.groundAvailable(sdk)) {
            var mesh = new TriangleMesh(new float[] {0, 0, 0, 16, 0, 0, 16, 16, 0, 0, 0, 0, 16, 16, 0, 0, 16, 0});
            var ground = sdk.createGroundNavigation(
                    mesh, new Bounds3(new Vec3(0, 0, -1), new Vec3(16, 16, 2)), GroundNavigationConfig.defaults());
            var retained = ground.captureProvider();
            ground.close();
            try (retained;
                    var groundBatch = retained.batch(
                            List.of(PathQuery.between(new Vec3(2, 3, 0), new Vec3(13, 12, 0))), s -> {})) {
                groundBatch.execute();
                try (var entry = groundBatch.result(0)) {
                    require(entry.status() == PathResultStatus.SUCCESS, "Ground batch survives source closure");
                }
            }
        }
        var start = new Vec3(1.5F, 1.5F, 1.5F);
        var goal = new Vec3(6.5F, 6.5F, 6.5F);
        var queries = new ArrayList<PathQuery>();
        for (int i = 0; i < 12; i++)
            queries.add(PathQuery.between(i % 2 == 0 ? start : goal, i % 2 == 0 ? goal : start));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1));
                var provider = volume.captureProvider()) {
            for (int workers : new int[] {1, 4}) {
                try (var batch = provider.batch(
                        queries, s -> s.maximumQueries(12).workerCount(workers).maximumResultBytes(1 << 20))) {
                    require(batch.size() == 12, "native batch size");
                    batch.execute();
                    for (int i = 0; i < queries.size(); i++) {
                        try (var entry = batch.result(i);
                                var single = provider.findPath(queries.get(i))) {
                            require(
                                    entry.status() == PathResultStatus.SUCCESS
                                            && entry.path().isPresent(),
                                    "batch success");
                            require(
                                    entry.path().orElseThrow().points().equals(single.points()),
                                    "batch and single route equality");
                        }
                    }
                }
            }
            try (var batch = provider.batch(List.of(queries.getFirst()), s -> {})) {
                batch.cancel();
                batch.execute();
                try (var entry = batch.result(0)) {
                    require(
                            entry.status() == PathResultStatus.CANCELLED
                                    && entry.path().isEmpty(),
                            "batch cancellation");
                }
            }
            var callbackCalls = new AtomicInteger();
            var callbackQuery = PathQuery.between(
                    start,
                    goal,
                    q -> q.callbacks(p -> p.filter(c -> {
                        callbackCalls.incrementAndGet();
                        return true;
                    })));
            try (var callbackBatch = provider.batch(List.of(callbackQuery, callbackQuery), s -> s.workerCount(2))) {
                callbackBatch.execute();
                try (var entry = callbackBatch.result(0)) {
                    require(
                            entry.status() == PathResultStatus.SUCCESS && callbackCalls.get() > 0,
                            "worker retains host callback");
                }
            }
        }
        // Native provider ownership must survive both source handles being closed.
        var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1));
        var provider = volume.captureProvider();
        var batch = provider.batch(List.of(queries.getFirst()), s -> {});
        provider.close();
        volume.close();
        try (batch) {
            batch.execute();
            try (var entry = batch.result(0)) {
                require(entry.status() == PathResultStatus.SUCCESS, "retained provider survives owner closure");
            }
        }
        System.out.println("Java path batch contracts passed");
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
