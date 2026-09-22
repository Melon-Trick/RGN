package fr.vriege.beyondthestar.navigation.coordination;

import java.util.List;
import java.util.Objects;

/** Independent native result; no routes on refusal.
 * @param info diagnostics @param routes input-order schedules */
public record MapfResult(MapfInfo info, List<MapfRoute> routes) {
    public MapfResult {
        Objects.requireNonNull(info);
        routes = List.copyOf(routes);
    }
}
