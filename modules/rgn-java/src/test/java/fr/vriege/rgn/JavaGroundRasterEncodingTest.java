package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;

/** Non-encodable voxel geometry must refuse through C/FFM without replacing admitted state. */
final class JavaGroundRasterEncodingTest {
    private JavaGroundRasterEncodingTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        int standalone = 0, published = 0, refusals = 0, routes = 0;
        for (var partition : GroundRegionPartitioning.values()) {
            for (float scale : new float[] {.25F, 1, 4}) {
                for (float offset : new float[] {-17, 31}) {
                    var config = JavaGroundConfigFixture.rasterPolicy(scale, partition);
                    var origin = new Vec3(-17 * scale, 31 * scale, offset * scale);
                    var bounds = new Bounds3(
                            origin,
                            new Vec3(origin.x() + 12 * scale, origin.y() + 12 * scale, origin.z() + 2.0e10F * scale));
                    var start = new Vec3(origin.x() + 3 * scale, origin.y() + 3 * scale, origin.z() + scale);
                    var goal = new Vec3(origin.x() + 9 * scale, origin.y() + 9 * scale, origin.z() + scale);
                    try (var admitted = sdk.createGroundNavigation(floor(scale, origin, 1), bounds, config);
                            var engine = sdk.createNavigationEngine()) {
                        var before = admitted.info();
                        var region = engine.geometry()
                                .ground(floor(scale, origin, 1), bounds, setup -> setup.settings(config));
                        var engineBefore = engine.groundInfo(region);
                        ++standalone;
                        ++published;
                        for (float height : new float[] {8191, 8192, 10000, 1.0e10F}) {
                            var geometry = floor(scale, origin, height);
                            try (var invalid = sdk.createGroundNavigation(geometry, bounds, config)) {
                                throw new AssertionError("saturated candidate admitted: "
                                        + invalid.info().polygonCount());
                            } catch (NativeException failure) {
                                require(
                                        failure.status() == NativeStatus.INVALID_ARGUMENT,
                                        "voxel representation refusal changed category");
                                ++refusals;
                            }
                            try {
                                engine.geometry().ground(geometry, bounds, setup -> setup.settings(config));
                                throw new AssertionError("Engine admitted a saturated voxel candidate");
                            } catch (NativeException failure) {
                                require(
                                        failure.status() == NativeStatus.INVALID_ARGUMENT,
                                        "Engine voxel representation refusal changed category");
                                ++refusals;
                            }
                        }
                        require(
                                admitted.info().equals(before)
                                        && engine.groundInfo(region).equals(engineBefore),
                                "refused candidates must not change prior native/Engine metadata");
                        try (var forward = admitted.findPath(PathQuery.between(start, goal));
                                var reverse = admitted.findPath(PathQuery.between(goal, start))) {
                            require(
                                    forward.pointCount() >= 2 && reverse.pointCount() >= 2,
                                    "prior admitted routes must remain usable in both directions");
                            routes += 2;
                        }
                    }
                }
            }
        }
        System.out.println("Ground voxel encoding FFM: " + standalone + " standalone builds, " + published
                + " Engine publications, " + refusals + " typed refusals, " + routes + " retained route directions");
    }

    private static TriangleMesh floor(float scale, Vec3 origin, float height) {
        float x = origin.x(), y = origin.y(), z = origin.z() + height * scale, edge = 12 * scale;
        return new TriangleMesh(new float[] {
            x, y, z, x + edge, y + edge, z, x, y + edge, z, x, y, z, x + edge, y, z, x + edge, y + edge, z
        });
    }

    private static void require(boolean value, String message) {
        if (!value) throw new AssertionError(message);
    }
}
