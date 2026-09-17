package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.planners.QueryPipeline;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaQueryPipelineTest {
    private JavaQueryPipelineTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        var start = new Vec3(1.5F, 1.5F, 1.5F);
        var goal = new Vec3(6.5F, 6.5F, 6.5F);
        var allowed = new AtomicBoolean(true);
        var expanded = new AtomicInteger();
        QueryPipeline compiled;
        try (var planner = sdk.planners().builtin(SearchAlgorithm.A_STAR);
                var observer = sdk.observer((source, voxel, cost) -> expanded.incrementAndGet());
                var registry = sdk.planners().registry()) {
            var registration = registry.register(planner);
            try (var resolved = registry.resolve(registration).orElseThrow()) {
                compiled = resolved.compile(
                        q -> q.corridor(128).observer(observer).callbacks(p -> p.filter(c -> allowed.get())));
            }
            registry.clear();
        }
        try (var pipeline = compiled;
                var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1))) {
            try (var forward = pipeline.findPath(volume, start, goal);
                    var reverse = pipeline.findPath(volume, goal, start)) {
                check(
                        forward.pointCount() > 1
                                && reverse.pointCount() > 1
                                && forward.corridorCount() > 0
                                && expanded.get() > 0,
                        "compiled planner/policy/observer or topology lost");
            }
            allowed.set(false);
            try (var unexpected = pipeline.findPath(volume, start, goal)) {
                throw new AssertionError("retained filter ignored " + unexpected.pointCount());
            } catch (NativeException expected) {
            }
            allowed.set(true);
            for (var algorithm : SearchAlgorithm.values()) {
                try (var planner = sdk.planners().builtin(algorithm);
                        var configured = planner.compile(q -> q.corridor(64));
                        var direct = planner.findPath(volume, PathQuery.between(start, goal, q -> q.corridor(64)));
                        var result = configured.findPath(volume, start, goal)) {
                    check(
                            result.points().equals(direct.points())
                                    && result.info().equals(direct.info()),
                            "compiled/direct mismatch " + algorithm);
                }
            }
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
