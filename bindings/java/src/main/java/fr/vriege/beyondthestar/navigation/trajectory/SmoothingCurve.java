package fr.vriege.beyondthestar.navigation.trajectory;

/** Built-in smoothing pipeline stage. */
public enum SmoothingCurve {
    /** Straight segments. */
    POLYLINE,
    /** Shared, bounded uniform Hermite derivatives. */
    CUBIC_HERMITE,
    /** Nonuniform Catmull-Rom, parameter intervals proportional to the square root of chord length. */
    CENTRIPETAL_CATMULL_ROM,
    /** Natural cubic interpolation, tridiagonal C2 solve before collision repairs. */
    NATURAL_CUBIC_SPLINE
}
