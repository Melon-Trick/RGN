package fr.vriege.beyondthestar.navigation.trajectory;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.engine.NavigationLinkConstraint;
import java.util.Objects;

/**
 * Explicit provider departure captured by the native planner, not inferred from path geometry.
 * An action identifier of zero denotes a seamless connection, not an implicit jump.
 * @param transition registered transition identifier
 * @param fromProvider departure provider
 * @param toProvider destination provider
 * @param action semantic action identifier, zero for seamless passage
 * @param userData application payload
 * @param pathPointIndex transition occurrence in the parent's original path
 * @param traversalCost configured additional traversal cost
 * @param takeoff endpoint of the source provider segment
 * @param landing start of the destination provider segment
 * @param constraint full immutable motion envelope, including copied guide points
 */
public record MotionPlanAction(
        long transition,
        long fromProvider,
        long toProvider,
        long action,
        long userData,
        long pathPointIndex,
        float traversalCost,
        Vec3 takeoff,
        Vec3 landing,
        NavigationLinkConstraint constraint) {
    /** Requires the captured endpoints and the shared motion-envelope contract. */
    public MotionPlanAction {
        Objects.requireNonNull(takeoff, "takeoff");
        Objects.requireNonNull(landing, "landing");
        Objects.requireNonNull(constraint, "constraint");
    }
}
