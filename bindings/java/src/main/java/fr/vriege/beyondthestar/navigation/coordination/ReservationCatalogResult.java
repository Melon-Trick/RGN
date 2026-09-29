package fr.vriege.beyondthestar.navigation.coordination;

import java.util.List;
import java.util.Objects;

/** Finite-catalog selection and complete physical forecasts. A preview never publishes.
 * @param recovery scheduling/admission result
 * @param selectedRoutes zero-based per-agent route indices; empty on refusal
 * @param metrics measured CBS work
 * @param fineQueries native route queries, zero for host-prepared inputs
 * @param preparedRoutes physical alternatives retained, zero for host-prepared inputs
 * @param peakRetainedPreparationBytes largest measured admitted preparation size */
public record ReservationCatalogResult(
        ReservationRecovery recovery,
        List<Long> selectedRoutes,
        ReservationCbsMetrics metrics,
        long fineQueries,
        long preparedRoutes,
        long peakRetainedPreparationBytes) {
    /** Retains immutable selection metadata. */
    public ReservationCatalogResult {
        Objects.requireNonNull(recovery);
        Objects.requireNonNull(metrics);
        selectedRoutes = List.copyOf(selectedRoutes);
    }
}
