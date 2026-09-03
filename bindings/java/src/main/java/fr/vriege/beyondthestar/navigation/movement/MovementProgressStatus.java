package fr.vriege.beyondthestar.navigation.movement;

/** Native classification of observed progress along the assigned route. */
public enum MovementProgressStatus {
    /** Progress is being made, is not currently expected, or no stable baseline exists yet. */
    PROGRESSING(0),
    /** Progress has remained below the configured threshold for the configured timeout. */
    STALLED(1),
    /** Value introduced by a newer compatible native ABI. */
    UNKNOWN(Integer.MIN_VALUE);

    private final int nativeValue;

    MovementProgressStatus(int nativeValue) {
        this.nativeValue = nativeValue;
    }

    /**
     * Converts the stable C ABI value into its typed Java representation.
     *
     * @param value stable integer received from the native ABI
     * @return corresponding typed status
     */
    public static MovementProgressStatus fromNative(int value) {
        for (MovementProgressStatus status : values()) {
            if (status.nativeValue == value) {
                return status;
            }
        }
        return UNKNOWN;
    }
}
