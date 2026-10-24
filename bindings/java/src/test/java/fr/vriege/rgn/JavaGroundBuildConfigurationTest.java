package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;

/** Unsupported derived native values must retain the existing typed refusal through FFM. */
final class JavaGroundBuildConfigurationTest {
    private JavaGroundBuildConfigurationTest() {}

    private enum Case {
        CONTROL,
        RADIUS,
        HEIGHT,
        CLIMB,
        EDGE,
        HEIGHT_DIVISION,
        MINIMUM_AREA,
        MERGED_AREA,
        DETAIL_DISTANCE,
        DETAIL_ERROR,
        GRID_PRODUCT
    }

    static void run() {
        var sdk = RGN.loadDefault();
        var floor = new TriangleMesh(new float[] {
            0, 0, 0, 32, 32, 0, 0, 32, 0,
            0, 0, 0, 32, 0, 0, 32, 32, 0
        });
        var bounds = new Bounds3(new Vec3(0, 0, -1), new Vec3(32, 32, 4));
        var large = new Bounds3(new Vec3(0, 0, -1), new Vec3(50000, 50000, 4));
        for (var partition : GroundRegionPartitioning.values()) {
            try (var ground = sdk.createGroundNavigation(floor, bounds, policy(Case.CONTROL, partition))) {
                if (ground.info().polygonCount() == 0) {
                    throw new AssertionError("ordinary configuration must build");
                }
            }
            for (var test : Case.values()) {
                if (test == Case.CONTROL) continue;
                if (test == Case.MERGED_AREA) {
                    try (var ground = sdk.createGroundNavigation(floor, bounds, policy(test, partition))) {
                        if (ground.info().polygonCount() == 0)
                            throw new AssertionError("large merge threshold must build");
                    }
                    continue;
                }
                var selected = test == Case.GRID_PRODUCT ? large : bounds;
                try (var ground = sdk.createGroundNavigation(floor, selected, policy(test, partition))) {
                    throw new AssertionError("unsupported native configuration admitted: " + test + "/" + partition
                            + " polygons=" + ground.info().polygonCount());
                } catch (NativeException failure) {
                    var expected =
                            test == Case.MINIMUM_AREA ? NativeStatus.BUILD_FAILED : NativeStatus.INVALID_ARGUMENT;
                    if (failure.status() != expected) {
                        throw new AssertionError("native configuration refusal changed category: " + test, failure);
                    }
                }
            }
        }
    }

    private static GroundNavigationConfig policy(Case test, GroundRegionPartitioning partition) {
        var base = GroundNavigationConfig.defaults();
        float cell = test == Case.DETAIL_DISTANCE ? 2 : 1;
        float vertical =
                switch (test) {
                    case HEIGHT_DIVISION -> Float.MIN_NORMAL;
                    case DETAIL_ERROR -> 2;
                    default -> base.cellHeight();
                };
        return new GroundNavigationConfig(
                cell,
                vertical,
                base.maximumWalkableSlopeDegrees(),
                test == Case.HEIGHT ? Float.MAX_VALUE : base.agentHeight(),
                test == Case.RADIUS ? Float.MAX_VALUE : base.agentRadius(),
                test == Case.CLIMB ? Float.MAX_VALUE : base.maximumClimb(),
                test == Case.CLIMB ? Float.MAX_VALUE : base.maximumJumpRise(),
                base.maximumJumpDistance(),
                base.maximumFallDistance(),
                test == Case.EDGE ? Float.MAX_VALUE : base.maximumEdgeLength(),
                base.maximumEdgeError(),
                test == Case.MINIMUM_AREA ? 46341 : 0,
                test == Case.MERGED_AREA ? 46341 : 0,
                base.maximumVerticesPerPolygon(),
                test == Case.DETAIL_DISTANCE ? Float.MAX_VALUE : base.detailSampleDistance(),
                test == Case.DETAIL_ERROR ? Float.MAX_VALUE : base.detailSampleMaximumError(),
                base.spanMergeThreshold(),
                base.maximumTriangles(),
                test == Case.GRID_PRODUCT ? 2_500_000_000L : base.maximumCellCount(),
                base.maximumPathPolygons(),
                base.maximumStraightPathPoints(),
                0,
                base.candidateLinkOversampling(),
                base.maximumCandidateLinks(),
                base.maximumRejectedLinkDiagnostics(),
                partition,
                base.maximumInspectionCells());
    }
}
