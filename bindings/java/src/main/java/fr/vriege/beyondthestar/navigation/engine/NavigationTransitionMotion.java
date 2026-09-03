package fr.vriege.beyondthestar.navigation.engine;

/** Motion envelope applied while an agent traverses an explicit region connection. */
public enum NavigationTransitionMotion {
    /** The host owns traversal without a prescribed trajectory. */
    UNCONSTRAINED,
    /** The connection must satisfy a ballistic entry direction, speed and duration. */
    BALLISTIC,
    /** The connection follows an explicit sequence of guide points. */
    GUIDED
}
