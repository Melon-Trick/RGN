package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryPolicyOperation;
import fr.vriege.beyondthestar.navigation.query.policy.PathPolicy;
import fr.vriege.beyondthestar.navigation.world.SpatialQueries;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;
import java.util.concurrent.atomic.AtomicInteger;

final class JavaPostProcessTest {
    private JavaPostProcessTest() {}

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var start = new Vec3(1.25F, 1.25F, 1.25F);
        var end = new Vec3(6.25F, 1.25F, 1.25F);
        var positions = List.of(start, new Vec3(3.25F, 2.25F, 1.25F), end);
        var points = positions.stream()
                .map(p -> new PathData.Point(p, new VoxelCoordinate(0, 0, 0), 0, Vec3.ZERO, Vec3.ZERO, 0, 0, 0, 0))
                .toList();
        var query = PathQuery.between(start, end, s -> s.radius(.1F));
        SpatialQueries retained;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), .5F));
                var provider = volume.captureProvider();
                var live = volume.spatialQueries();
                var path = sdk.createPath(s -> s.points(points))) {
            retained = provider.spatialQueries();
            var before = path.data();
            var segment = live.evaluateSegment(query);
            check(segment.valid() && segment.cost() > 0 && segment.validationSamples() > 0, "segment measurements");
            check(live.evaluateSegment(end, start, s -> s.radius(.1F)).valid(), "reverse segment");
            check(live.validatePath(path, s -> s.radius(.1F)).valid(), "whole geometry");
            try (var processed = live.processPath(path, s -> s.radius(.1F))) {
                check(processed.pointCount() < path.pointCount(), "native shortcut");
                check(
                        processed.data().points().getFirst().position().equals(start)
                                && processed
                                        .data()
                                        .points()
                                        .getLast()
                                        .position()
                                        .equals(end),
                        "endpoints preserved");
                check(processed.data().summary().postProcess().validationSamples() > 0, "processing counters");
            }
            check(path.data().equals(before), "input immutable");
            var calls = new AtomicInteger();
            var policy = query.withCustomPolicy(context -> {
                calls.incrementAndGet();
                return context.operation() == QueryPolicyOperation.FILTER ? 1 : 0;
            });
            check(live.evaluateSegment(policy).valid() && calls.get() > 0, "shared query callbacks");
            var failure = new IllegalStateException("post-process callback");
            try {
                live.processPath(path, query.withCustomPolicy(context -> {
                            throw failure;
                        }))
                        .close();
                throw new AssertionError("callback swallowed");
            } catch (IllegalStateException error) {
                check(error.getCause() == failure, "callback cause");
            }
            check(path.data().equals(before), "callback failure preserves input");
            var p = query.policy();
            var capture = query.withPolicy(new PathPolicy(
                    p.search(),
                    p.traversal(),
                    p.postProcessing().withMaximumCorridorCells(128),
                    p.trajectory(),
                    p.hierarchy(),
                    p.kinematic()));
            try (var topology = provider.findPath(capture)) {
                check(!topology.data().spans().isEmpty(), "native topology present");
                try {
                    live.processPath(topology, query).close();
                    throw new AssertionError("topology processed");
                } catch (NativeException error) {
                    check(error.status() == NativeStatus.NOT_READY, "topology refusal");
                }
            }
            for (int y = 0; y < 16; ++y) for (int z = 0; z < 16; ++z) volume.setOccupied(8, y, z, true);
            check(
                    !live.validatePath(path, query).valid()
                            && retained.validatePath(path, query).valid(),
                    "live versus captured generation");
            try {
                live.processPath(path, query).close();
                throw new AssertionError("blocked path processed");
            } catch (NativeException error) {
                check(error.status() == NativeStatus.NOT_READY, "blocked geometry refusal");
            }
        }
        try (retained) {
            check(retained.evaluateSegment(query).valid(), "retained source after closure");
        }
        System.out.println("Java post-processing contracts passed");
    }
}
