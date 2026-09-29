package fr.vriege.beyondthestar.navigation.movement;

/** Native motion family; unsupported identities are never silently replaced. */
public enum MovingFormationExecution {
    /** Stop at incompatible guide frames, coalescing compatible straight motion. */
    REST_AT_KNOTS(0),
    /** Fit a shared continuous guide with physically certified retiming. */
    CONTINUOUS(1);
    private final int value;

    MovingFormationExecution(int value) {
        this.value = value;
    }
    /** Encodes this behavior for the native service.
     * @return stable C identity */
    public int nativeValue() {
        return value;
    }
    /** Decodes a supported native behavior.
     * @param value native identity
     * @return corresponding behavior */
    public static MovingFormationExecution fromNative(int value) {
        for (var mode : values()) if (mode.value == value) return mode;
        throw new IllegalArgumentException("unknown moving formation execution");
    }
}
