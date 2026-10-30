package fr.vriege.rgn.navigation.coordination;

/** Native finite-catalog acquisition, independent from the subsequent CBS result.
 * Every base precedes optional routes. A point-limited catalog supplies only its
 * retained routes; the CBS objective guarantee does not include omitted alternatives.
 * No allocation, source, deadline or cancellation failure is made optional.
 * @param preparedAgents members whose mandatory base was admitted
 * @param suppliedPoints logical knots supplied, including unselected alternatives
 * @param pointLimited optional acquisition stopped at the common logical-point grant */
public record ReservationCatalogPreparation(long preparedAgents, long suppliedPoints, boolean pointLimited) {
    /** Counts describe observed preparation, including a refused transaction. */
    public ReservationCatalogPreparation {
        if (preparedAgents < 0 || suppliedPoints < 0)
            throw new IllegalArgumentException("negative catalog preparation count");
    }
}
