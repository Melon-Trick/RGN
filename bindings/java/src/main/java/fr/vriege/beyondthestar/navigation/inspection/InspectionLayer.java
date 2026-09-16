package fr.vriege.beyondthestar.navigation.inspection;

/** Semantic inspection layer; a domain reports support and availability separately. */
public enum InspectionLayer {
    /** Occupied volume voxels or retained Ground raster spans. */
    OCCUPIED_CELLS(1),
    /** Native traversable surface triangles. */
    SURFACE(2),
    /** Native region partition, with source-scoped region identifiers. */
    REGIONS(4),
    /** Bounds of native tiles, volumes or surface graphs. */
    PARTITIONS(8),
    /** Authored or generated traversal connections. */
    LINKS(16);
    private final int mask;

    InspectionLayer(int mask) {
        this.mask = mask;
    }
    /** Encodes this layer for the native ABI.
     * @return the stable native layer bit
     */
    public int mask() {
        return mask;
    }
}
