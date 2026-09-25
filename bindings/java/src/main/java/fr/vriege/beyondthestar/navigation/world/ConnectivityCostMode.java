package fr.vriege.beyondthestar.navigation.world;

/** Cost semantics for authored directed portals. Geometry remains available for fine routing. */
public enum ConnectivityCostMode {
    /** Add centre-to-portal geometry to each portal traversal cost. */
    GEOMETRIC,
    /** Treat traversal cost as the entire edge objective, including any terrain/path costs. */
    EXPLICIT
}
