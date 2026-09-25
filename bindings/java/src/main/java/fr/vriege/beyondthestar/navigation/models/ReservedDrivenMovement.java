package fr.vriege.beyondthestar.navigation.models;

import fr.vriege.beyondthestar.navigation.coordination.ReservationConflict;

/** Physical proposal certified against its reserved tube; apply only after successful admission.
 * @param driven driven value
 * @param reservation reservation value
 * @param waiting waiting value
 */
public record ReservedDrivenMovement(DrivenMovement driven, ReservationConflict reservation, boolean waiting) {}
