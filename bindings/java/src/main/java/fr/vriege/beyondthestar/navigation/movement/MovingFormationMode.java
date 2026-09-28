package fr.vriege.beyondthestar.navigation.movement;

/** Native motion family; unsupported identities are never silently replaced. */
public enum MovingFormationMode {
    /** Keep the configured layout, refusing restrictions. */
    RIGID(0),
    /** Measure terrain and contract before a restriction, then expand. */
    ADAPTIVE(1);
    private final int value;

    MovingFormationMode(int value) {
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
    public static MovingFormationMode fromNative(int value) {
        for (var mode : values()) if (mode.value == value) return mode;
        throw new IllegalArgumentException("unknown moving formation mode");
    }
}
