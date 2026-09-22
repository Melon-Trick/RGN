package fr.vriege.beyondthestar.navigation.trajectory;

/** Built-in smoothing pipeline stage. */
public enum SmoothingOptimizer {
    /** Keep source knots. */
    NONE,
    /** Bounded directional search for length, bending and clearance. */
    COORDINATE_SEARCH,
    /** Finite-difference gradient with projection and backtracking. */
    GRADIENT_DESCENT
}
