package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.providers.ProviderResult;
import fr.vriege.beyondthestar.navigation.providers.ProviderStatus;
import fr.vriege.beyondthestar.navigation.query.PathInfo;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;

final class JavaPathTransferTest {
    private JavaPathTransferTest() {}

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var bounds = new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8));
        var start = new Vec3(1.5F, 1.5F, 1.5F);
        var goal = new Vec3(6.5F, 6.5F, 6.5F);
        try (var volume = sdk.createVolume(VolumeConfig.defaults(bounds, 1))) {
            for (var query : List.of(
                    PathQuery.between(start, goal, p -> p.corridor(128)),
                    PathQuery.between(goal, start, p -> p.corridor(128)))) {
                var expected = new AtomicReference<PathInfo>();
                try (var provider = sdk.provider(p -> p.name("Forward")
                                .domain(1)
                                .bounds(bounds)
                                .strategy(request -> {
                                    try (var source = volume.findPath(request.query())) {
                                        expected.set(source.info());
                                        return request.complete(source, ProviderStatus.SUCCESS);
                                    }
                                }));
                        var output = provider.findPath(query)) {
                    check(output.info().equals(expected.get()), "metadata");
                    check(output.corridorCount() == 1, "topology lost after source close");
                    try (var corridor = output.corridor(0)) {
                        check(corridor.info().cellCount() > 1, "corridor geometry");
                    }
                }
                try (var planner = sdk.planners()
                                .custom(p -> p.strategy(request -> {
                                    try (var source = volume.findPath(request.query())) {
                                        return request.complete(source, ProviderStatus.SUCCESS);
                                    }
                                }));
                        var output = planner.findPath(volume, query)) {
                    check(output.corridorCount() == 1, "planner topology");
                }
                try (var provider = sdk.provider(p -> p.domain(1).bounds(bounds).strategy(request -> {
                    try (var source = volume.findPath(request.query())) {
                        request.complete(source, ProviderStatus.SUCCESS);
                        return new ProviderResult(ProviderStatus.SUCCESS, List.of(), 0, 0, 0, 0);
                    }
                }))) {
                    try (var unexpected = provider.findPath(query)) {
                        throw new AssertionError("mixed result accepted " + unexpected.pointCount());
                    } catch (NativeException | IllegalStateException expectedFailure) {
                    }
                }
            }
        }
    }

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
