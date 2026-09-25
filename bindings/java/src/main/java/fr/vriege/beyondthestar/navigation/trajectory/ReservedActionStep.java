package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.navigation.coordination.ReservationConflict;
import java.util.Optional;

/** Native admission of an observed-to-proposed action tick; no body or clock is mutated.
 * @param reservation admission result
 * @param step executable proposal, absent on refusal */
public record ReservedActionStep(ReservationConflict reservation, Optional<ActionStep> step) {}
