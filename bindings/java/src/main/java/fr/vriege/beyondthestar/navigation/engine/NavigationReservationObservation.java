package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.navigation.movement.MovementState;
import java.util.Objects;

/** Host observation for coordinated reservation recovery.
 * @param agent agent owned by the recovering engine
 * @param observed actual physical state at the reservation table clock */
public record NavigationReservationObservation(NavigationEngineAgent agent, MovementState observed) {
    /** Rejects missing observations. */
    public NavigationReservationObservation {
        Objects.requireNonNull(agent);
        Objects.requireNonNull(observed);
    }
}
