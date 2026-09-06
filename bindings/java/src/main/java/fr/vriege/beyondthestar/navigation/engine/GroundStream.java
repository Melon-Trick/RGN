package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingState;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import java.util.Objects;

/** Persistent Ground world whose partitioning, cache and portal topology live in native code. */
public final class GroundStream {
    private final NavigationEngine engine;
    private final NavigationRegion region;
    private GroundNavigationConfig groundConfig;
    private GroundStreamingConfig streamingConfig;
    private GroundStreamingUpdate lastUpdate;

    GroundStream(
            NavigationEngine engine,
            NavigationRegion region,
            GroundNavigationConfig groundConfig,
            GroundStreamingConfig streamingConfig,
            GroundStreamingUpdate update) {
        this.engine = Objects.requireNonNull(engine, "engine");
        this.region = Objects.requireNonNull(region, "region");
        this.groundConfig = Objects.requireNonNull(groundConfig, "groundConfig");
        this.streamingConfig = Objects.requireNonNull(streamingConfig, "streamingConfig");
        lastUpdate = Objects.requireNonNull(update, "update");
    }

    /**
     * Returns the stable outer region registered with the engine.
     *
     * @return stream region
     */
    public NavigationRegion region() {
        return region;
    }

    /**
     * Returns telemetry from the latest successful synchronization.
     *
     * @return latest native update telemetry
     */
    public GroundStreamingUpdate lastUpdate() {
        return lastUpdate;
    }

    /**
     * Polls native refinement and published resolution; unlike lastUpdate this is a live snapshot.
     *
     * @return current native state, including failures that retain usable coarse data
     */
    public GroundStreamingState state() {
        return engine.groundStreamState(region);
    }

    /**
     * Supplies one authoritative geometry snapshot; all incremental work remains native-owned.
     *
     * @param geometry complete current Ground geometry
     * @param bounds authoritative world-space extent
     * @return native synchronization telemetry
     */
    public GroundStreamingUpdate synchronize(TriangleMesh geometry, Bounds3 bounds) {
        lastUpdate = engine.synchronizeGroundStream(region, geometry, bounds, groundConfig, streamingConfig);
        return lastUpdate;
    }

    /**
     * Synchronizes geometry while atomically applying a new native build/streaming policy.
     *
     * @param geometry complete current Ground geometry
     * @param bounds authoritative world-space extent
     * @param newGroundConfig replacement Ground build policy
     * @param newStreamingConfig replacement streaming policy
     * @return native synchronization telemetry
     */
    public GroundStreamingUpdate synchronize(
            TriangleMesh geometry,
            Bounds3 bounds,
            GroundNavigationConfig newGroundConfig,
            GroundStreamingConfig newStreamingConfig) {
        GroundNavigationConfig requestedGroundConfig = Objects.requireNonNull(newGroundConfig, "newGroundConfig");
        GroundStreamingConfig requestedStreamingConfig =
                Objects.requireNonNull(newStreamingConfig, "newStreamingConfig");
        GroundStreamingUpdate update = engine.synchronizeGroundStream(
                region, geometry, bounds, requestedGroundConfig, requestedStreamingConfig);
        groundConfig = requestedGroundConfig;
        streamingConfig = requestedStreamingConfig;
        lastUpdate = update;
        return update;
    }
}
