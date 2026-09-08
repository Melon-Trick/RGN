package fr.vriege.beyondthestar.platform.minecraft.replay;

/**
 * Machine-readable outcome of one offline navigation replay. Build time includes refinement;
 * query time sums only streaming agent.navigate calls (including failed attempts). Snapshot time
 * measures route/plan copies; diagnostic time includes debug capture and the monolithic comparison.
 * Agent setup and teardown are excluded from these phase timings.
 */
public record NavigationReplayResult(
        boolean succeeded,
        String status,
        String message,
        int triangleCount,
        long polygonCount,
        long generatedLinkCount,
        long pathPointCount,
        long motionSegmentCount,
        boolean cacheHit,
        double buildMilliseconds,
        double queryMilliseconds,
        double snapshotMilliseconds,
        double diagnosticMilliseconds,
        int queryAttempts) {}
