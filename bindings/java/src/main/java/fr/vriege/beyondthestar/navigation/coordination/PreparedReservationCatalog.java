package fr.vriege.beyondthestar.navigation.coordination;

import fr.vriege.beyondthestar.geometry.Vec3;
import java.util.List;

/** Complete physical alternatives for one unchanged body and observation.
 * @param routes complete forecasts
 * @param destination optional common goal; null requires exactly matching terminal positions
 * @param arrivalTolerance existing arrival tolerance around destination; does not waive geometry or separation */
public record PreparedReservationCatalog(List<PreparedReservation> routes, Vec3 destination, float arrivalTolerance) {
    /** Retains immutable routes and validates the explicit goal region. */
    public PreparedReservationCatalog {
        routes = List.copyOf(routes);
        if (routes.isEmpty()
                || !Float.isFinite(arrivalTolerance)
                || arrivalTolerance < 0
                || (destination == null && arrivalTolerance != 0))
            throw new IllegalArgumentException("invalid physical route catalog");
    }
    /** Requires exact terminal equality across alternatives.
     * @param routes complete physical forecasts */
    public PreparedReservationCatalog(List<PreparedReservation> routes) {
        this(routes, null, 0);
    }
}
