package fr.vriege.beyondthestar.navigation.movement;

/** Fresh physical contact observed by the host; proximity and zero velocity do not prove support. */
public enum MovementSupport {
    /** The host did not provide a contact observation. */
    UNKNOWN(0),
    /** No physical support is currently present. */
    UNSUPPORTED(1),
    /** The simulation currently reports physical support. */
    SUPPORTED(2);

    private final int nativeValue;

    MovementSupport(int nativeValue) {
        this.nativeValue = nativeValue;
    }

    /** Returns the stable C contract value.
     * @return native support value
     */
    public int nativeValue() {
        return nativeValue;
    }
}
