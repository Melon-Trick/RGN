package fr.vriege.beyondthestar.platform.minecraft.contract.diagnostics;

/** Immutable native streaming telemetry attached to one Minecraft navigation attempt. */
public record NavigationStreamingSnapshot(
        long revision,
        long inputTriangleCount,
        long activeTileCount,
        long unchangedTileCount,
        long rebuiltTileCount,
        long removedTileCount,
        long pendingRefinementCount,
        long partitionNanoseconds,
        long coarseBuildNanoseconds,
        long publicationNanoseconds,
        long totalNanoseconds) {
    public NavigationStreamingSnapshot {
        if (revision < 0L
                || inputTriangleCount < 0L
                || activeTileCount < 0L
                || unchangedTileCount < 0L
                || rebuiltTileCount < 0L
                || removedTileCount < 0L
                || pendingRefinementCount < 0L
                || partitionNanoseconds < 0L
                || coarseBuildNanoseconds < 0L
                || publicationNanoseconds < 0L
                || totalNanoseconds < 0L) {
            throw new IllegalArgumentException("navigation streaming telemetry must be non-negative");
        }
    }
}
