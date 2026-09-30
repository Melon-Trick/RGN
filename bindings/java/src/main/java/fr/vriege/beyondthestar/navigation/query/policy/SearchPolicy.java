package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import java.util.Objects;

/**
 * Heuristic and voxel-connectivity policy independent of a query's work budget.
 *
 * @param heuristic distance estimate used by graph search
 * @param heuristicWeight nonnegative multiplier applied to the estimate
 * @param connectivity voxel neighborhood size: 6, 18 or 26
 */
public record SearchPolicy(PathHeuristic heuristic, float heuristicWeight, int connectivity) {
    /** Validates the heuristic, weight and supported voxel connectivity. */
    public SearchPolicy {
        Objects.requireNonNull(heuristic, "heuristic");
        if (!Float.isFinite(heuristicWeight)
                || heuristicWeight < 0.0F
                || (connectivity != 6 && connectivity != 18 && connectivity != 26)) {
            throw new IllegalArgumentException("invalid path search policy");
        }
    }

    /**
     * Creates the balanced search policy.
     *
     * @return the generated balanced search policy
     */
    public static SearchPolicy defaults() {
        return new SearchPolicy(
                PathHeuristic.values()[NavigationDefaults.Pathfinding.Search.HEURISTIC - 1],
                NavigationDefaults.Pathfinding.Search.HEURISTIC_WEIGHT,
                NavigationDefaults.Pathfinding.Search.CONNECTIVITY);
    }
}
