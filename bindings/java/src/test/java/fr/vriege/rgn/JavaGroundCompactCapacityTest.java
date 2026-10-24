package fr.vriege.rgn;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundRegionPartitioning;
import fr.vriege.rgn.runtime.NativeException;
import fr.vriege.rgn.runtime.NativeStatus;

/** Column representation refusals must survive C transport and FFM without publication. */
final class JavaGroundCompactCapacityTest {
    private JavaGroundCompactCapacityTest() {}

    static void run() {
        var sdk = RGN.loadDefault();
        for (var partition : GroundRegionPartitioning.values()) {
            for (float scale : new float[] {.25F, 1, 4}) {
                var config = policy(scale, partition);
                var bounds = new Bounds3(new Vec3(0, 0, -scale), new Vec3(12 * scale, 12 * scale, 4 * scale));
                var stacked = new Bounds3(new Vec3(0, 0, -scale), new Vec3(12 * scale, 12 * scale, 774 * scale));
                try (var admitted = sdk.createGroundNavigation(floors(1, scale), bounds, config)) {
                    long polygons = admitted.info().polygonCount();
                    if (polygons == 0) throw new AssertionError("single-floor control must build");
                    for (int count : new int[] {64, 65, 257}) {
                        try (var unsupported = sdk.createGroundNavigation(floors(count, scale), stacked, config)) {
                            throw new AssertionError("unencodable column/links admitted: "
                                    + unsupported.info().polygonCount());
                        } catch (NativeException failure) {
                            if (failure.status() != NativeStatus.INVALID_ARGUMENT) {
                                throw new AssertionError("capacity refusal must retain INVALID_ARGUMENT", failure);
                            }
                        }
                    }
                    if (admitted.info().polygonCount() != polygons) {
                        throw new AssertionError("separate refused candidate changed admitted Ground");
                    }
                }
            }
        }
    }

    private static TriangleMesh floors(int count, float scale) {
        float[] vertices = new float[count * 18];
        for (int i = 0; i < count; ++i) {
            float z = 3F * i * scale;
            float edge = 12 * scale;
            float[] floor = {0, 0, z, edge, edge, z, 0, edge, z, 0, 0, z, edge, 0, z, edge, edge, z};
            System.arraycopy(floor, 0, vertices, i * 18, 18);
        }
        return new TriangleMesh(vertices);
    }

    private static GroundNavigationConfig policy(float scale, GroundRegionPartitioning partition) {
        var base = GroundNavigationConfig.defaults();
        return new GroundNavigationConfig(
                scale,
                scale,
                base.maximumWalkableSlopeDegrees(),
                scale,
                0,
                0,
                0,
                base.maximumJumpDistance(),
                base.maximumFallDistance(),
                base.maximumEdgeLength() * scale,
                base.maximumEdgeError(),
                0,
                0,
                base.maximumVerticesPerPolygon(),
                0,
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
                partition,
                0);
    }
}
