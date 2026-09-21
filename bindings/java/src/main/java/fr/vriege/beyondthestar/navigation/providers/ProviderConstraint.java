package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.navigation.query.PathData;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConstraint;

/** Thread-safe optional provider service. */
@FunctionalInterface
public interface ProviderConstraint {
    /** Returns an immutable oracle matching this complete path; null explicitly declines certification.
     * @param path owned callback input
     * @return service result */
    TrajectoryConstraint capture(PathData path);
}
