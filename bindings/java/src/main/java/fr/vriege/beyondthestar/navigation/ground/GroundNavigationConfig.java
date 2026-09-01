package fr.vriege.beyondthestar.navigation.ground;

/**
 * Rasterization, agent and polygonization policy for a ground navigation mesh.
 *
 * <p>Agent dimensions are baked into the mesh. A query may request a smaller radius but never a
 * larger one. Cell dimensions control fidelity and build cost; reducing them increases memory and
 * rasterization work nonlinearly. Hard limits are security and latency boundaries and should be
 * selected from production telemetry.</p>
 *
 * @param cellSize horizontal raster-cell size in world units
 * @param cellHeight vertical raster-cell size in world units
 * @param maximumWalkableSlopeDegrees steepest surface angle considered walkable, in degrees
 * @param agentHeight minimum free vertical space required by the represented agent
 * @param agentRadius horizontal clearance baked around obstacles
 * @param maximumClimb greatest traversable vertical step in world units
 * @param maximumJumpRise greatest upward discontinuity eligible for generated jump links
 * @param maximumJumpDistance maximum horizontal endpoint separation for generated jump links
 * @param maximumFallDistance greatest downward discontinuity eligible for generated fall links
 * @param maximumEdgeLength longest permitted polygon edge in world units
 * @param maximumEdgeError maximum contour simplification error
 * @param minimumRegionSize minimum retained connected-region area
 * @param mergedRegionSize connected-region area eligible for merging
 * @param maximumVerticesPerPolygon upper bound on vertices in a navigation polygon
 * @param detailSampleDistance sampling interval used for the detail mesh
 * @param detailSampleMaximumError maximum permitted detail-mesh height error
 * @param spanMergeThreshold maximum neighboring-span height difference eligible for merging
 * @param maximumTriangles hard limit on input triangles accepted by one build
 * @param maximumCellCount hard limit on raster cells allocated by one build
 * @param maximumPathPolygons hard limit on polygons visited by one path query
 * @param maximumStraightPathPoints hard limit on points returned by one path query
 * @param maximumGeneratedLinks hard budget for generated jump and fall links; zero disables generation
 */
public record GroundNavigationConfig(
        float cellSize,
        float cellHeight,
        float maximumWalkableSlopeDegrees,
        float agentHeight,
        float agentRadius,
        float maximumClimb,
        float maximumJumpRise,
        float maximumJumpDistance,
        float maximumFallDistance,
        float maximumEdgeLength,
        float maximumEdgeError,
        int minimumRegionSize,
        int mergedRegionSize,
        int maximumVerticesPerPolygon,
        float detailSampleDistance,
        float detailSampleMaximumError,
        int spanMergeThreshold,
        long maximumTriangles,
        long maximumCellCount,
        long maximumPathPolygons,
        long maximumStraightPathPoints,
        long maximumGeneratedLinks) {
    /** Validates the complete native ground-build policy before crossing the FFM boundary. */
    public GroundNavigationConfig {
        if (!finitePositive(cellSize)
                || !finitePositive(cellHeight)
                || !Float.isFinite(maximumWalkableSlopeDegrees)
                || maximumWalkableSlopeDegrees < 0.0F
                || maximumWalkableSlopeDegrees > 90.0F
                || !finitePositive(agentHeight)
                || !Float.isFinite(agentRadius)
                || agentRadius < 0.0F
                || !Float.isFinite(maximumClimb)
                || maximumClimb < 0.0F
                || !Float.isFinite(maximumJumpRise)
                || maximumJumpRise < maximumClimb
                || !Float.isFinite(maximumJumpDistance)
                || maximumJumpDistance < 0.0F
                || !Float.isFinite(maximumFallDistance)
                || maximumFallDistance < 0.0F
                || !finitePositive(maximumEdgeLength)
                || !finitePositive(maximumEdgeError)
                || minimumRegionSize < 0
                || mergedRegionSize < 0
                || maximumVerticesPerPolygon < 3
                || !Float.isFinite(detailSampleDistance)
                || detailSampleDistance < 0.0F
                || !Float.isFinite(detailSampleMaximumError)
                || detailSampleMaximumError < 0.0F
                || spanMergeThreshold < 0
                || maximumTriangles <= 0
                || maximumCellCount <= 0
                || maximumPathPolygons <= 0
                || maximumStraightPathPoints <= 0
                || maximumGeneratedLinks < 0) {
            throw new IllegalArgumentException("invalid ground navigation configuration");
        }
    }

    /**
     * Returns the native production defaults.
     *
     * @return a validated general-purpose ground-navigation policy
     */
    public static GroundNavigationConfig defaults() {
        return new GroundNavigationConfig(
                0.3F,
                0.2F,
                45.0F,
                2.0F,
                0.5F,
                0.5F,
                0.5F,
                1.5F,
                0.5F,
                12.0F,
                1.3F,
                8,
                20,
                6,
                6.0F,
                1.0F,
                1,
                5_000_000L,
                16_777_216L,
                2_048L,
                512L,
                0L);
    }

    private static boolean finitePositive(float value) {
        return Float.isFinite(value) && value > 0.0F;
    }
}
