package fr.vriege.beyondthestar.navigation.navigator;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QuerySetup;
import fr.vriege.beyondthestar.navigation.world.UsagePolicy;
import java.util.function.Consumer;

/** Fluent autonomous move settings. */
public final class NavigationMoveSetup {
    private PathQuery query;
    private UsagePolicy usage;
    private float maximumInterVolumeGap;
    private float arrivalDistance;
    private float trackedTargetRepathDistance;
    private float replanCheckInterval;
    private long maximumReplans;
    private int queryPriority;
    private long maximumQueryRuntimeMs;
    /** Initializes native defaults. */
    public NavigationMoveSetup() {
        var value = NavigationMoveConfig.defaults();
        query = value.query();
        usage = value.usage();
        maximumInterVolumeGap = value.maximumInterVolumeGap();
        arrivalDistance = value.arrivalDistance();
        trackedTargetRepathDistance = value.trackedTargetRepathDistance();
        replanCheckInterval = value.replanCheckInterval();
        maximumReplans = value.maximumReplans();
        queryPriority = value.queryPriority();
        maximumQueryRuntimeMs = value.maximumQueryRuntimeMs();
    }
    /** Sets query.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup query(PathQuery value) {
        query = value;
        return this;
    }
    /** Sets usage.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup usage(UsagePolicy value) {
        usage = value;
        return this;
    }
    /** Sets maximumInterVolumeGap.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup maximumInterVolumeGap(float value) {
        maximumInterVolumeGap = value;
        return this;
    }
    /** Sets arrivalDistance.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup arrivalDistance(float value) {
        arrivalDistance = value;
        return this;
    }
    /** Sets trackedTargetRepathDistance.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup trackedTargetRepathDistance(float value) {
        trackedTargetRepathDistance = value;
        return this;
    }
    /** Sets replanCheckInterval.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup replanCheckInterval(float value) {
        replanCheckInterval = value;
        return this;
    }
    /** Sets maximumReplans.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup maximumReplans(long value) {
        maximumReplans = value;
        return this;
    }
    /** Sets queryPriority.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup queryPriority(int value) {
        queryPriority = value;
        return this;
    }
    /** Sets maximumQueryRuntimeMs.
     * @param value native setting
     * @return this builder */
    public NavigationMoveSetup maximumQueryRuntimeMs(long value) {
        maximumQueryRuntimeMs = value;
        return this;
    }
    /** Configures the shared query options; endpoints come from the move operation.
     * @param configure query builder
     * @return this builder */
    public NavigationMoveSetup query(Consumer<QuerySetup> configure) {
        query = PathQuery.between(Vec3.ZERO, Vec3.ZERO, configure);
        return this;
    }
    /** Captures settings.
     * @return immutable configuration */
    public NavigationMoveConfig settings() {
        return new NavigationMoveConfig(
                query,
                usage,
                maximumInterVolumeGap,
                arrivalDistance,
                trackedTargetRepathDistance,
                replanCheckInterval,
                maximumReplans,
                queryPriority,
                maximumQueryRuntimeMs);
    }
}
