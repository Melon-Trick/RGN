package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;

/** Checks requested clearances across the native distance-storage boundaries through FFM. */
final class JavaGroundErosionTest {
    private JavaGroundErosionTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        var floor = new TriangleMesh(new float[] {
            0, 0, 0, 32, 32, 0, 0, 32, 0,
            0, 0, 0, 32, 0, 0, 32, 32, 0
        });
        var bounds = new Bounds3(new Vec3(0, 0, -1), new Vec3(32, 32, 3));
        for (var partitioning : GroundRegionPartitioning.values()) {
            try (var ground = sdk.createGroundNavigation(floor, bounds, policy(partitioning, 1))) {
                if (ground.info().polygonCount() == 0) {
                    throw new AssertionError("ordinary clearance must build: " + partitioning);
                }
            }
            for (int radius : new int[] {127, 128, 129, 255, 256, 32768}) {
                try (var ground = sdk.createGroundNavigation(floor, bounds, policy(partitioning, radius))) {
                    throw new AssertionError("clearance wrapped: " + partitioning + "/" + radius + " polygons="
                            + ground.info().polygonCount());
                } catch (NativeException failure) {
                    if (failure.status() != NativeStatus.BUILD_FAILED) {
                        throw new AssertionError("empty surface must preserve its typed refusal", failure);
                    }
                }
            }
        }
    }

    private static GroundNavigationConfig policy(GroundRegionPartitioning partitioning, float radius) {
        var base = GroundNavigationConfig.defaults();
        return new GroundNavigationConfig(
                1,
                base.cellHeight(),
                base.maximumWalkableSlopeDegrees(),
                base.agentHeight(),
                radius,
                base.maximumClimb(),
                base.maximumJumpRise(),
                base.maximumJumpDistance(),
                base.maximumFallDistance(),
                base.maximumEdgeLength(),
                base.maximumEdgeError(),
                0,
                0,
                base.maximumVerticesPerPolygon(),
                base.detailSampleDistance(),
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
                partitioning,
                base.maximumInspectionCells());
    }
}
