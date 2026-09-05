package fr.vriege.beyondthestar.navigation.trajectory;

/**
 * Provider-local portion of a captured route.
 * @param provider source provider identity, zero for a standalone leaf without provider provenance
 * @param domain source domain, zero when no provider provenance was supplied
 * @param firstPathPoint inclusive index in the parent plan's original path
 * @param lastPathPoint inclusive index in the parent plan's original path
 * @param hasDeparture whether an explicit transition follows this segment
 */
public record MotionPlanSegmentInfo(
        long provider, long domain, long firstPathPoint, long lastPathPoint, boolean hasDeparture) {}
