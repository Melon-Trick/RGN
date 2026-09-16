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
 * @param geometry interpretation of the cells and their triangles
 * @param revision source generation captured by the query; zero for an immutable build
 * @param referenceFrame coordinate-frame identity, zero for provider coordinates
 * @param frameRevision coordinate-frame generation captured by the query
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
        float bakedVerticalResolution,
        CorridorGeometry geometry,
        long revision,
        long referenceFrame,
        long frameRevision) {
    /**
     * Constructs legacy surface metadata.
     * @param domain navigation domain
     * @param source source identity
     * @param firstPathPoint first path point
     * @param lastPathPoint last path point
     * @param vertexCount number of vertices
     * @param triangleCount number of triangles
     * @param cellCount number of cells
     * @param storageBytes native storage
     * @param bakedAgentRadius baked radius
     * @param bakedAgentHeight baked height
     * @param bakedVerticalResolution raster resolution
     */
    public NavigationCorridorInfo(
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
            float bakedVerticalResolution) {
        this(
                domain,
                source,
                firstPathPoint,
                lastPathPoint,
                vertexCount,
                triangleCount,
                cellCount,
                storageBytes,
                bakedAgentRadius,
                bakedAgentHeight,
                bakedVerticalResolution,
                CorridorGeometry.SURFACE,
                0,
                0,
                0);
    }
}
