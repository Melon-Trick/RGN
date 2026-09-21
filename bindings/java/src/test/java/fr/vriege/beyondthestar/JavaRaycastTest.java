package fr.vriege.beyondthestar;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.navigation.world.ConeCastQuery;
import fr.vriege.beyondthestar.navigation.world.ConeCastResult;
import fr.vriege.beyondthestar.navigation.world.RaycastQuery;
import fr.vriege.beyondthestar.navigation.world.RaycastResult;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeVoxel;
import java.util.List;

final class JavaRaycastTest {
    private JavaRaycastTest() {}

    private static void check(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }

    static void run() {
        var sdk = BeyondTheStars.loadDefault();
        var start = new Vec3(.25F, .75F, .75F);
        var end = new Vec3(7.75F, .75F, .75F);
        var ray = RaycastQuery.between(
                start, end, s -> s.start(start).end(end).radius(0).collectTraversal(true));
        var cone = ConeCastQuery.configure(s -> s.origin(start)
                .direction(Vec3.FORWARD)
                .length(8)
                .halfAngleRadians(.5F)
                .maximumResults(20));
        RaycastResult retainedRay;
        ConeCastResult retainedCone;
        long firstId;
        long secondId;
        try (var a = sdk.createVolume(VolumeConfig.defaults(new Bounds3(Vec3.ZERO, new Vec3(4, 4, 4)), .5F));
                var b = sdk.createVolume(
                        VolumeConfig.defaults(new Bounds3(new Vec3(4, 0, 0), new Vec3(8, 4, 4)), .5F));
                var old = a.captureProvider();
                var frozen = old.spatialQueries();
                var first = a.spatialQueries();
                var second = b.spatialQueries()) {
            firstId = a.id();
            secondId = b.id();
            a.setOccupied(3, 1, 1, true);
            b.setOccupied(1, 1, 1, true);
            retainedRay = first.traceAcross(List.of(second), ray);
            var info = retainedRay.info();
            check(
                    info.blocked() && info.volume() == firstId && info.voxel().equals(new VoxelCoordinate(3, 1, 1)),
                    "first hit and volume");
            check(
                    info.fraction() > 0 && info.fraction() < 1 && info.normal().equals(new Vec3(-1, 0, 0)),
                    "fraction and normal");
            check(retainedRay.traversal().stream().anyMatch(v -> v.volume() == secondId), "both volume identities");
            check(retainedRay.hitTraversal().stream().allMatch(v -> v.volume() == firstId), "hit volume traversal");
            try (var reverse = first.traceAcross(
                    List.of(second), RaycastQuery.between(end, start, s -> s.collectTraversal(true)))) {
                check(
                        reverse.info().volume() == secondId
                                && reverse.info().normal().equals(Vec3.FORWARD),
                        "reverse nearest hit");
            }
            try (var single = first.trace(start, end, s -> s.collectTraversal(true));
                    var hidden = first.trace(RaycastQuery.between(start, end));
                    var captured = frozen.trace(ray)) {
                check(single.info().position().equals(info.position()), "scalar hit equals closest multi hit");
                check(single.traversal().equals(single.hitTraversal()), "scalar traversal");
                check(
                        hidden.traversal().isEmpty()
                                && hidden.hitTraversal().isEmpty()
                                && hidden.info().visitedVoxelCount() > 0,
                        "collection disabled preserves visits");
                check(
                        !captured.info().blocked()
                                && captured.info().volume() == 0
                                && !captured.hitTraversal().isEmpty(),
                        "immutable clear generation and local visits");
            }
            retainedCone = first.castConeAcross(List.of(second), cone);
            check(
                    retainedCone
                            .voxels()
                            .equals(List.of(
                                    new VolumeVoxel(firstId, new VoxelCoordinate(3, 1, 1)),
                                    new VolumeVoxel(secondId, new VoxelCoordinate(1, 1, 1)))),
                    "cone identities and cells");
            try (var local = first.castCone(cone);
                    var quota = first.castCone(s -> s.origin(start).length(8).maximumResults(0));
                    var repeated = first.castConeAcross(List.of(first), cone);
                    var invalid = first.castCone(s -> s.direction(Vec3.ZERO))) {
                check(local.info().voxelCount() == 1 && !local.info().truncated(), "single cone");
                check(quota.info().voxelCount() == 0 && quota.info().truncated(), "zero quota exact native truncation");
                check(
                        repeated.voxels().size() == 2
                                && repeated.voxels()
                                        .get(0)
                                        .equals(repeated.voxels().get(1)),
                        "repeated sources preserve native order");
                check(
                        invalid.voxels().isEmpty() && invalid.info().testedVoxelCount() == 0,
                        "invalid cone empty semantics");
            }
        }
        try (retainedRay;
                retainedCone) {
            check(
                    retainedRay.info().volume() == firstId
                            && !retainedRay.traversal().isEmpty(),
                    "ray survives sources");
            check(retainedCone.voxels().get(1).volume() == secondId, "cone survives sources");
        }
        System.out.println("Java exact raycast and cone contracts passed");
    }
}
