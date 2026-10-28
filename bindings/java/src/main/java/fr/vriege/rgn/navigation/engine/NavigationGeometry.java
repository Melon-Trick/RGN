package fr.vriege.rgn.navigation.engine;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundStreamingConfig;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/** Minimal geometry-ingestion facade with product defaults and an explicit advanced path. */
public final class NavigationGeometry {
    private final NavigationEngine engine;

    NavigationGeometry(NavigationEngine engine) {
        this.engine = Objects.requireNonNull(engine, "engine");
    }

    /** Configures Ground locally, then validates and publishes through the existing native build.
     * @param geometry source triangles
     * @param bounds world-space extent
     * @param configure synchronous configuration callback
     * @return registered Ground region
     */
    public NavigationRegion ground(TriangleMesh geometry, Bounds3 bounds, Consumer<NavigationGroundSetup> configure) {
        NavigationGroundSetup setup = new NavigationGroundSetup();
        Objects.requireNonNull(configure, "configure").accept(setup);
        return engine.buildGround(geometry, bounds, setup.snapshot());
    }

    /** Replaces a monolithic Ground region after local configuration and native validation.
     * @param region live region belonging to this engine
     * @param geometry replacement triangles
     * @param bounds unchanged logical bounds
     * @param configure synchronous build policy callback
     * @return metadata carrying the same region handle
     */
    public NavigationRegion replaceGround(
            NavigationRegion region, TriangleMesh geometry, Bounds3 bounds, Consumer<NavigationGroundSetup> configure) {
        NavigationGroundSetup setup = new NavigationGroundSetup();
        Objects.requireNonNull(configure, "configure").accept(setup);
        return engine.replaceGround(region, geometry, bounds, setup.snapshot());
    }

    /** Replaces a monolithic region using the schema defaults.
     * @param region live region belonging to this engine
     * @param geometry replacement triangles
     * @param bounds unchanged logical bounds
     * @return metadata carrying the same region handle
     */
    public NavigationRegion replaceGround(NavigationRegion region, TriangleMesh geometry, Bounds3 bounds) {
        return engine.replaceGround(region, geometry, bounds, GroundNavigationConfig.defaults());
    }

    /** Replaces a monolithic region with an explicit complete build policy.
     * @param region live region belonging to this engine
     * @param geometry replacement triangles
     * @param bounds unchanged logical bounds
     * @param config complete replacement policy
     * @return metadata carrying the same region handle
     */
    public NavigationRegion replaceGround(
            NavigationRegion region, TriangleMesh geometry, Bounds3 bounds, GroundNavigationConfig config) {
        return engine.replaceGround(region, geometry, bounds, config);
    }

    /** Configures a persistent Ground stream before its native publication.
     * @param geometry source triangles
     * @param bounds world-space extent
     * @param configure build and streaming policy callback
     * @return persistent Ground stream
     */
    public GroundStream groundStream(TriangleMesh geometry, Bounds3 bounds, Consumer<NavigationGroundSetup> configure) {
        NavigationGroundSetup setup = new NavigationGroundSetup();
        Objects.requireNonNull(configure, "configure").accept(setup);
        return engine.buildGroundStream(geometry, bounds, setup.snapshot(), setup.streaming());
    }

    /** Configures and publishes an arbitrary-orientation surface.
     * @param geometry source triangles
     * @param configure surface policy callback
     * @return registered surface region
     */
    public NavigationRegion surface(TriangleMesh geometry, Consumer<NavigationSurfaceSetup> configure) {
        NavigationSurfaceSetup setup = new NavigationSurfaceSetup();
        Objects.requireNonNull(configure, "configure").accept(setup);
        return engine.buildSurface(geometry, setup.snapshot());
    }

    /** Configures and publishes a navigation volume.
     * @param geometry source triangles
     * @param bounds initial world-space extent
     * @param configure voxel and resource policy callback
     * @return registered volume region
     */
    public NavigationRegion volume(TriangleMesh geometry, Bounds3 bounds, Consumer<NavigationVolumeSetup> configure) {
        NavigationVolumeSetup setup = new NavigationVolumeSetup(bounds);
        Objects.requireNonNull(configure, "configure").accept(setup);
        return engine.buildVolume(geometry, setup.snapshot());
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
     * All levels share one native capture and are published atomically; Java performs no rollback.
     *
     * @param geometry complete initial Ground geometry
     * @param bounds authoritative world-space extent shared by the levels
     * @param levels non-empty ordered LOD contracts
     * @return immutable list of persistent Ground levels
     */
    public List<GroundStream> groundLod(TriangleMesh geometry, Bounds3 bounds, List<GroundLodLevel> levels) {
        return engine.buildGroundLod(geometry, bounds, levels);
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
