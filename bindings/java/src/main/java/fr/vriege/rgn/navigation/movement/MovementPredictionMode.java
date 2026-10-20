package fr.vriege.rgn.navigation.movement;

/** Native ordinary-controller continuation; neither mode predicts host avoidance or actions. */
public enum MovementPredictionMode {
    /** Candidate followed by reactive tracking, with isolated-rollout prefix reuse. */
    TRACKING(0),
    /** Candidate followed by a finite braking prefix; recovery candidates are checked too.
     * Full-state driven models refuse this policy. */
    BRAKING_PREFIX(1);

    private final int value;

    MovementPredictionMode(int value) {
        this.value = value;
    }
    /** Returns its stable C identity.
     * @return native identity */
    public int nativeValue() {
        return value;
    }
    /** Decodes a supported policy, refusing unknown identities.
     * @param value native identity
     * @return supported mode */
    public static MovementPredictionMode fromNative(int value) {
        for (var mode : values()) if (mode.value == value) return mode;
        throw new IllegalArgumentException("unknown movement prediction mode");
    }
}
