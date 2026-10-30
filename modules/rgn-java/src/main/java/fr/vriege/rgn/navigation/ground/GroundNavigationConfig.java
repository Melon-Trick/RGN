package fr.vriege.rgn.navigation.ground;

import fr.vriege.rgn.internal.configuration.NavigationDefaults;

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
 * @param maximumWalkableSlopeDegrees steepest surface angle considered walkable, in degrees; strictly below 90 degrees
 * @param agentHeight minimum free vertical space required by the represented agent
 * @param agentRadius horizontal clearance baked around obstacles
 * @param maximumClimb greatest traversable vertical step in world units
 * @param maximumJumpRise greatest upward discontinuity eligible for generated jump links
 * @param maximumJumpDistance maximum horizontal endpoint separation for generated jump links
 * @param maximumFallDistance greatest downward discontinuity eligible for generated fall links
 * @param maximumEdgeLength longest permitted polygon edge in world units; zero disables this limit
 * @param maximumEdgeError maximum contour simplification error; zero is allowed
 * @param minimumRegionSize minimum retained connected-region area
 * @param mergedRegionSize connected-region area eligible for merging
 * @param maximumVerticesPerPolygon upper bound on vertices in a navigation polygon
 * @param detailSampleDistance sampling interval used for the detail mesh
 * @param detailSampleMaximumError maximum permitted detail-mesh height error
 * @param spanMergeThreshold maximum neighboring-span height difference eligible for merging
 * @param maximumTriangles hard limit on input triangles accepted by one build
 * @param maximumCellCount hard limit on raster cells allocated by one build
 * @param maximumPathPolygons hard limit on polygons visited by one path query
 * @param maximumStraightPathPoints hard limit on points returned by one path query; at least two points
 * @param maximumGeneratedLinks hard budget for generated jump and fall links; zero disables generation
 * @param candidateLinkOversampling candidate-to-accepted traversal link ratio
 * @param maximumCandidateLinks absolute traversal candidate budget
 * @param maximumRejectedLinkDiagnostics rejected-link reservoir retained for diagnostics
 * @param maximumInspectionCells retained raster-span limit; zero disables capture
 * @param regionPartitioning region construction strategy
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
        long maximumGeneratedLinks,
        long candidateLinkOversampling,
        long maximumCandidateLinks,
        long maximumRejectedLinkDiagnostics,
        GroundRegionPartitioning regionPartitioning,
        long maximumInspectionCells) {
    // Representation invariant, not a default or hidden budget: one route must
    // have room for both its start and its goal, as required by native admission.
    private static final long MINIMUM_ROUTE_POINT_COUNT = 2;

    /** Compatibility constructor with inspection disabled.
     * @param cellSize horizontal raster-cell size in world units
     * @param cellHeight vertical raster-cell size in world units
     * @param maximumWalkableSlopeDegrees steepest surface angle considered walkable, in degrees; strictly below 90 degrees
     * @param agentHeight minimum free vertical space required by the represented agent
     * @param agentRadius horizontal clearance baked around obstacles
     * @param maximumClimb greatest traversable vertical step in world units
     * @param maximumJumpRise greatest upward discontinuity eligible for generated jump links
     * @param maximumJumpDistance maximum horizontal endpoint separation for generated jump links
     * @param maximumFallDistance greatest downward discontinuity eligible for generated fall links
     * @param maximumEdgeLength longest permitted polygon edge in world units; zero disables this limit
     * @param maximumEdgeError maximum contour simplification error; zero is allowed
     * @param minimumRegionSize minimum retained connected-region area
     * @param mergedRegionSize connected-region area eligible for merging
     * @param maximumVerticesPerPolygon upper bound on vertices in a navigation polygon
     * @param detailSampleDistance sampling interval used for the detail mesh
     * @param detailSampleMaximumError maximum permitted detail-mesh height error
     * @param spanMergeThreshold maximum neighboring-span height difference eligible for merging
     * @param maximumTriangles hard limit on input triangles accepted by one build
     * @param maximumCellCount hard limit on raster cells allocated by one build
     * @param maximumPathPolygons hard limit on polygons visited by one path query
     * @param maximumStraightPathPoints hard limit on points returned by one path query; at least two points
     * @param maximumGeneratedLinks hard budget for generated jump and fall links; zero disables generation
     * @param candidateLinkOversampling candidate-to-accepted traversal link ratio
     * @param maximumCandidateLinks absolute traversal candidate budget
     * @param maximumRejectedLinkDiagnostics rejected-link reservoir retained for diagnostics
     * @param regionPartitioning region construction strategy
     */
    public GroundNavigationConfig(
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
            long maximumGeneratedLinks,
            long candidateLinkOversampling,
            long maximumCandidateLinks,
            long maximumRejectedLinkDiagnostics,
            GroundRegionPartitioning regionPartitioning) {
        this(
                cellSize,
                cellHeight,
                maximumWalkableSlopeDegrees,
                agentHeight,
                agentRadius,
                maximumClimb,
                maximumJumpRise,
                maximumJumpDistance,
                maximumFallDistance,
                maximumEdgeLength,
                maximumEdgeError,
                minimumRegionSize,
                mergedRegionSize,
                maximumVerticesPerPolygon,
                detailSampleDistance,
                detailSampleMaximumError,
                spanMergeThreshold,
                maximumTriangles,
                maximumCellCount,
                maximumPathPolygons,
                maximumStraightPathPoints,
                maximumGeneratedLinks,
                candidateLinkOversampling,
                maximumCandidateLinks,
                maximumRejectedLinkDiagnostics,
                regionPartitioning,
                0);
    }

    /**
     * Compatibility constructor for the ABI 1.9 ground configuration surface.
     *
     * @param cellSize horizontal raster-cell size
     * @param cellHeight vertical raster-cell size
     * @param maximumWalkableSlopeDegrees steepest walkable surface angle; strictly below 90 degrees
     * @param agentHeight minimum free vertical space
     * @param agentRadius horizontal clearance baked around obstacles
     * @param maximumClimb greatest traversable vertical step
     * @param maximumJumpRise greatest generated-link upward rise
     * @param maximumJumpDistance greatest generated-link horizontal distance
     * @param maximumFallDistance greatest generated-link downward fall
     * @param maximumEdgeLength longest permitted polygon edge; zero disables this limit
     * @param maximumEdgeError maximum contour simplification error; zero is allowed
     * @param minimumRegionSize minimum retained connected-region area
     * @param mergedRegionSize connected-region merge threshold
     * @param maximumVerticesPerPolygon polygon vertex limit
     * @param detailSampleDistance detail-mesh sampling interval
     * @param detailSampleMaximumError detail-mesh height error
     * @param spanMergeThreshold neighboring-span merge threshold
     * @param maximumTriangles input triangle budget
     * @param maximumCellCount raster-cell allocation budget
     * @param maximumPathPolygons path-corridor polygon budget
     * @param maximumStraightPathPoints extracted path-point budget; at least two points
     * @param maximumGeneratedLinks generated traversal-link budget
     */
    public GroundNavigationConfig(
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
        this(
                cellSize,
                cellHeight,
                maximumWalkableSlopeDegrees,
                agentHeight,
                agentRadius,
                maximumClimb,
                maximumJumpRise,
                maximumJumpDistance,
                maximumFallDistance,
                maximumEdgeLength,
                maximumEdgeError,
                minimumRegionSize,
                mergedRegionSize,
                maximumVerticesPerPolygon,
                detailSampleDistance,
                detailSampleMaximumError,
                spanMergeThreshold,
                maximumTriangles,
                maximumCellCount,
                maximumPathPolygons,
                maximumStraightPathPoints,
                maximumGeneratedLinks,
                NavigationDefaults.Ground.Budget.CANDIDATE_OVERSAMPLING,
                NavigationDefaults.Ground.Budget.MAXIMUM_CANDIDATE_LINKS,
                NavigationDefaults.Ground.Diagnostics.MAXIMUM_REJECTED_LINKS,
                GroundRegionPartitioning.WATERSHED);
    }

    /** Checks Java scalar inputs; native use also validates derived values and mesh capacities. */
    public GroundNavigationConfig {
        if (maximumInspectionCells < 0) throw new IllegalArgumentException("negative inspection budget");
        if (regionPartitioning == null) {
            throw new NullPointerException("regionPartitioning");
        }
        if (!finitePositive(cellSize)
                || !finitePositive(cellHeight)
                || !Float.isFinite(maximumWalkableSlopeDegrees)
                || maximumWalkableSlopeDegrees < 0.0F
                || maximumWalkableSlopeDegrees >= 90.0F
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
                || !Float.isFinite(maximumEdgeLength)
                || maximumEdgeLength < 0.0F
                || !Float.isFinite(maximumEdgeError)
                || maximumEdgeError < 0.0F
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
                || maximumStraightPathPoints < MINIMUM_ROUTE_POINT_COUNT
                || maximumGeneratedLinks < 0
                || candidateLinkOversampling <= 0
                || maximumCandidateLinks <= 0
                || maximumRejectedLinkDiagnostics < 0) {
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
                NavigationDefaults.Ground.Raster.CELL_SIZE,
                NavigationDefaults.Ground.Raster.CELL_HEIGHT,
                NavigationDefaults.Ground.Raster.MAXIMUM_WALKABLE_SLOPE_DEGREES,
                NavigationDefaults.Ground.Agent.HEIGHT,
                NavigationDefaults.Ground.Agent.RADIUS,
                NavigationDefaults.Ground.Traversal.MAXIMUM_CLIMB,
                NavigationDefaults.Ground.Traversal.MAXIMUM_JUMP_RISE,
                NavigationDefaults.Ground.Traversal.MAXIMUM_JUMP_DISTANCE,
                NavigationDefaults.Ground.Traversal.MAXIMUM_FALL_DISTANCE,
                NavigationDefaults.Ground.Polygonization.MAXIMUM_EDGE_LENGTH,
                NavigationDefaults.Ground.Polygonization.MAXIMUM_EDGE_ERROR,
                NavigationDefaults.Ground.Polygonization.MINIMUM_REGION_SIZE,
                NavigationDefaults.Ground.Polygonization.MERGED_REGION_SIZE,
                NavigationDefaults.Ground.Polygonization.MAXIMUM_VERTICES_PER_POLYGON,
                NavigationDefaults.Ground.Detail.SAMPLE_DISTANCE,
                NavigationDefaults.Ground.Detail.SAMPLE_MAXIMUM_ERROR,
                NavigationDefaults.Ground.Raster.SPAN_MERGE_THRESHOLD,
                NavigationDefaults.Ground.Budget.MAXIMUM_TRIANGLES,
                NavigationDefaults.Ground.Budget.MAXIMUM_CELL_COUNT,
                NavigationDefaults.Ground.Budget.MAXIMUM_PATH_POLYGONS,
                NavigationDefaults.Ground.Budget.MAXIMUM_STRAIGHT_PATH_POINTS,
                NavigationDefaults.Ground.Budget.MAXIMUM_GENERATED_LINKS,
                NavigationDefaults.Ground.Budget.CANDIDATE_OVERSAMPLING,
                NavigationDefaults.Ground.Budget.MAXIMUM_CANDIDATE_LINKS,
                NavigationDefaults.Ground.Diagnostics.MAXIMUM_REJECTED_LINKS,
                GroundRegionPartitioning.WATERSHED);
    }

    /**
     * Returns this policy with a different region construction strategy.
     *
     * @param partitioning selected region construction strategy
     * @return copied policy with the selected strategy
     */
    public GroundNavigationConfig withRegionPartitioning(GroundRegionPartitioning partitioning) {
        return new GroundNavigationConfig(
                cellSize,
                cellHeight,
                maximumWalkableSlopeDegrees,
                agentHeight,
                agentRadius,
                maximumClimb,
                maximumJumpRise,
                maximumJumpDistance,
                maximumFallDistance,
                maximumEdgeLength,
                maximumEdgeError,
                minimumRegionSize,
                mergedRegionSize,
                maximumVerticesPerPolygon,
                detailSampleDistance,
                detailSampleMaximumError,
                spanMergeThreshold,
                maximumTriangles,
                maximumCellCount,
                maximumPathPolygons,
                maximumStraightPathPoints,
                maximumGeneratedLinks,
                candidateLinkOversampling,
                maximumCandidateLinks,
                maximumRejectedLinkDiagnostics,
                partitioning,
                maximumInspectionCells);
    }

    /**
     * Returns this policy with a different accepted traversal-link budget.
     *
     * <p>The candidate budget remains unchanged and therefore continues to bound generation memory.
     * This copy helper is useful for controlled diagnostics and capacity tuning without rebuilding
     * the complete record manually.</p>
     *
     * @param linkBudget accepted generated-link limit
     * @return copied policy with the requested generated-link budget
     */
    public GroundNavigationConfig withMaximumGeneratedLinks(long linkBudget) {
        return withTraversalBudgets(linkBudget, maximumCandidateLinks);
    }

    /**
     * Returns this policy with explicit accepted and candidate traversal-link budgets.
     *
     * @param linkBudget accepted generated-link limit
     * @param candidateBudget traversal candidates retained before navmesh attachment
     * @return copied policy with the requested traversal budgets
     */
    public GroundNavigationConfig withTraversalBudgets(long linkBudget, long candidateBudget) {
        return new GroundNavigationConfig(
                cellSize,
                cellHeight,
                maximumWalkableSlopeDegrees,
                agentHeight,
                agentRadius,
                maximumClimb,
                maximumJumpRise,
                maximumJumpDistance,
                maximumFallDistance,
                maximumEdgeLength,
                maximumEdgeError,
                minimumRegionSize,
                mergedRegionSize,
                maximumVerticesPerPolygon,
                detailSampleDistance,
                detailSampleMaximumError,
                spanMergeThreshold,
                maximumTriangles,
                maximumCellCount,
                maximumPathPolygons,
                maximumStraightPathPoints,
                linkBudget,
                candidateLinkOversampling,
                candidateBudget,
                maximumRejectedLinkDiagnostics,
                regionPartitioning,
                maximumInspectionCells);
    }

    private static boolean finitePositive(float value) {
        return Float.isFinite(value) && value > 0.0F;
    }
}
