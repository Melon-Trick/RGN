package fr.vriege.beyondthestar.navigation.engine;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;

/** Minimal geometry-ingestion facade with product defaults and an explicit advanced path. */
public final class NavigationGeometry {
    private final NavigationEngine engine;

    NavigationGeometry(NavigationEngine engine) {
        this.engine = Objects.requireNonNull(engine, "engine");
    }

    /**
     * Builds walkable ground with automatic step, jump, fall and adjacent-region connections.
     *
     * @param geometry triangle geometry
     * @param bounds world-space rasterization bounds
     * @return registered ground region
     */
    public NavigationRegion ground(TriangleMesh geometry, Bounds3 bounds) {
        return engine.buildGround(geometry, bounds, GroundNavigationConfig.defaults());
    }

    /**
     * Builds walkable ground with an explicit advanced configuration.
     *
     * @param geometry triangle geometry
     * @param bounds world-space rasterization bounds
     * @param config complete ground build policy
     * @return registered ground region
     */
    public NavigationRegion ground(TriangleMesh geometry, Bounds3 bounds, GroundNavigationConfig config) {
        return engine.buildGround(geometry, bounds, config);
    }

    /**
     * Creates a persistent native-owned Ground world using production defaults.
     *
     * @param geometry complete initial Ground geometry
     * @param bounds authoritative world-space extent
     * @return persistent native-owned Ground stream
     */
    public GroundStream groundStream(TriangleMesh geometry, Bounds3 bounds) {
        return engine.buildGroundStream(
                geometry, bounds, GroundNavigationConfig.defaults(), GroundStreamingConfig.defaults());
    }

    /**
     * Creates a persistent native-owned Ground world with explicit build and streaming policy.
     *
     * @param geometry complete initial Ground geometry
     * @param bounds authoritative world-space extent
     * @param groundConfig Ground build and traversal policy
     * @param streamingConfig tiling, budgets and refinement policy
     * @return persistent native-owned Ground stream
     */
    public GroundStream groundStream(
            TriangleMesh geometry,
            Bounds3 bounds,
            GroundNavigationConfig groundConfig,
            GroundStreamingConfig streamingConfig) {
        return engine.buildGroundStream(geometry, bounds, groundConfig, streamingConfig);
    }

    /**
     * Builds overlapping persistent Ground resolutions selected automatically for each agent.
     * Already-created regions are rolled back if any later level fails.
     *
     * @param geometry complete initial Ground geometry
     * @param bounds authoritative world-space extent shared by the levels
     * @param levels non-empty ordered LOD contracts
     * @return immutable list of persistent Ground levels
     */
    public List<GroundStream> groundLod(TriangleMesh geometry, Bounds3 bounds, List<GroundLodLevel> levels) {
        Objects.requireNonNull(levels, "levels");
        if (levels.isEmpty() || levels.stream().anyMatch(Objects::isNull)) {
            throw new IllegalArgumentException("levels must be non-empty and contain no null");
        }
        List<GroundStream> built = new ArrayList<>(levels.size());
        try {
            for (GroundLodLevel level : levels) {
                built.add(
                        engine.buildGroundStream(geometry, bounds, level.ground(), level.streaming(), level.policy()));
            }
            return List.copyOf(built);
        } catch (RuntimeException failure) {
            for (GroundStream stream : built) {
                engine.removeRegion(stream.region());
            }
            throw failure;
        }
    }

    /**
     * Builds arbitrary-orientation surface navigation using balanced product defaults.
     *
     * @param geometry triangle geometry
     * @return registered surface region
     */
    public NavigationRegion surface(TriangleMesh geometry) {
        return engine.buildSurface(geometry, SurfaceNavigationConfig.defaults());
    }

    /**
     * Builds arbitrary-orientation surface navigation with explicit policy.
     *
     * @param geometry triangle geometry
     * @param config welding, orientation and budget policy
     * @return registered surface region
     */
    public NavigationRegion surface(TriangleMesh geometry, SurfaceNavigationConfig config) {
        return engine.buildSurface(geometry, config);
    }

    /**
     * Builds sparse volumetric navigation at the requested resolution.
     *
     * @param geometry obstacle triangles
     * @param bounds represented world-space extent
     * @param voxelSize positive cell-edge length
     * @return registered volume region
     */
    public NavigationRegion volume(TriangleMesh geometry, Bounds3 bounds, float voxelSize) {
        return engine.buildVolume(geometry, VolumeConfig.defaults(bounds, voxelSize));
    }

    /**
     * Builds sparse volumetric navigation with explicit limits.
     *
     * @param geometry obstacle triangles
     * @param config bounds, resolution and defensive budgets
     * @return registered volume region
     */
    public NavigationRegion volume(TriangleMesh geometry, VolumeConfig config) {
        return engine.buildVolume(geometry, config);
    }
}
