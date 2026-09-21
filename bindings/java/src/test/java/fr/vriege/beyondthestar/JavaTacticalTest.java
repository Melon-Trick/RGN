package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.tactical.TacticalBuildStatus;
import fr.vriege.beyondthestar.navigation.tactical.TacticalConfig;
import fr.vriege.beyondthestar.navigation.tactical.TacticalQuery;
import fr.vriege.beyondthestar.navigation.tactical.TacticalResult;
import fr.vriege.beyondthestar.navigation.tactical.VisibilityPreference;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.util.List;

final class JavaTacticalTest {
    private JavaTacticalTest() {}

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        TacticalResult retained;
        try (var volume = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(8, 8, 8)), 1))) {
            for (int z = 0; z < 8; ++z) volume.setOccupied(4, 3, z, true);
            try (var provider = volume.captureProvider();
                    var frozen = provider.spatialQueries();
                    var live = volume.spatialQueries();
                    var graph = live.tactical(s -> s.maximumEnumeratedVoxels(4096)
                            .maximumRegions(128)
                            .maximumVisibilityPairs(10000)
                            .buildVisibility(true));
                    var noVisibility = live.tactical(s -> s.buildVisibility(false))) {
                retained = frozen.tactical(TacticalConfig.defaults());
                var info = graph.info();
                var regions = graph.regions();
                check(
                        info.status() == TacticalBuildStatus.SUCCESS
                                && info.volume() == volume.id()
                                && info.regionCount() > 2
                                && info.regionCount() == regions.size(),
                        "native graph metadata");
                check(regions.equals(retained.regions()), "same generation graph parity");
                check(graph.message().isEmpty(), "successful construction diagnostic");
                for (var region : regions) {
                    check(region.voxelCount() > 0, "region volume");
                    for (var adjacent : region.adjacent())
                        check(
                                regions.get(Math.toIntExact(adjacent))
                                        .adjacent()
                                        .contains(region.id()),
                                "symmetric adjacency");
                    for (var visible : region.visible())
                        check(
                                regions.get(Math.toIntExact(visible)).visible().contains(region.id()),
                                "symmetric visibility");
                }
                check(
                        noVisibility.regions().stream()
                                .allMatch(r -> r.visible().isEmpty()),
                        "visibility construction switch");
                for (var mode : VisibilityPreference.values()) {
                    var query = TacticalQuery.configure(s -> s.origin(new Vec3(1, 1, 1))
                            .observers(List.of(new Vec3(7, 1, 1)))
                            .visibility(mode)
                            .distanceWeight(-.5F)
                            .visibilityWeight(2)
                            .spaceWeight(.25F)
                            .maximumResults(1000));
                    var candidates = graph.findBest(query);
                    check(
                            candidates.equals(retained.findBest(query)) && candidates.size() == regions.size(),
                            "native ranking and output quota");
                    for (int i = 0; i < candidates.size(); ++i) {
                        var candidate = candidates.get(i);
                        check(
                                candidate
                                                .position()
                                                .equals(regions.get(Math.toIntExact(candidate.region()))
                                                        .center())
                                        && candidate.visibleObserverCount() <= 1
                                        && Float.isFinite(candidate.score()),
                                "candidate geometry and visibility");
                        if (i > 0) check(candidates.get(i - 1).score() >= candidate.score(), "descending scores");
                    }
                }
                check(graph.findBest(s -> s.maximumResults(1)).size() == 1, "ranking quota");
                try (var limited = live.tactical(s -> s.maximumRegions(1));
                        var denied = live.tactical(s -> s.maximumEnumeratedVoxels(1));
                        var pairs = live.tactical(s -> s.maximumVisibilityPairs(1));
                        var invalid = live.tactical(s -> s.maximumRegions(0))) {
                    check(limited.info().regionCount() == 1, "construction output cap");
                    check(
                            denied.info().status() == TacticalBuildStatus.BUDGET_EXCEEDED
                                    && !denied.message().isEmpty(),
                            "enumeration budget diagnostic");
                    check(pairs.info().status() == TacticalBuildStatus.BUDGET_EXCEEDED, "visibility pair budget");
                    check(
                            invalid.info().status() == TacticalBuildStatus.INVALID_SETTINGS,
                            "invalid settings diagnostic");
                }
                volume.setOccupied(0, 0, 0, true);
                try {
                    graph.findBest(TacticalQuery.defaults());
                    throw new AssertionError("stale graph accepted");
                } catch (NativeException failure) {
                    check(failure.status() == NativeStatus.NOT_READY, "stale generation refusal");
                }
                check(
                        graph.regions().equals(regions)
                                && !retained.findBest(TacticalQuery.defaults()).isEmpty(),
                        "retained data and immutable source");
            }
        }
        try (retained) {
            check(
                    retained.info().status() == TacticalBuildStatus.SUCCESS
                            && !retained.findBest(TacticalQuery.defaults()).isEmpty(),
                    "source survives handle closure");
        }
        System.out.println("Java tactical contracts passed");
    }
}
