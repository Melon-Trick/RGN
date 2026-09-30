package fr.vriege.beyondthestar.navigation.navigator;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.configuration.NavigationDefaults;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.UsagePolicy;
import java.util.Objects;
import java.util.function.Consumer;

/** Native autonomous request policy. Query endpoints are supplied by the move operation.
 * @param query native query
 * @param usage native usage
 * @param maximumInterVolumeGap native maximumInterVolumeGap
 * @param arrivalDistance native arrivalDistance
 * @param trackedTargetRepathDistance native trackedTargetRepathDistance
 * @param replanCheckInterval native replanCheckInterval
 * @param maximumReplans native maximumReplans
 * @param queryPriority native queryPriority
 * @param maximumQueryRuntimeMs runtime budget in milliseconds, zero disables deadline
 */
public record NavigationMoveConfig(
        PathQuery query,
        UsagePolicy usage,
        float maximumInterVolumeGap,
        float arrivalDistance,
        float trackedTargetRepathDistance,
        float replanCheckInterval,
        long maximumReplans,
        int queryPriority,
        long maximumQueryRuntimeMs) {
    /** Checks the same finite limits and usage policy as native navigation. */
    public NavigationMoveConfig {
        Objects.requireNonNull(query);
        Objects.requireNonNull(usage);
        if (!Float.isFinite(maximumInterVolumeGap)
                || maximumInterVolumeGap < 0
                || !Float.isFinite(arrivalDistance)
                || arrivalDistance < 0
                || !Float.isFinite(trackedTargetRepathDistance)
                || trackedTargetRepathDistance < 0
                || !Float.isFinite(replanCheckInterval)
                || replanCheckInterval <= 0
                || maximumReplans <= 0
                || maximumQueryRuntimeMs < 0)
            throw new IllegalArgumentException("invalid autonomous navigation policy");
    }
    /** Native defaults.
     * @return request policy */
    public static NavigationMoveConfig defaults() {
        return new NavigationMoveConfig(
                PathQuery.between(Vec3.ZERO, Vec3.ZERO),
                UsagePolicy.defaults(),
                NavigationDefaults.Runtime.Navigator.MAXIMUM_INTER_VOLUME_GAP,
                NavigationDefaults.Runtime.Navigator.ARRIVAL_DISTANCE,
                NavigationDefaults.Runtime.Navigator.TRACKED_TARGET_REPATH_DISTANCE,
                NavigationDefaults.Runtime.Navigator.REPLAN_CHECK_INTERVAL,
                NavigationDefaults.Runtime.Navigator.MAXIMUM_REPLANS,
                NavigationDefaults.Runtime.Navigator.QUERY_PRIORITY,
                NavigationDefaults.Runtime.Navigator.MAXIMUM_QUERY_RUNTIME);
    }
    /** Configures the immutable request.
     * @param configure synchronous builder
     * @return request policy */
    public static NavigationMoveConfig configure(Consumer<NavigationMoveSetup> configure) {
        var setup = new NavigationMoveSetup();
        Objects.requireNonNull(configure).accept(setup);
        return setup.settings();
    }
}
