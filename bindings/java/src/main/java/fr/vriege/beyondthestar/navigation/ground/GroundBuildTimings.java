package fr.vriege.beyondthestar.navigation.ground;

/**
 * Native Ground build stage timings in nanoseconds.
 *
 * @param geometry geometry collection and conversion
 * @param rasterization triangle classification and heightfield rasterization
 * @param regions filtering, compact-heightfield construction and region partitioning
 * @param contours contour extraction and simplification
 * @param polygonMesh polygon mesh construction
 * @param detailMesh detail mesh construction
 * @param links traversal-link generation, projection and deduplication
 * @param navigationData Detour data creation, mesh publication and query initialization
 * @param total complete native provider build
 */
public record GroundBuildTimings(
        long geometry,
        long rasterization,
        long regions,
        long contours,
        long polygonMesh,
        long detailMesh,
        long links,
        long navigationData,
        long total) {
    /** Rejects negative native durations. */
    public GroundBuildTimings {
        if (geometry < 0
                || rasterization < 0
                || regions < 0
                || contours < 0
                || polygonMesh < 0
                || detailMesh < 0
                || links < 0
                || navigationData < 0
                || total < 0) {
            throw new IllegalArgumentException("ground build timings must be nonnegative");
        }
    }
}
