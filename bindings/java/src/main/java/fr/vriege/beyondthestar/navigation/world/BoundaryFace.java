package fr.vriege.beyondthestar.navigation.world;

/** Native boundary classification bits. */
public enum BoundaryFace {
    /** Minimum x face. */
    MINIMUM_X(1),
    /** Maximum x face. */
    MAXIMUM_X(2),
    /** Minimum y face. */
    MINIMUM_Y(4),
    /** Maximum y face. */
    MAXIMUM_Y(8),
    /** Minimum z face. */
    MINIMUM_Z(16),
    /** Maximum z face. */
    MAXIMUM_Z(32);
    private final int bit;

    BoundaryFace(int bit) {
        this.bit = bit;
    }
    /** Returns native mask bit.
     * @return native mask bit */
    public int bit() {
        return bit;
    }
}
