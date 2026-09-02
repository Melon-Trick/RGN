package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.internal.NavigationDefaults;

/**
 * Additional cost applied to every accepted traversal step.
 *
 * @param fixedTraversalCost nonnegative cost added to each accepted step
 */
public record TraversalPolicy(float fixedTraversalCost) {
    /** Validates the finite, nonnegative traversal cost. */
    public TraversalPolicy {
        if (!Float.isFinite(fixedTraversalCost) || fixedTraversalCost < 0.0F) {
            throw new IllegalArgumentException("fixed traversal cost must be finite and nonnegative");
        }
    }

    /**
     * Creates the balanced traversal policy.
     *
     * @return the generated balanced traversal policy
     */
    public static TraversalPolicy defaults() {
        return new TraversalPolicy(NavigationDefaults.Pathfinding.Traversal.FIXED_TRAVERSAL_COST);
    }
}
