package fr.vriege.beyondthestar.navigation.engine.actions;

/** Registry selected by an external action policy; IDs belong to separate namespaces. */
public enum NavigationActionTarget {
    /** Fallback for a semantic action identifier. */
    ACTION(0),
    /** Generated provider-local links in a navigation domain. */
    DOMAIN(1),
    /** One registered inter-provider transition, overriding its action fallback. */
    TRANSITION(2);

    private final int nativeValue;

    NavigationActionTarget(int nativeValue) {
        this.nativeValue = nativeValue;
    }
    /** Returns the ABI encoding of this registry namespace.
     * @return native registry selector
     */
    public int nativeValue() {
        return nativeValue;
    }
}
