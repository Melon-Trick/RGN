package fr.vriege.beyondthestar.navigation.query.policy;

import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;

/**
 * Coarse-to-fine hierarchy guidance and its independent work budget.
 *
 * @param enabled whether hierarchical planning may precede fine search
 * @param minimumDistanceVoxels minimum query distance that activates the hierarchy
 * @param maximumExpandedNodes independent hierarchy-search work budget
 */
public record HierarchyPolicy(boolean enabled, long minimumDistanceVoxels, long maximumExpandedNodes) {
    /** Validates limits that become mandatory when hierarchy search is enabled. */
    public HierarchyPolicy {
        if (enabled && (minimumDistanceVoxels <= 0L || maximumExpandedNodes <= 0L)) {
            throw new IllegalArgumentException("enabled hierarchy limits must be positive");
        }
    }

    /**
     * Creates the balanced hierarchy policy.
     *
     * @return the generated balanced hierarchy policy
     */
    public static HierarchyPolicy defaults() {
        return new HierarchyPolicy(
                NavigationDefaults.Pathfinding.Hierarchy.ENABLED,
                NavigationDefaults.Pathfinding.Hierarchy.MINIMUM_DISTANCE_VOXELS,
                NavigationDefaults.Pathfinding.Hierarchy.MAXIMUM_EXPANDED_NODES);
    }
}
