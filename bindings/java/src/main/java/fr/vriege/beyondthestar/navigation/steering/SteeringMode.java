package fr.vriege.beyondthestar.navigation.steering;
/** Stable native intent identifiers. Each selects a native strategy; Java does not implement
 * the steering algorithms. Native registrations and C/Java identities are checked together. */
public enum SteeringMode {
    /** Request zero preferred velocity. */
    STOP(0),
    /** Approach the observed target at cruising speed. */
    SEEK(1),
    /** Approach and brake within the configured distance. */
    ARRIVE(2),
    /** Move away until the safe distance is reached. */
    FLEE(3),
    /** Approach a bounded prediction of the moving target. */
    PURSUE(4),
    /** Flee from a bounded prediction of the moving threat. */
    EVADE(5),
    /** Circle in the configured plane while correcting radial error. */
    ORBIT(6),
    /** Match target velocity up to the configured speed cap. */
    MATCH_VELOCITY(7);

    private final int nativeValue;

    SteeringMode(int nativeValue) {
        this.nativeValue = nativeValue;
    }
    /** Returns the stable C identifier independently of declaration order.
     * @return native intent identifier
     */
    public int nativeValue() {
        return nativeValue;
    }
}
