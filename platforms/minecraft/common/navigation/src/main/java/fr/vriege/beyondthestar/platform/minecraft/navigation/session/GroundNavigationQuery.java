package fr.vriege.beyondthestar.platform.minecraft.navigation.session;

import java.util.concurrent.CancellationException;
import java.util.function.Function;
import java.util.function.Supplier;

/** The client and offline replay share one bounded retry after pending Ground refinement. */
public final class GroundNavigationQuery {
    private GroundNavigationQuery() {}

    /**
     * Queries the initial publication and, on failure with refinement pending, synchronizes once
     * before a final query. Failed query callbacks must release their native resources. Refinement
     * failures and cancellation propagate to the caller; they are never retried.
     */
    public static <T> Outcome<T> run(
            GroundNavigationSession.PreparedGroundRegion initial,
            Supplier<GroundNavigationSession.PreparedGroundRegion> refine,
            Function<GroundNavigationSession.PreparedGroundRegion, T> query) {
        var prepared = initial;
        for (int attempt = 0; ; ++attempt) {
            if (Thread.currentThread().isInterrupted()) {
                throw new CancellationException("navigation request interrupted before native planning");
            }
            try {
                return new Outcome<>(prepared, query.apply(prepared), null, attempt + 1);
            } catch (CancellationException failure) {
                throw failure;
            } catch (RuntimeException failure) {
                if (attempt != 0
                        || prepared.streaming().pendingRefinementCount() == 0L
                        || Thread.currentThread().isInterrupted()) {
                    return new Outcome<>(prepared, null, failure, attempt + 1);
                }
            }
            prepared = refine.get();
        }
    }

    /** The publication used by the final attempt, preserving the original query failure. */
    public record Outcome<T>(
            GroundNavigationSession.PreparedGroundRegion prepared, T value, RuntimeException failure, int attempts) {}
}
