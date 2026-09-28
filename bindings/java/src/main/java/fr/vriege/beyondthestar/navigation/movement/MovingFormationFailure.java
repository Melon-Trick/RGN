package fr.vriege.beyondthestar.navigation.movement;

/** Explicit native refusal reason, independent of the path status. */
public enum MovingFormationFailure {
    /** Successful physical schedule. */
    NONE,
    /** Invalid request. */
    INVALID_INPUT,
    /** Missing support or unsupported dynamics. */
    UNSUPPORTED_CAPABILITY,
    /** A retained terrain certificate rejected movement. */
    TERRAIN,
    /** The proposed transformation overlaps group members. */
    SEPARATION,
    /** Individual physical limits rejected movement. */
    DYNAMICS,
    /** Atomic publication conflicted or failed. */
    RESERVATION,
    /** Quota or execution control interrupted work. */
    INTERRUPTED
}
