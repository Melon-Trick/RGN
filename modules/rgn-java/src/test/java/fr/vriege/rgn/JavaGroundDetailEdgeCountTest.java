package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;

/** Enabled detail sampling must preserve finite public source scales through native publication. */
final class JavaGroundDetailEdgeCountTest {
    private JavaGroundDetailEdgeCountTest() {}

    static void run() {
        var defaults = GroundNavigationConfig.defaults();
        int builds = 0;
        for (float scale : new float[] {1.F, 1e10F, 1e20F}) {
            var config = JavaGroundConfigFixture.configuration(
                    defaults, scale, 0, defaults.maximumEdgeError(), JavaGroundConfigFixture.Constructor.COMPLETE);
            float cell = config.cellSize();
            for (float shift : new float[] {-17.F, 0.F, 31.F}) {
                float origin = shift * cell, end = origin + 64 * cell;
                float z = config.cellHeight();
                var geometry = new TriangleMesh(new float[] {
                    origin, origin, z, end, origin, z, end, end, z,
                    origin, origin, z, end, end, z, origin, end, z
                });
                var bounds = new Bounds3(new Vec3(origin, origin, 0), new Vec3(end, end, 64 * cell));
                try (var provider = RGN.loadDefault().createGroundNavigation(geometry, bounds, config);
                        var engine = RGN.loadDefault().createNavigationEngine()) {
                    var region = engine.geometry().ground(geometry, bounds, setup -> setup.settings(config));
                    if (config.detailSampleDistance() <= 0
                            || provider.info().polygonCount() == 0
                            || engine.groundInfo(region).polygonCount() == 0) {
                        throw new AssertionError("enabled detail sampling lost its finite public scale");
                    }
                    ++builds;
                }
            }
        }
        System.out.println("Ground detail sampling FFM: " + builds + " builds and Engine publications");
    }
}
