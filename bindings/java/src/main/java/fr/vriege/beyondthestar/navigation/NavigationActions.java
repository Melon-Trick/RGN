package fr.vriege.beyondthestar.navigation;

/** Stable identifiers for built-in traversal actions and application-defined action names. */
public final class NavigationActions {
    /** Built-in ballistic or kinematic jump action. */
    public static final long JUMP = identifier("beyond-the-stars.jump");
    /** Built-in explicitly guided traversal action. */
    public static final long GUIDED = identifier("beyond-the-stars.guided");

    private NavigationActions() {}

    /**
     * Produces the same deterministic identifier as the native action registry.
     *
     * @param stableName non-empty, case-sensitive UTF-8 name
     * @return nonzero stable action identifier
     */
    public static long identifier(String stableName) {
        return NavigationDomains.identifier(stableName);
    }
}
