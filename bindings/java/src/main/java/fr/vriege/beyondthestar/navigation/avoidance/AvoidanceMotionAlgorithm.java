package fr.vriege.beyondthestar.navigation.avoidance;

/** Native collision-plane family for observed physical motion. */
public enum AvoidanceMotionAlgorithm {
    /** Historical ORCA planes intersected with physical limits; infeasible ticks are refused. */
    ORCA(0),
    /** Conservative radial reciprocal constraints with a braking continuation certificate. */
    RECIPROCAL_BRAKING(1);
    private final int value;

    AvoidanceMotionAlgorithm(int value) {
        this.value = value;
    }
    /** Returns the C identity.
     * @return stable native identity */
    public int nativeValue() {
        return value;
    }
    /** Decodes a supported family.
     * @param value native identity
     * @return matching family */
    public static AvoidanceMotionAlgorithm fromNative(int value) {
        for (var item : values()) if (item.value == value) return item;
        throw new IllegalArgumentException("unknown physical avoidance algorithm");
    }
}
