package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.planners.NavigationPlanner;
import fr.vriege.beyondthestar.navigation.providers.ProviderResult;
import fr.vriege.beyondthestar.navigation.providers.ProviderStatus;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeQueryView;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;

final class JavaPlannerTest {
    private JavaPlannerTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        var query = PathQuery.between(new Vec3(1.5f, 1.5f, 1.5f), new Vec3(6.5f, 6.5f, 6.5f))
                .withAgentRadius(0);
        var escaped = new AtomicReference<VolumeQueryView>();
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var registry = sdk.planners().registry();
                var other = sdk.planners().registry()) {
            var custom = sdk.planners()
                    .custom(p -> p.name("Java planner").strategy(request -> {
                        var view = request.volume().orElseThrow();
                        escaped.set(view);
                        check(view.bounds().equals(bounds) && view.voxelSize() == 1, "geometry");
                        check(view.dimensions().equals(new VoxelCoordinate(8, 8, 8)), "dimensions");
                        var cell = new VoxelCoordinate(1, 1, 1);
                        check(view.contains(cell) && !view.contains(new VoxelCoordinate(-1, 0, 0)), "contains");
                        check(view.voxelCenter(cell).equals(query.start()), "center");
                        check(!view.occupied(cell) && view.clearance(cell, 3) >= 0, "clearance");
                        long revision = view.revision();
                        volume.setOccupied(1, 1, 1, true);
                        check(view.revision() == revision && !view.occupied(cell), "snapshot changed");
                        var failure = new AtomicReference<Throwable>();
                        var thread = Thread.ofPlatform().start(() -> {
                            try {
                                view.bounds();
                            } catch (Throwable e) {
                                failure.set(e);
                            }
                        });
                        try {
                            thread.join();
                        } catch (InterruptedException e) {
                            Thread.currentThread().interrupt();
                            throw new IllegalStateException(e);
                        }
                        check(failure.get() instanceof IllegalStateException, "foreign thread accessed view");
                        return new ProviderResult(
                                ProviderStatus.SUCCESS,
                                List.of(
                                        new PathPoint(query.start(), Vec3.ZERO, Vec3.ZERO, 1, 2),
                                        new PathPoint(query.goal(), Vec3.ZERO, Vec3.ZERO, 1, 2)),
                                9,
                                7,
                                5,
                                1);
                    }));
            var token = registry.register(custom);
            custom.close();
            check(registry.size() == 1 && registry.contains(token), "registration");
            expectFailure(() -> other.resolve(token));
            try (var resolved = registry.resolve(token).orElseThrow()) {
                check(
                        resolved.name().equals("Java planner")
                                && resolved.algorithm().isEmpty(),
                        "descriptor");
                check(registry.unregister(token) && !registry.unregister(token), "stale unregister");
                var next = registry.register(resolved);
                check(!registry.contains(token) && registry.resolve(token).isEmpty(), "stale generation aliased");
                registry.clear();
                check(!registry.contains(next) && registry.size() == 0, "clear");
                try (var path = resolved.findPath(volume, query)) {
                    check(path.pointCount() == 2, "result");
                }
                expectFailure(() -> escaped.get().bounds());
                expectFailure(() -> escaped.get().occupied(new VoxelCoordinate(0, 0, 0)));
            }
            volume.setOccupied(1, 1, 1, false);
            for (var algorithm : SearchAlgorithm.values()) {
                try (var planner = sdk.planners().builtin(algorithm);
                        var path = planner.findPath(volume, query)) {
                    check(planner.algorithm().orElseThrow() == algorithm && path.pointCount() >= 2, "builtin");
                }
            }
            try (var planner = sdk.planners()
                    .custom(p -> p.strategy(r -> {
                        throw new IllegalArgumentException("planner failure");
                    }))) {
                expectFailure(() -> planner.findPath(volume, query));
            }
            NavigationPlanner[] current = new NavigationPlanner[1];
            current[0] = sdk.planners()
                    .custom(p -> p.strategy(r -> {
                        current[0].close();
                        throw new AssertionError("close should fail");
                    }));
            try (var planner = current[0]) {
                expectFailure(() -> planner.findPath(volume, query));
                check(!planner.isClosed(), "reentrant close");
            }
            try (var planner = BeyondTheStars.loadDefault().planners().builtin(SearchAlgorithm.A_STAR)) {
                expectFailure(() -> planner.findPath(volume, query));
                expectFailure(() -> registry.register(planner));
            }
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    private static void expectFailure(Runnable call) {
        try {
            call.run();
            throw new AssertionError("failure expected");
        } catch (NativeException | IllegalStateException | IllegalArgumentException expected) {
        }
    }
}
