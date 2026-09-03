package fr.vriege.beyondthestar.platform.minecraft.replay;

/** Machine-readable outcome of one offline navigation replay. */
public record NavigationReplayResult(
        boolean succeeded,
        String status,
        String message,
        int triangleCount,
        long polygonCount,
        long generatedLinkCount,
        long pathPointCount,
        long executableSegmentCount,
        boolean cacheHit,
        double buildMilliseconds,
        double queryMilliseconds) {}
