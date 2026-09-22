package fr.vriege.beyondthestar.navigation.coordination;

/** Result of a read-only check or atomic replacement; non-conflicts have zero identity/time.
 * @param status admission status
 * @param otherAgent conflicting owner, or zero
 * @param seconds first continuous contact, or zero */
public record ReservationConflict(ReservationStatus status, long otherAgent, double seconds) {}
