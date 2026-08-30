package fr.vriege.beyondthestar;

/**
 * Rasterization, agent and polygonization policy for a ground navigation mesh.
 *
 * <p>Agent dimensions are baked into the mesh. A query may request a smaller radius but never a
 * larger one. Cell dimensions control fidelity and build cost; reducing them increases memory and
 * rasterization work nonlinearly. Hard limits are security and latency boundaries and should be
 * selected from production telemetry.</p>
 */
public record GroundNavigationConfig(
    float cellSize,
    float cellHeight,
    float maximumWalkableSlopeDegrees,
    float agentHeight,
    float agentRadius,
    float maximumClimb,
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
    long maximumStraightPathPoints
) {
    /** Validates the complete native ground-build policy before crossing the FFM boundary. */
    public GroundNavigationConfig {
        if (!finitePositive(cellSize) || !finitePositive(cellHeight)
            || !Float.isFinite(maximumWalkableSlopeDegrees)
            || maximumWalkableSlopeDegrees < 0.0F || maximumWalkableSlopeDegrees > 90.0F
            || !finitePositive(agentHeight) || !Float.isFinite(agentRadius) || agentRadius < 0.0F
            || !Float.isFinite(maximumClimb) || maximumClimb < 0.0F
            || !finitePositive(maximumEdgeLength) || !finitePositive(maximumEdgeError)
            || minimumRegionSize < 0 || mergedRegionSize < 0
            || maximumVerticesPerPolygon < 3 || !Float.isFinite(detailSampleDistance)
            || detailSampleDistance < 0.0F || !Float.isFinite(detailSampleMaximumError)
            || detailSampleMaximumError < 0.0F || spanMergeThreshold < 0
            || maximumTriangles <= 0 || maximumCellCount <= 0 || maximumPathPolygons <= 0
            || maximumStraightPathPoints <= 0) {
            throw new IllegalArgumentException("invalid ground navigation configuration");
        }
    }

    /** Returns the native production defaults. */
    public static GroundNavigationConfig defaults() {
        return new GroundNavigationConfig(
            0.3F, 0.2F, 45.0F, 2.0F, 0.5F, 0.5F, 12.0F, 1.3F, 8, 20, 6, 6.0F,
            1.0F, 1, 5_000_000L, 16_777_216L, 2_048L, 512L);
    }

    private static boolean finitePositive(float value) {
        return Float.isFinite(value) && value > 0.0F;
    }
}
