package fr.vriege.beyondthestar.navigation.query.corridor;

/**
 * Metadata of one immutable query-selected topology snapshot, not a collision certificate.
 * @param domain navigation domain identity
 * @param source process-local provider build identity, not a persistent archive identifier
 * @param firstPathPoint first inclusive point in the capturing path
 * @param lastPathPoint last inclusive point in the capturing path
 * @param vertexCount number of snapshot vertices
 * @param triangleCount number of detail triangles
 * @param cellCount number of selected cells in query order
 * @param storageBytes native payload capacity excluding handles and allocator metadata
 * @param bakedAgentRadius agent radius already eroded into Ground geometry
 * @param bakedAgentHeight agent headroom already accounted for; zero means unknown
 * @param bakedVerticalResolution vertical raster resolution; zero denotes an exact surface
 */
public record NavigationCorridorInfo(
        long domain,
        long source,
        long firstPathPoint,
        long lastPathPoint,
        long vertexCount,
        long triangleCount,
        long cellCount,
        long storageBytes,
        float bakedAgentRadius,
        float bakedAgentHeight,
        float bakedVerticalResolution) {}
