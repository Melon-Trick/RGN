package fr.vriege.beyondthestar.navigation.coordination;

/** Measured native search work, including refused searches.
 * @param highLevelAdmissions admitted high-level states
 * @param expansions bounded comparisons and low-level work
 * @param conflictWitnesses conflicts witnessed, including repeated witnesses
 * @param peakAdmittedBytes maximum admitted CBS bytes
 * @param totalArrivalSeconds sum of relative physical arrival times; zero after refusal */
public record ReservationCbsMetrics(
        long highLevelAdmissions,
        long expansions,
        long conflictWitnesses,
        long peakAdmittedBytes,
        double totalArrivalSeconds) {}
