package fr.vriege.beyondthestar.navigation.query.policy;

import java.util.Objects;

/**
 * Complete set of native policies not tied to query endpoints.
 *
 * @param search heuristic and neighborhood selection
 * @param traversal per-step traversal costs
 * @param postProcessing shortcut and corridor extraction policy
 * @param trajectory speed-envelope policy
 * @param hierarchy coarse-to-fine search policy
 * @param kinematic direction-aware search policy
 */
public record PathPolicy(
        SearchPolicy search,
        TraversalPolicy traversal,
        PostProcessPolicy postProcessing,
        TrajectoryPolicy trajectory,
        HierarchyPolicy hierarchy,
        KinematicPolicy kinematic) {
    /** Ensures that every policy group is present. */
    public PathPolicy {
        Objects.requireNonNull(search, "search");
        Objects.requireNonNull(traversal, "traversal");
        Objects.requireNonNull(postProcessing, "postProcessing");
        Objects.requireNonNull(trajectory, "trajectory");
        Objects.requireNonNull(hierarchy, "hierarchy");
        Objects.requireNonNull(kinematic, "kinematic");
    }

    /**
     * Creates the complete balanced policy.
     *
     * @return the complete generated balanced path policy
     */
    public static PathPolicy defaults() {
        return new PathPolicy(
                SearchPolicy.defaults(),
                TraversalPolicy.defaults(),
                PostProcessPolicy.defaults(),
                TrajectoryPolicy.defaults(),
                HierarchyPolicy.defaults(),
                KinematicPolicy.defaults());
    }
}
