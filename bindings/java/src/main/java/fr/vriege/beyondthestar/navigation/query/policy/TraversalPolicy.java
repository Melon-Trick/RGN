package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/** Cost policy applied to native traversals, subject to provider capabilities.
 * @param fixedTraversalCost nonnegative cost per step
 * @param slopeWeight nonnegative cost per vertical world unit
 * @param actionWeight nonnegative cost per explicit action
 */
public record TraversalPolicy(float fixedTraversalCost, float slopeWeight, float actionWeight) {
    /** Compatibility constructor with no slope/action preference.
     * @param fixedTraversalCost nonnegative cost per step */
    public TraversalPolicy(float fixedTraversalCost) {
        this(fixedTraversalCost, 0, 0);
    }
    /** Validates finite nonnegative costs. */
    public TraversalPolicy {
        if (!Float.isFinite(fixedTraversalCost)
                || fixedTraversalCost < 0
                || !Float.isFinite(slopeWeight)
                || slopeWeight < 0
                || !Float.isFinite(actionWeight)
                || actionWeight < 0)
            throw new IllegalArgumentException("traversal costs must be finite and nonnegative");
    }
    /** Returns balanced native defaults.
     * @return traversal defaults */
    public static TraversalPolicy defaults() {
        return new TraversalPolicy(NavigationDefaults.Pathfinding.Traversal.FIXED_TRAVERSAL_COST);
    }
}
