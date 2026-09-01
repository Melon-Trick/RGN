package fr.vriege.beyondthestar.navigation.query;

/**
 * Aggregate geometry and search diagnostics for a completed path.
 *
 * @param pointCount number of discrete path samples
 * @param cost optimized search cost, which may differ from geometric length
 * @param length geometric polyline length in world units
 * @param minimumClearance smallest reported clearance over the path
 * @param expandedNodes number of search states expanded while solving
 * @param lineOfSightChecks number of visibility checks used by any-angle search/smoothing
 */
public record PathInfo(
        long pointCount,
        float cost,
        float length,
        float minimumClearance,
        long expandedNodes,
        long lineOfSightChecks) {}
