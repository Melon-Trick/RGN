package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.navigation.query.PathQuery;

/** Exercises the public disabled-sampling policy through real FFM calls. */
final class JavaGroundDetailSamplingTest {
    private JavaGroundDetailSamplingTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        var floor = new TriangleMesh(new float[] {
            0, 0, 0, 24, 24, 0, 0, 24, 0,
            0, 0, 0, 24, 0, 0, 24, 24, 0
        });
        var bounds = new Bounds3(new Vec3(0, 0, -2), new Vec3(24, 24, 6));
        var start = new Vec3(3, 3, 0);
        var goal = new Vec3(21, 21, 0);
        for (var partitioning : GroundRegionPartitioning.values()) {
            var base = GroundNavigationConfig.defaults().withRegionPartitioning(partitioning);
            for (float sampling : new float[] {0, .5F, Math.nextDown(.9F), .9F, 6}) {
                try (var ground = sdk.createGroundNavigation(floor, bounds, sampling(base, sampling));
                        var forward = ground.findPath(PathQuery.between(start, goal));
                        var reverse = ground.findPath(PathQuery.between(goal, start))) {
                    if (ground.info().polygonCount() == 0 || forward.pointCount() < 2 || reverse.pointCount() < 2) {
                        throw new AssertionError(
                                "detail sampling must retain both route directions: " + partitioning + "/" + sampling);
                    }
                }
            }
        }
    }

    private static GroundNavigationConfig sampling(GroundNavigationConfig base, float sampling) {
        return new GroundNavigationConfig(
                base.cellSize(),
                base.cellHeight(),
                base.maximumWalkableSlopeDegrees(),
                base.agentHeight(),
                base.agentRadius(),
                base.maximumClimb(),
                base.maximumJumpRise(),
                base.maximumJumpDistance(),
                base.maximumFallDistance(),
                base.maximumEdgeLength(),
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
                0,
                base.candidateLinkOversampling(),
                base.maximumCandidateLinks(),
                base.maximumRejectedLinkDiagnostics(),
                base.regionPartitioning(),
                base.maximumInspectionCells());
    }
}
