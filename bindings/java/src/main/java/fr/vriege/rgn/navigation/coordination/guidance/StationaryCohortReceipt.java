package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;

/** Frozen member observation in input order; host state/revisions must be revalidated before use.
 * @param identity actor identity
 * @param intentionRevision intention revision
 * @param initial complete observed state
 * @param centerOffset physical center offset
 * @param bodyRadius enclosing sphere
 * @param source world generation
 * @param pairChecks member guidance checks
 * @param expandedNodes member routing expansions
 */
public record StationaryCohortReceipt(
        long identity,
        long intentionRevision,
        MovementState initial,
        Vec3 centerOffset,
        float bodyRadius,
        TrajectoryConstraintStamp source,
        long pairChecks,
        long expandedNodes) {}
