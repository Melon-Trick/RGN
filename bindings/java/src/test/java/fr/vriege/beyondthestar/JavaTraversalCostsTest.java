package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.providers.ProviderResult;
import fr.vriege.beyondthestar.navigation.providers.ProviderStatus;
import fr.vriege.beyondthestar.navigation.query.AsyncPathQuery;
import fr.vriege.beyondthestar.navigation.query.PathPoint;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.policy.TraversalPolicy;
import fr.vriege.beyondthestar.navigation.scheduler.SchedulerConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.time.Duration;
import java.util.List;

final class JavaTraversalCostsTest {
    private JavaTraversalCostsTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        var start = new Vec3(1.5F, 1.5F, 1.5F);
        var goal = new Vec3(1.5F, 1.5F, 6.5F);
        var costs = new TraversalPolicy(0, 3, 0);
        var query = PathQuery.between(
                start, goal, q -> q.algorithm(SearchAlgorithm.A_STAR).traversal(costs));
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1));
                var world = sdk.createWorld();
                var planner = sdk.planners().builtin(SearchAlgorithm.A_STAR);
                var pipeline = planner.compile(query)) {
            try (var plain = volume.findPath(query.withTraversal(TraversalPolicy.defaults()));
                    var path = volume.findPath(query);
                    var compiled = pipeline.findPath(volume, start, goal)) {
                check(Math.abs(path.info().cost() - plain.info().cost() - 15) < 0.001F, "slope weight ignored");
                check(path.info().equals(compiled.info()), "compiled cost policy lost");
            }
            world.addVolume(volume);
            try (var snapshot = world.captureSnapshot();
                    var scheduler = sdk.createScheduler(new SchedulerConfig(1, 8));
                    var pending = scheduler.submit(snapshot, AsyncPathQuery.of(query))) {
                check(pending.await(Duration.ofSeconds(5)), "queue timeout");
                try (var result = pending.result()) {
                    check(Math.abs(result.info().cost() - 20) < 0.001F, "queued slope policy lost");
                }
            }
            try (var provider = sdk.provider(p -> p.domain(1).bounds(bounds).strategy(request -> {
                        check(request.slopeWeight() == 3 && request.actionWeight() == 7, "plugin cost capture");
                        check(
                                request.query().policy().traversal().equals(new TraversalPolicy(0, 3, 7)),
                                "owned query lost cost policy");
                        return new ProviderResult(
                                ProviderStatus.SUCCESS,
                                List.of(
                                        new PathPoint(start, Vec3.ZERO, Vec3.ZERO, 1, 1),
                                        new PathPoint(goal, Vec3.ZERO, Vec3.ZERO, 1, 1)),
                                20,
                                0,
                                0,
                                1);
                    }));
                    var result = provider.findPath(query.withTraversal(new TraversalPolicy(0, 3, 7)))) {
                check(result.pointCount() == 2, "host route");
            }
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
