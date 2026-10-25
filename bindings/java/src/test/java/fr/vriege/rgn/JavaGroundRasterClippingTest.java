package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.navigation.query.PathQuery;

/** The same clipped flat surface must remain navigable across source size and tessellation. */
final class JavaGroundRasterClippingTest {
    private JavaGroundRasterClippingTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        int built = 0, publications = 0, directions = 0;
        for (var partition : GroundRegionPartitioning.values()) {
            for (float scale : new float[] {.25F, 1, 4}) {
                for (float offset : new float[] {-17, 31}) {
                    var config = JavaGroundConfigFixture.rasterPolicy(scale, partition);
                    var origin = new Vec3(offset * scale, offset * scale, offset * scale);
                    var bounds = new Bounds3(
                            origin,
                            new Vec3(origin.x() + 12 * scale, origin.y() + 12 * scale, origin.z() + 16 * scale));
                    var start = new Vec3(origin.x() + 3 * scale, origin.y() + 3 * scale, origin.z() + scale);
                    var goal = new Vec3(origin.x() + 9 * scale, origin.y() + 9 * scale, origin.z() + scale);
                    for (float extent : new float[] {1e8F, 1e10F, 1e20F}) {
                        for (int axes : new int[] {1, 2, 3}) {
                            for (boolean fan : new boolean[] {false, true}) {
                                var geometry = floor(origin, scale, extent, axes, fan);
                                try (var provider = sdk.createGroundNavigation(geometry, bounds, config);
                                        var engine = sdk.createNavigationEngine()) {
                                    var region =
                                            engine.geometry().ground(geometry, bounds, setup -> setup.settings(config));
                                    require(
                                            engine.groundInfo(region).polygonCount() > 0
                                                    && provider.info().polygonCount() > 0,
                                            "finite clipped floor must publish a nonempty native/Engine mesh");
                                    ++built;
                                    ++publications;
                                    try (var forward = provider.findPath(PathQuery.between(start, goal));
                                            var reverse = provider.findPath(PathQuery.between(goal, start))) {
                                        require(
                                                forward.pointCount() >= 2 && reverse.pointCount() >= 2,
                                                "source extent/tessellation changed clipped routes");
                                        directions += 2;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        System.out.println("Ground spatial raster FFM: " + built + " builds, " + publications + " Engine publications, "
                + directions + " route directions");
    }

    private static TriangleMesh floor(Vec3 origin, float scale, float extent, int axes, boolean fan) {
        float x = ((axes & 1) != 0 ? extent : 16) * scale;
        float y = ((axes & 2) != 0 ? extent : 16) * scale;
        float z = origin.z() + scale;
        var points = new float[][] {
            {origin.x() - x, origin.y() - y, z}, {origin.x() + x, origin.y() - y, z},
            {origin.x() + x, origin.y() + y, z}, {origin.x() - x, origin.y() + y, z},
            {origin.x(), origin.y(), z}
        };
        int[] indices = fan ? new int[] {0, 1, 4, 1, 2, 4, 2, 3, 4, 3, 0, 4} : new int[] {0, 1, 2, 0, 2, 3};
        var vertices = new float[indices.length * 3];
        for (int i = 0; i < indices.length; ++i) System.arraycopy(points[indices[i]], 0, vertices, i * 3, 3);
        return new TriangleMesh(vertices);
    }

    private static void require(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }
}
