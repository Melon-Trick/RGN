package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.PathResultStatus;
import fr.vriege.beyondthestar.navigation.query.ReplanConfig;
import fr.vriege.beyondthestar.navigation.query.ReplanLevel;
import fr.vriege.beyondthestar.navigation.query.RouteRepair;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.ArrayList;
import java.util.List;

final class JavaReplanTest {
    private JavaReplanTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        RouteRepair retained;
        try (var volume = sdk.createVolume(
                        VolumeConfig.defaults(new Bounds3(new Vec3(-4, -4, -4), new Vec3(4, 4, 4)), .5F));
                var wall = volume.occlusion()) {
            var positions = List.of(
                    new Vec3(-3.5F, -2, 0),
                    new Vec3(-1, -2, 0),
                    new Vec3(1, -2, 0),
                    new Vec3(3, -2, 0),
                    new Vec3(3, 2, 0));
            var points = positions.stream()
                    .map(p -> new PathData.Point(
                            p, new VoxelCoordinate(0, 0, 0), volume.id(), Vec3.ZERO, Vec3.ZERO, 0, 0, 0, 0))
                    .toList();
            var query = PathQuery.between(positions.getFirst(), positions.getLast());
            var defaults = ReplanConfig.defaults();
            check(
                    defaults.maximumValidatedSegments() == 64
                            && defaults.maximumRepairCandidates() == 16
                            && defaults.enablePartialReplan(),
                    "native defaults");
            try (var original = sdk.createPath(s -> s.points(points))) {
                try (var result = volume.repair(original, query)) {
                    check(
                            result.info().level() == ReplanLevel.LOCAL_AVOIDANCE
                                    && result.info().searchedNodes() == 0,
                            "reuse without search");
                }
                var cells = new ArrayList<VoxelCoordinate>();
                for (int z = 6; z <= 9; ++z)
                    for (int y = 2; y <= 6; ++y) for (int x = 7; x <= 8; ++x) cells.add(new VoxelCoordinate(x, y, z));
                wall.update(cells);
                try (var result = volume.repair(
                                original,
                                query,
                                s -> s.maximumValidatedSegments(64)
                                        .maximumRepairCandidates(16)
                                        .enablePartialReplan(true));
                        var repaired = result.path().orElseThrow();
                        var provider = volume.captureProvider();
                        var oracle = provider.captureMotionConstraint(repaired)) {
                    var info = result.info();
                    check(
                            info.level() == ReplanLevel.PARTIAL_REPLAN
                                    && info.status() == PathResultStatus.SUCCESS
                                    && info.repairCandidatesEvaluated() == 1
                                    && info.reusedPathPoints() > 0,
                            "partial repair counters");
                    var route = repaired.data().points();
                    for (int i = 1; i < route.size(); ++i)
                        check(
                                oracle.permitsSegment(
                                        route.get(i - 1).position(),
                                        route.get(i).position(),
                                        0),
                                "swept segment safety");
                    check(original.data().points().equals(points), "input unchanged");
                }
                retained = volume.repair(original, query, s -> s.enablePartialReplan(false));
                check(retained.info().level() == ReplanLevel.FULL_REPLAN, "forced full repair");
                try (var semantic = sdk.createPath(s ->
                                s.points(points).discontinuities(List.of(new PathData.Discontinuity(17, 27, 1, 2))));
                        var refused = volume.repair(semantic, query)) {
                    check(
                            refused.info().status() == PathResultStatus.INVALID_REQUEST
                                    && refused.path().isEmpty()
                                    && !refused.message().isEmpty(),
                            "action boundary refused before rewrite");
                }
            }
        }
        try (retained;
                var path = retained.path().orElseThrow()) {
            check(path.pointCount() > 1, "repair result survives source closure");
        }
        System.out.println("Java route repair contracts passed");
    }
}
