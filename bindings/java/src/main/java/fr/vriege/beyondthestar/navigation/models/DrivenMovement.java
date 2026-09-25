package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.navigation.movement.MovementCommand;

/** Physical proposal; apply only an advanced or parked result.
 * @param status status value
 * @param next next value
 * @param movement movement value
 * @param modelSteps modelSteps value
 */
public record DrivenMovement(DrivenStatus status, DrivenState next, MovementCommand movement, long modelSteps) {}
