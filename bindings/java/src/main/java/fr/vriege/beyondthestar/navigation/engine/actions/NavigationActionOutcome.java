package fr.vriege.beyondthestar.navigation.engine.actions;

/** Physical execution result; timeout, cancellation and landing validation remain native-owned. */
public enum NavigationActionOutcome {
    /** The host observed completion; native admission still checks the next movement observation. */
    SUCCEEDED(0),
    /** The host could not execute the action. */
    FAILED(1);
    private final int nativeValue;

    NavigationActionOutcome(int nativeValue) {
        this.nativeValue = nativeValue;
    }
    /** Returns the ABI encoding of this outcome.
     * @return native result encoding
     */
    public int nativeValue() {
        return nativeValue;
    }
}
