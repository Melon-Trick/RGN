package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;

/** Horizontal and vertical cell sizes are independent public inputs, including subnormal cells. */
final class JavaGroundHeightSamplingTest {
    private JavaGroundHeightSamplingTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        int builds = 0;
        for (var partition : GroundRegionPartitioning.values()) {
            var base = JavaGroundConfigFixture.rasterPolicy(1, partition);
            for (float cell : new float[] {1.F, 1e-20F, 1e-38F, 1e-40F, Float.MIN_VALUE}) {
                for (float sampling : new float[] {0, 6}) {
                    var config = policy(base, cell, sampling);
                    var geometry = new TriangleMesh(new float[] {
                        0, 0, 1, 12 * cell, 0, 1, 12 * cell, 12 * cell, 1, 0, 0, 1, 12 * cell, 12 * cell, 1, 0,
                        12 * cell, 1
                    });
                    var bounds = new Bounds3(new Vec3(0, 0, 0), new Vec3(12 * cell, 12 * cell, 16));
                    try (var provider = sdk.createGroundNavigation(geometry, bounds, config);
                            var engine = sdk.createNavigationEngine()) {
                        var region = engine.geometry().ground(geometry, bounds, setup -> setup.settings(config));
                        if (provider.info().polygonCount() == 0
                                || engine.groundInfo(region).polygonCount() == 0) {
                            throw new AssertionError("independent cell scales lost their native height samples");
                        }
                        ++builds;
                    }
                }
            }
        }
        System.out.println("Ground height sampling FFM: " + builds + " builds and Engine publications");
    }

    private static GroundNavigationConfig policy(GroundNavigationConfig base, float cell, float sampling) {
        return new GroundNavigationConfig(
                cell,
                base.cellHeight(),
                base.maximumWalkableSlopeDegrees(),
                base.agentHeight(),
                base.agentRadius(),
                base.maximumClimb(),
                base.maximumJumpRise(),
                base.maximumJumpDistance(),
                base.maximumFallDistance(),
                0,
                base.maximumEdgeError(),
                base.minimumRegionSize(),
                base.mergedRegionSize(),
                base.maximumVerticesPerPolygon(),
                sampling,
                base.detailSampleMaximumError(),
                base.spanMergeThreshold(),
                base.maximumTriangles(),
                base.maximumCellCount(),
                base.maximumPathPolygons(),
                base.maximumStraightPathPoints(),
                base.maximumGeneratedLinks(),
                base.candidateLinkOversampling(),
                base.maximumCandidateLinks(),
                base.maximumRejectedLinkDiagnostics(),
                base.regionPartitioning(),
                base.maximumInspectionCells());
    }
}
