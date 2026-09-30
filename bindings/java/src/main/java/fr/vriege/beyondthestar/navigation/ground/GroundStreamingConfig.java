package fr.vriege.beyondthestar.navigation.ground;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/**
 * Native-owned Ground tiling, defensive budgets and progressive refinement policy.
 *
 * @param tileSize horizontal edge length of one native tile
 * @param tileBorder overlap around each tile used to preserve boundary connectivity
 * @param coarseCellScale cell-size multiplier used for the first progressive publication
 * @param maximumTiles maximum number of active tiles
 * @param maximumInputTriangles maximum triangles accepted in one authoritative snapshot
 * @param maximumTriangleReferences maximum triangle references after border duplication
 * @param asynchronousRefinement whether detailed tiles may replace coarse tiles in the background
 */
public record GroundStreamingConfig(
        float tileSize,
        float tileBorder,
        float coarseCellScale,
        long maximumTiles,
        long maximumInputTriangles,
        long maximumTriangleReferences,
        boolean asynchronousRefinement) {
    /** Validates the complete streaming policy. */
    public GroundStreamingConfig {
        if (!Float.isFinite(tileSize)
                || tileSize <= 0.0F
                || !Float.isFinite(tileBorder)
                || tileBorder < 0.0F
                || tileBorder > tileSize
                || !Float.isFinite(coarseCellScale)
                || coarseCellScale < 1.0F
                || maximumTiles <= 0
                || maximumInputTriangles <= 0
                || maximumTriangleReferences < maximumInputTriangles) {
            throw new IllegalArgumentException("invalid Ground streaming configuration");
        }
    }

    /**
     * Returns the production policy shared with the native kernel.
     *
     * @return production streaming policy
     */
    public static GroundStreamingConfig defaults() {
        return new GroundStreamingConfig(
                NavigationDefaults.Ground.Streaming.TILE_SIZE,
                NavigationDefaults.Ground.Streaming.TILE_BORDER,
                NavigationDefaults.Ground.Streaming.COARSE_CELL_SCALE,
                NavigationDefaults.Ground.Streaming.MAXIMUM_TILES,
                NavigationDefaults.Ground.Streaming.MAXIMUM_INPUT_TRIANGLES,
                NavigationDefaults.Ground.Streaming.MAXIMUM_TRIANGLE_REFERENCES,
                true);
    }
}
