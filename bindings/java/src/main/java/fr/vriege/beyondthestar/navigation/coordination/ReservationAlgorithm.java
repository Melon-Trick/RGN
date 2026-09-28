package fr.vriege.beyondthestar.navigation.coordination;

/** Native admission strategies for complete physical trajectories. */
public enum ReservationAlgorithm {
    /** Bounded permutations of departure priorities. */
    PRIORITY,
    /** Conflict-based search minimizing total departure delay on prepared routes. */
    CBS
}
