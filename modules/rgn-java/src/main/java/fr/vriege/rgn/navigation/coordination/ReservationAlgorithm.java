package fr.vriege.rgn.navigation.coordination;

/** Native admission strategies for complete physical trajectories. */
public enum ReservationAlgorithm {
    /** Bounded permutations of departure priorities. */
    PRIORITY,
    /** Configured conflict-based search over prepared routes; exact by default. */
    CBS
}
