package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.navigation.query.PathPoint;
import java.util.List;
import java.util.Objects;

/** Owned point result returned by a host provider. Geometry is validated by the native writer.
 * @param status outcome
 * @param points owned samples (at most one million)
 * @param cost nonnegative route cost
 * @param expandedNodes expanded states
 * @param lineOfSightChecks visibility work
 * @param minimumClearance minimum world-space clearance
 */
public record ProviderResult(
        ProviderStatus status,
        List<PathPoint> points,
        float cost,
        long expandedNodes,
        long lineOfSightChecks,
        float minimumClearance) {
    /** Copies the samples and validates counters before entering native code. */
    public ProviderResult {
        Objects.requireNonNull(status);
        points = List.copyOf(points);
        if (points.size() > 1_000_000
                || expandedNodes < 0
                || lineOfSightChecks < 0
                || !Float.isFinite(cost)
                || cost < 0
                || !Float.isFinite(minimumClearance)
                || minimumClearance < 0) throw new IllegalArgumentException("invalid provider result");
        if (status != ProviderStatus.SUCCESS && status != ProviderStatus.PARTIAL && !points.isEmpty())
            throw new IllegalArgumentException("failed result must not contain points");
    }
}
