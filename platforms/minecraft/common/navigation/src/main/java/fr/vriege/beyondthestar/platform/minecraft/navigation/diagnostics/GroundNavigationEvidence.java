package fr.vriege.beyondthestar.platform.minecraft.navigation.diagnostics;

import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationProjectionOutcome;
import fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics.NavigationQueryDiagnostics;
import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Arrays;

/** Bounded, allocation-conscious extraction of geometry near a native projection query. */
public final class GroundNavigationEvidence {
    private static final int MAXIMUM_SAMPLED_TRIANGLES = 256;

    private final double horizontalExtent;
    private final double verticalExtent;
    private final long polygonCount;
    private final long walkableTriangleCount;
    private final int nearbyTriangleCount;
    private final int nearbyWalkableTriangleCount;
    private final float[] sampledWalkableTriangles;

    private GroundNavigationEvidence(
            double horizontalExtent,
            double verticalExtent,
            long polygonCount,
            long walkableTriangleCount,
            int nearbyTriangleCount,
            int nearbyWalkableTriangleCount,
            float[] sampledWalkableTriangles) {
        this.horizontalExtent = horizontalExtent;
        this.verticalExtent = verticalExtent;
        this.polygonCount = polygonCount;
        this.walkableTriangleCount = walkableTriangleCount;
        this.nearbyTriangleCount = nearbyTriangleCount;
        this.nearbyWalkableTriangleCount = nearbyWalkableTriangleCount;
        this.sampledWalkableTriangles = sampledWalkableTriangles;
    }

    public static GroundNavigationEvidence collect(
            float[] triangles, WorldVector start, GroundNavigationConfig config, GroundNavigationInfo info) {
        double horizontalExtent =
                Math.max(Math.max(config.agentRadius() * 4.0, config.cellSize() * 8.0), config.maximumClimb() * 2.0);
        double verticalExtent = Math.max(config.agentHeight() * 2.0, config.maximumClimb() * 2.0);
        double minimumX = start.x() - horizontalExtent;
        double maximumX = start.x() + horizontalExtent;
        double minimumY = start.y() - verticalExtent;
        double maximumY = start.y() + verticalExtent;
        double minimumZ = start.z() - horizontalExtent;
        double maximumZ = start.z() + horizontalExtent;
        double minimumUpNormal = Math.cos(Math.toRadians(config.maximumWalkableSlopeDegrees()));
        float[] samples = new float[MAXIMUM_SAMPLED_TRIANGLES * 9];
        int sampleSize = 0;
        int nearby = 0;
        int nearbyWalkable = 0;

        for (int index = 0; index < triangles.length; index += 9) {
            if (!intersects(triangles, index, minimumX, maximumX, minimumY, maximumY, minimumZ, maximumZ)) {
                continue;
            }
            ++nearby;
            if (!walkableCandidate(triangles, index, minimumUpNormal)) {
                continue;
            }
            ++nearbyWalkable;
            if (sampleSize < samples.length) {
                System.arraycopy(triangles, index, samples, sampleSize, 9);
                sampleSize += 9;
            }
        }
        return new GroundNavigationEvidence(
                horizontalExtent,
                verticalExtent,
                info.polygonCount(),
                info.walkableTriangleCount(),
                nearby,
                nearbyWalkable,
                Arrays.copyOf(samples, sampleSize));
    }

    public NavigationQueryDiagnostics diagnostics(
            long requestId, WorldVector start, WorldVector goal, NavigationProjectionOutcome outcome) {
        return new NavigationQueryDiagnostics(
                requestId,
                start,
                goal,
                horizontalExtent,
                verticalExtent,
                polygonCount,
                walkableTriangleCount,
                nearbyTriangleCount,
                nearbyWalkableTriangleCount,
                sampledWalkableTriangles,
                outcome);
    }

    private static boolean intersects(
            float[] triangle,
            int offset,
            double minimumX,
            double maximumX,
            double minimumY,
            double maximumY,
            double minimumZ,
            double maximumZ) {
        float triangleMinimumX = Math.min(triangle[offset], Math.min(triangle[offset + 3], triangle[offset + 6]));
        float triangleMaximumX = Math.max(triangle[offset], Math.max(triangle[offset + 3], triangle[offset + 6]));
        float triangleMinimumY = Math.min(triangle[offset + 1], Math.min(triangle[offset + 4], triangle[offset + 7]));
        float triangleMaximumY = Math.max(triangle[offset + 1], Math.max(triangle[offset + 4], triangle[offset + 7]));
        float triangleMinimumZ = Math.min(triangle[offset + 2], Math.min(triangle[offset + 5], triangle[offset + 8]));
        float triangleMaximumZ = Math.max(triangle[offset + 2], Math.max(triangle[offset + 5], triangle[offset + 8]));
        return triangleMaximumX >= minimumX
                && triangleMinimumX <= maximumX
                && triangleMaximumY >= minimumY
                && triangleMinimumY <= maximumY
                && triangleMaximumZ >= minimumZ
                && triangleMinimumZ <= maximumZ;
    }

    private static boolean walkableCandidate(float[] triangle, int offset, double minimumUpNormal) {
        double ux = triangle[offset + 3] - triangle[offset];
        double uy = triangle[offset + 4] - triangle[offset + 1];
        double uz = triangle[offset + 5] - triangle[offset + 2];
        double vx = triangle[offset + 6] - triangle[offset];
        double vy = triangle[offset + 7] - triangle[offset + 1];
        double vz = triangle[offset + 8] - triangle[offset + 2];
        double normalX = uy * vz - uz * vy;
        double normalY = uz * vx - ux * vz;
        double normalZ = ux * vy - uy * vx;
        double length = Math.sqrt(normalX * normalX + normalY * normalY + normalZ * normalZ);
        return length > 0.0 && normalY / length >= minimumUpNormal;
    }
}
