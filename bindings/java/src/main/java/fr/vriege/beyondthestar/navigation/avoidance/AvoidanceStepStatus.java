package fr.vriege.beyondthestar.navigation.avoidance;

/** Atomic native avoidance admission outcome. */
public enum AvoidanceStepStatus {
    /** Every participant was advanced. */
    SUCCESS(0),
    /** Invalid state or configuration. */
    INVALID_INPUT(1),
    /** Locomotion cannot be certified by this service. */
    UNSUPPORTED_CAPABILITY(2),
    /** No certified solution was found within the projection budget. */
    BUDGET_EXHAUSTED(3),
    /** Support or world sweep rejected a candidate. */
    TERRAIN_REJECTED(4),
    /** A pairwise swept body certificate failed. */
    COLLISION_REJECTED(5);
    private final int value;

    AvoidanceStepStatus(int value) {
        this.value = value;
    }
    /** Decodes a native outcome.
     * @param value identity
     * @return outcome */
    public static AvoidanceStepStatus fromNative(int value) {
        for (var status : values()) if (status.value == value) return status;
        throw new IllegalArgumentException("unknown avoidance status");
    }
}
