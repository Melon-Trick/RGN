package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.navigation.coordination.ReservationExecution;
import fr.vriege.beyondthestar.navigation.movement.MovementController;

/** Group observation; a null controller requests an already stationary hold.
 * @param controller controller value
 * @param model model value
 * @param config config value
 * @param observed observed value
 * @param execution execution value
 */
public record DrivenReservationObservation(
        MovementController controller,
        MotionModel model,
        DrivenConfig config,
        DrivenState observed,
        ReservationExecution execution) {}
