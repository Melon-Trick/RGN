package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.SpatialQueryConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaReachabilityTest {
    private JavaReachabilityTest() {}

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        var start = new Vec3(1.25F, 1.25F, 1.25F);
        var goal = new Vec3(6.25F, 1.25F, 1.25F);
        var query = PathQuery.between(start, goal).withPartialResults(true);
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, .5F));
                var provider = volume.captureProvider();
                var frozen = provider.spatialQueries();
                var live = volume.spatialQueries()) {
            var dimensions = provider.readVolume(view -> view.dimensions());
            for (int y = 0; y < dimensions.y(); ++y)
                for (int z = 0; z < dimensions.z(); ++z) volume.setOccupied(8, y, z, true);
            check(live.pathLength(query).isEmpty(), "partial route is not arrival");
            check(
                    live.pathLength(
                                    goal,
                                    start,
                                    s -> s.settings(
                                            PathQuery.between(goal, start).withPartialResults(true)))
                            .isEmpty(),
                    "reverse partial");
            var length = frozen.pathLength(query).orElseThrow();
            try (var nativePath = provider.findPath(query)) {
                check(length == nativePath.data().summary().length(), "route distance parity");
            }
            var lengths = live.pathLengths(start, List.of(start, goal), s -> s.settings(query));
            check(
                    lengths.size() == 2
                            && lengths.getFirst().orElseThrow() == 0
                            && lengths.getLast().isEmpty(),
                    "ordered misses");
            var samples = live.randomReachable(query, bounds, 12, SpatialQueryConfig.configure(s -> s.randomSeed(42)));
            check(!samples.isEmpty() && samples.size() < 12, "filter candidates without refilling");
            check(
                    samples.equals(
                            live.randomReachable(start, bounds, 12, s -> s.settings(query), s -> s.randomSeed(42))),
                    "shared builder and seed");
            for (var sample : samples) {
                check(sample.position().x() < 4, "no disconnected sample");
                check(
                        sample.pathLength()
                                == live.pathLength(PathQuery.between(start, sample.position()))
                                        .orElseThrow(),
                        "actual path length");
            }
            var calls = new AtomicInteger();
            check(
                    frozen.pathLength(query.withCustomPolicy(context -> {
                                        calls.incrementAndGet();
                                        return context.defaultValue();
                                    }))
                                    .isPresent()
                            && calls.get() > 0,
                    "existing callback policies invoked");
            var failure = new IllegalStateException("reachability policy failure");
            try {
                frozen.pathLengths(
                        query.withCustomPolicy(context -> {
                            throw failure;
                        }),
                        List.of(goal));
                throw new AssertionError("callback failure swallowed");
            } catch (IllegalStateException actual) {
                check(actual.getCause() == failure, "original callback exception retained as cause");
            }
            check(live.pathLengths(query, List.of()).isEmpty(), "empty batch");
        }
        var positions = List.of(new Vec3(100000000.F, 0, 0), new Vec3(100000016.F, 0, 0));
        var points = positions.stream()
                .map(p -> new PathData.Point(p, new VoxelCoordinate(0, 0, 0), 0, Vec3.ZERO, Vec3.ZERO, 0, 0, 0, 0))
                .toList();
        try (var path = sdk.createPath(s -> s.points(points))) {
            var sampled = path.sample(1, 17);
            check(
                    sampled.size() == 17
                            && sampled.getFirst().equals(positions.getFirst())
                            && sampled.getLast().equals(positions.getLast()),
                    "bounded precision sampling");
            try {
                path.sample(1, 16);
                throw new AssertionError("sampling quota ignored");
            } catch (NativeException failure) {
                check(failure.status() == NativeStatus.BUDGET_EXCEEDED, "quota diagnostic");
            }
        }
        System.out.println("Java reachability contracts passed");
    }
}
