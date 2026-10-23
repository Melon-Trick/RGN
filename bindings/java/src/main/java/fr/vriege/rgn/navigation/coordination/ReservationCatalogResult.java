package fr.vriege.rgn.navigation.coordination;

import java.util.List;
import java.util.Objects;

/** Finite-catalog selection and complete physical forecasts. A preview never publishes.
 * @param recovery scheduling/admission result
 * @param selectedRoutes zero-based per-agent route indices; empty on refusal
 * @param metrics measured CBS work
 * @param fineQueries native route queries, zero for host-prepared inputs
 * @param preparedRoutes physical alternatives retained, zero for host-prepared inputs
 * @param peakRetainedPreparationBytes largest measured admitted preparation size
 * @param preparation native acquisition receipt; zeros for host-prepared input */
public record ReservationCatalogResult(
        ReservationRecovery recovery,
        List<Long> selectedRoutes,
        ReservationCbsMetrics metrics,
        long fineQueries,
        long preparedRoutes,
        long peakRetainedPreparationBytes,
        ReservationCatalogPreparation preparation) {
    /** Compatible constructor for callers without native acquisition metadata.
     * @param recovery scheduling/admission result
     * @param selectedRoutes zero-based packed route indices per member
     * @param metrics measured CBS work
     * @param fineQueries native route queries
     * @param preparedRoutes retained physical alternatives
     * @param peakRetainedPreparationBytes peak admitted preparation storage */
    public ReservationCatalogResult(
            ReservationRecovery recovery,
            List<Long> selectedRoutes,
            ReservationCbsMetrics metrics,
            long fineQueries,
            long preparedRoutes,
            long peakRetainedPreparationBytes) {
        this(
                recovery,
                selectedRoutes,
                metrics,
                fineQueries,
                preparedRoutes,
                peakRetainedPreparationBytes,
                new ReservationCatalogPreparation(0, 0, false));
    }
    /** Retains immutable selection metadata. */
    public ReservationCatalogResult {
        Objects.requireNonNull(recovery);
        Objects.requireNonNull(metrics);
        Objects.requireNonNull(preparation);
        selectedRoutes = List.copyOf(selectedRoutes);
    }
}
