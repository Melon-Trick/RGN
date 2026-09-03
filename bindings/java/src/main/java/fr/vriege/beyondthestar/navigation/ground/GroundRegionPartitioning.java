package fr.vriege.beyondthestar.navigation.ground;

/** Region construction strategy used while building a ground navigation mesh. */
public enum GroundRegionPartitioning {
    /** Highest-quality watershed regions; requires a distance field. */
    WATERSHED(0),
    /** Fast non-overlapping regions for regular voxel and tiled worlds. */
    MONOTONE(1),
    /** Non-overlapping height layers for vertically stacked surfaces. */
    LAYERS(2);

    private final int nativeValue;

    GroundRegionPartitioning(int nativeValue) {
        this.nativeValue = nativeValue;
    }

    /**
     * Returns the stable native ABI value.
     *
     * @return native region-partitioning identifier
     */
    public int nativeValue() {
        return nativeValue;
    }
}
