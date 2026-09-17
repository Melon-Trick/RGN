package fr.vriege.beyondthestar.navigation;

/** Conventional action identifiers; hosts supply execution and may use their own names. */
public final class NavigationActions {
    /**
     * Default label used by the native ballistic-link generator. This identifier does not
     * register an executor, grant an agent capability or define the host's jump physics.
     */
    public static final long JUMP = identifier("beyond-the-stars.jump");
    /** Default label for generated guided links; physical execution remains host-defined. */
    public static final long GUIDED = identifier("beyond-the-stars.guided");
    /** Opt-in capability for selected Ground jump/drop links; requires host physical execution. */
    public static final long GROUND_LINK = identifier("beyond-the-stars.ground-link");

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
