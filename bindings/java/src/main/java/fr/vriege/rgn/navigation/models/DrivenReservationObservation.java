package fr.vriege.rgn.navigation.models;

import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.movement.MovementController;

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
