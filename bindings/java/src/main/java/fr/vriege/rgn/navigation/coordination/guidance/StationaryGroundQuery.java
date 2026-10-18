package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import java.util.List;
import java.util.Objects;

/** Bounded synchronous candidate-route input, without movement authority.
 * Every fixed occupation except the mover must appear in the immutable observations.
 * The owner remains responsible for revisions, dynamics, body certification and publication.
 * @param mover observed controllable body at exact rest
 * @param target exact requested endpoint
 * @param obstacles complete fixed observations, including externally owned bodies
 * @param clearanceRadius unchanged terrain sweep radius
 * @param seedDeviation explicit nonnegative candidate expansion beyond body exclusion
 * @param maximumBodies quota including mover and every obstacle
 * @param maximumPairChecks cumulative exact separation quota
 * @param routing native graph/search/backend limits and mandatory shared memory ledger;
 *                provider-only fineGraph must be false */
public record StationaryGroundQuery(
        StationaryGroundBody mover,
        Vec3 target,
        List<StationaryGroundBody> obstacles,
        float clearanceRadius,
        float seedDeviation,
        long maximumBodies,
        long maximumPairChecks,
        IncrementalConfig routing) {
    /** Captures the observation list and explicit configuration, without running geometry. */
    public StationaryGroundQuery {
        Objects.requireNonNull(mover);
        Objects.requireNonNull(target);
        obstacles = List.copyOf(obstacles);
        Objects.requireNonNull(routing);
        Objects.requireNonNull(routing.memoryBudget(), "stationary guidance requires a shared ledger");
        if (maximumBodies < 0 || maximumPairChecks < 0)
            throw new IllegalArgumentException("stationary guidance quotas must be unsigned");
    }
}
