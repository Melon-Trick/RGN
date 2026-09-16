package fr.vriege.beyondthestar.navigation.trajectory;

/** Whether a native plan contains a certified curve, or why it retained its discrete route. */
public enum MotionPlanStatus {
    /** No valid plan. */
    INVALID,
    /** Continuous curve certified against the selected Ground corridor. */
    CERTIFIED_GROUND,
    /** The active segment has no complete corridor or matching provider collision snapshot. */
    MISSING_CORRIDOR,
    /** Off-mesh actions must be split before smoothing. */
    REQUIRES_ACTION_SPLIT,
    /** The agent dimensions exceed, or cannot be checked against, the baked dimensions. */
    INCOMPATIBLE_BODY,
    /** The detailed surface cannot support a certificate within the configured budget. */
    INVALID_CORRIDOR,
    /** Curve fitting failed; the discrete route is unchanged. */
    FITTING_FAILED,
    /** Ordered provider segments and actions; inspect each segment's certification separately. */
    COMPOSITE,
    /** Continuous curve certified against a retained provider snapshot; inspect its domain/revision. */
    CERTIFIED_PROVIDER,
    /** Prepared storage was rejected by the retained-payload budget; never executable. */
    BUDGET_EXCEEDED,
    /** A newer native runtime returned a status this binding does not interpret. Never certifies a curve. */
    UNKNOWN,
    /** Requested discrete following with retained support checks. */
    DISCRETE;

    /**
     * Decodes the explicit ABI values without relying on Java enum order.
     *
     * @param value native motion-plan status
     * @return the known status, or {@link #UNKNOWN} for an unrecognized value
     */
    public static MotionPlanStatus fromNative(int value) {
        return switch (value) {
            case 0 -> INVALID;
            case 1 -> CERTIFIED_GROUND;
            case 2 -> MISSING_CORRIDOR;
            case 3 -> REQUIRES_ACTION_SPLIT;
            case 4 -> INCOMPATIBLE_BODY;
            case 5 -> INVALID_CORRIDOR;
            case 6 -> FITTING_FAILED;
            case 7 -> COMPOSITE;
            case 8 -> CERTIFIED_PROVIDER;
            case 9 -> BUDGET_EXCEEDED;
            case 10 -> DISCRETE;
            default -> UNKNOWN;
        };
    }
}
