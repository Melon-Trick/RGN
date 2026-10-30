package fr.vriege.rgn.navigation.coordination.guidance;

import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.configuration.NavigationDefaults;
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
 *                provider-only fineGraph must be false
 * @param visibilityPolicy explicit materialized or deferred native representation */
public record StationaryGroundQuery(
        StationaryGroundBody mover,
        Vec3 target,
        List<StationaryGroundBody> obstacles,
        float clearanceRadius,
        float seedDeviation,
        long maximumBodies,
        long maximumPairChecks,
        IncrementalConfig routing,
        StationaryVisibilityPolicy visibilityPolicy) {
    /** Source-compatible constructor retaining the shared schema default.
     * @param mover observed controllable body at exact rest
     * @param target exact requested endpoint
     * @param obstacles complete fixed observations except the mover
     * @param clearanceRadius unchanged terrain sweep radius
     * @param seedDeviation nonnegative expansion beyond body exclusion
     * @param maximumBodies quota including the mover and all observations
     * @param maximumPairChecks cumulative exact separation quota
     * @param routing native routing limits and shared ledger */
    public StationaryGroundQuery(
            StationaryGroundBody mover,
            Vec3 target,
            List<StationaryGroundBody> obstacles,
            float clearanceRadius,
            float seedDeviation,
            long maximumBodies,
            long maximumPairChecks,
            IncrementalConfig routing) {
        this(
                mover,
                target,
                obstacles,
                clearanceRadius,
                seedDeviation,
                maximumBodies,
                maximumPairChecks,
                routing,
                StationaryVisibilityPolicy.values()[NavigationDefaults.Pathfinding.StationaryGround.VISIBILITY_POLICY]);
    }
    /** Captures the observation list and explicit configuration, without running geometry. */
    public StationaryGroundQuery {
        Objects.requireNonNull(mover);
        Objects.requireNonNull(target);
        obstacles = List.copyOf(obstacles);
        Objects.requireNonNull(routing);
        Objects.requireNonNull(visibilityPolicy);
        Objects.requireNonNull(routing.memoryBudget(), "stationary guidance requires a shared ledger");
        if (maximumBodies < 0 || maximumPairChecks < 0)
            throw new IllegalArgumentException("stationary guidance quotas must be unsigned");
    }
}
