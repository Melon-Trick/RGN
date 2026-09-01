package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

import fr.vriege.beyondthestar.platform.minecraft.contract.world.WorldVector;
import java.util.Objects;

/**
 * Immutable evidence collected around one ground-navmesh path query.
 *
 * <p>The sampled triangles remain in host world coordinates. They are candidate walkable input
 * surfaces, not reconstructed navigation polygons, and are intentionally bounded for rendering.</p>
 */
public final class NavigationQueryDiagnostics {
    private final long requestId;
    private final WorldVector start;
    private final WorldVector goal;
    private final double horizontalProjectionExtent;
    private final double verticalProjectionExtent;
    private final long polygonCount;
    private final long walkableTriangleCount;
    private final int nearbyTriangleCount;
    private final int nearbyWalkableTriangleCount;
    private final float[] sampledWalkableTriangles;
    private final NavigationProjectionOutcome outcome;

    public NavigationQueryDiagnostics(
            long requestId,
            WorldVector start,
            WorldVector goal,
            double horizontalProjectionExtent,
            double verticalProjectionExtent,
            long polygonCount,
            long walkableTriangleCount,
            int nearbyTriangleCount,
            int nearbyWalkableTriangleCount,
            float[] sampledWalkableTriangles,
            NavigationProjectionOutcome outcome) {
        if (requestId < 0L
                || !Double.isFinite(horizontalProjectionExtent)
                || horizontalProjectionExtent <= 0.0
                || !Double.isFinite(verticalProjectionExtent)
                || verticalProjectionExtent <= 0.0
                || polygonCount < 0L
                || walkableTriangleCount < 0L
                || nearbyTriangleCount < 0
                || nearbyWalkableTriangleCount < 0
                || nearbyWalkableTriangleCount > nearbyTriangleCount) {
            throw new IllegalArgumentException("invalid navigation-query diagnostics");
        }
        this.requestId = requestId;
        this.start = Objects.requireNonNull(start, "start");
        this.goal = Objects.requireNonNull(goal, "goal");
        this.horizontalProjectionExtent = horizontalProjectionExtent;
        this.verticalProjectionExtent = verticalProjectionExtent;
        this.polygonCount = polygonCount;
        this.walkableTriangleCount = walkableTriangleCount;
        this.nearbyTriangleCount = nearbyTriangleCount;
        this.nearbyWalkableTriangleCount = nearbyWalkableTriangleCount;
        Objects.requireNonNull(sampledWalkableTriangles, "sampledWalkableTriangles");
        if (sampledWalkableTriangles.length % 9 != 0) {
            throw new IllegalArgumentException("sampled diagnostics must contain complete triangles");
        }
        this.sampledWalkableTriangles = sampledWalkableTriangles.clone();
        this.outcome = Objects.requireNonNull(outcome, "outcome");
    }

    public long requestId() {
        return requestId;
    }

    public WorldVector start() {
        return start;
    }

    public WorldVector goal() {
        return goal;
    }

    public double horizontalProjectionExtent() {
        return horizontalProjectionExtent;
    }

    public double verticalProjectionExtent() {
        return verticalProjectionExtent;
    }

    public long polygonCount() {
        return polygonCount;
    }

    public long walkableTriangleCount() {
        return walkableTriangleCount;
    }

    public int nearbyTriangleCount() {
        return nearbyTriangleCount;
    }

    public int nearbyWalkableTriangleCount() {
        return nearbyWalkableTriangleCount;
    }

    public float[] sampledWalkableTriangles() {
        return sampledWalkableTriangles.clone();
    }

    public NavigationProjectionOutcome outcome() {
        return outcome;
    }
}
