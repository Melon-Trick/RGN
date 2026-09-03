package fr.vriege.beyondthestar.navigation.engine;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.NativeAbi;
import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeGroundDebug;
import fr.vriege.beyondthestar.internal.NativeMemory;
import fr.vriege.beyondthestar.navigation.AgentProfile;
import fr.vriege.beyondthestar.navigation.ground.GroundBuildTimings;
import fr.vriege.beyondthestar.navigation.ground.GroundDebugSnapshot;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundNavigationInfo;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingConfig;
import fr.vriege.beyondthestar.navigation.ground.GroundStreamingUpdate;
import fr.vriege.beyondthestar.navigation.movement.MovementControllerConfig;
import fr.vriege.beyondthestar.navigation.movement.MovementState;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.navigation.world.VolumeConfig;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;

/** High-level owner for regions, agents, route following and native diagnostics. */
@SuppressWarnings("exports")
public final class NavigationEngine extends NativeResource {
    private final NavigationGeometry geometry = new NavigationGeometry(this);
    private final NavigationLinks links = new NavigationLinks(this);

    /**
     * Infrastructure constructor used by the SDK facade.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native engine handle
     * @hidden
     */
    public NavigationEngine(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /**
     * Returns the zero-configuration geometry ingestion facade.
     *
     * @return engine-owned reusable geometry facade
     */
    public NavigationGeometry geometry() {
        return geometry;
    }

    /**
     * Returns the automatic and explicit region-link facade.
     *
     * @return engine-owned reusable link facade
     */
    public NavigationLinks links() {
        return links;
    }

    /**
     * Adds a sparse navigation volume while retaining its native data.
     *
     * @param volume volume created by the same SDK instance
     * @return stale-safe engine region metadata
     */
    public NavigationRegion addVolume(NavigationVolume volume) {
        Objects.requireNonNull(volume, "volume");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_REGION_INFO_SIZE);
            nativeFunctions().engineAddVolume(handle(), handleOf(volume), result);
            return readRegion(result);
        }
    }

    /**
     * Voxelizes geometry into an SVO-backed volume and registers it directly.
     *
     * @param geometry immutable obstacle triangles; an empty mesh creates free space
     * @param config volume bounds, resolution and defensive budgets
     * @return stale-safe engine region metadata
     */
    public NavigationRegion buildVolume(TriangleMesh geometry, VolumeConfig config) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(config, "config");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = writeTriangles(arena, geometry);
            MemorySegment settings = NativeMemory.structure(arena, NativeMemory.VOLUME_CONFIG_SIZE);
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_REGION_INFO_SIZE);
            NativeMemory.writeVolumeConfig(settings, config);
            nativeFunctions().engineBuildVolume(handle(), triangles, geometry.triangleCount(), settings, result);
            return readRegion(result);
        }
    }

    /**
     * Builds and registers an arbitrary-orientation surface provider.
     *
     * @param geometry immutable triangle geometry
     * @param config welding, orientation and defensive budgets
     * @return stale-safe engine region metadata
     */
    public NavigationRegion buildSurface(TriangleMesh geometry, SurfaceNavigationConfig config) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(config, "config");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = writeTriangles(arena, geometry);
            MemorySegment settings = NativeMemory.structure(arena, NativeMemory.SURFACE_SETTINGS_SIZE);
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_REGION_INFO_SIZE);
            NativeMemory.writeSurfaceConfig(settings, config);
            nativeFunctions().engineBuildSurface(handle(), triangles, geometry.triangleCount(), settings, result);
            return readRegion(result);
        }
    }

    /**
     * Builds and registers a Recast/Detour-backed ground provider.
     *
     * @param geometry immutable triangle geometry
     * @param bounds world-space rasterization bounds
     * @param config ground build and traversal-link policy
     * @return stale-safe engine region metadata
     */
    public NavigationRegion buildGround(TriangleMesh geometry, Bounds3 bounds, GroundNavigationConfig config) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(bounds, "bounds");
        Objects.requireNonNull(config, "config");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = writeTriangles(arena, geometry);
            MemorySegment nativeBounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            MemorySegment settings = NativeMemory.structure(arena, NativeMemory.GROUND_SETTINGS_SIZE);
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_REGION_INFO_SIZE);
            NativeMemory.writeBounds(nativeBounds, 0, bounds);
            NativeMemory.writeGroundConfig(settings, config);
            nativeFunctions()
                    .engineBuildGround(handle(), triangles, geometry.triangleCount(), nativeBounds, settings, result);
            return readRegion(result);
        }
    }

    /**
     * Creates one persistent native-owned Ground world. Java only submits geometry and policy.
     *
     * @param geometry complete initial Ground geometry
     * @param bounds authoritative world-space extent
     * @param groundConfig Ground build and traversal policy
     * @param streamingConfig tiling, budgets and refinement policy
     * @return persistent Ground stream with a stable engine region
     */
    public GroundStream buildGroundStream(
            TriangleMesh geometry,
            Bounds3 bounds,
            GroundNavigationConfig groundConfig,
            GroundStreamingConfig streamingConfig) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(bounds, "bounds");
        Objects.requireNonNull(groundConfig, "groundConfig");
        Objects.requireNonNull(streamingConfig, "streamingConfig");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = writeTriangles(arena, geometry);
            MemorySegment nativeBounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            MemorySegment groundSettings = NativeMemory.structure(arena, NativeMemory.GROUND_SETTINGS_SIZE);
            MemorySegment streamingSettings =
                    NativeMemory.structure(arena, NativeMemory.GROUND_STREAMING_SETTINGS_SIZE);
            MemorySegment outputRegion = NativeMemory.structure(arena, NativeMemory.ENGINE_REGION_INFO_SIZE);
            MemorySegment outputUpdate = NativeMemory.structure(arena, NativeMemory.GROUND_STREAMING_UPDATE_SIZE);
            NativeMemory.writeBounds(nativeBounds, 0, bounds);
            NativeMemory.writeGroundConfig(groundSettings, groundConfig);
            NativeMemory.writeGroundStreamingConfig(streamingSettings, streamingConfig);
            nativeFunctions()
                    .engineBuildGroundStream(
                            handle(),
                            triangles,
                            geometry.triangleCount(),
                            nativeBounds,
                            groundSettings,
                            streamingSettings,
                            outputRegion,
                            outputUpdate);
            return new GroundStream(
                    this,
                    readRegion(outputRegion),
                    groundConfig,
                    streamingConfig,
                    NativeMemory.readGroundStreamingUpdate(outputUpdate));
        }
    }

    GroundStreamingUpdate synchronizeGroundStream(
            NavigationRegion region,
            TriangleMesh geometry,
            Bounds3 bounds,
            GroundNavigationConfig groundConfig,
            GroundStreamingConfig streamingConfig) {
        Objects.requireNonNull(region, "region");
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(bounds, "bounds");
        requireOwned(region);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = writeTriangles(arena, geometry);
            MemorySegment nativeBounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            MemorySegment groundSettings = NativeMemory.structure(arena, NativeMemory.GROUND_SETTINGS_SIZE);
            MemorySegment streamingSettings =
                    NativeMemory.structure(arena, NativeMemory.GROUND_STREAMING_SETTINGS_SIZE);
            MemorySegment outputUpdate = NativeMemory.structure(arena, NativeMemory.GROUND_STREAMING_UPDATE_SIZE);
            NativeMemory.writeBounds(nativeBounds, 0, bounds);
            NativeMemory.writeGroundConfig(groundSettings, groundConfig);
            NativeMemory.writeGroundStreamingConfig(streamingSettings, streamingConfig);
            nativeFunctions()
                    .engineSynchronizeGroundStream(
                            handle(),
                            writeRegionHandle(arena, region),
                            triangles,
                            geometry.triangleCount(),
                            nativeBounds,
                            groundSettings,
                            streamingSettings,
                            outputUpdate);
            return NativeMemory.readGroundStreamingUpdate(outputUpdate);
        }
    }

    /**
     * Removes a registered region and invalidates its generation.
     *
     * @param region region previously returned by this engine
     */
    public void removeRegion(NavigationRegion region) {
        Objects.requireNonNull(region, "region");
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions().engineRemoveRegion(handle(), writeRegionHandle(arena, region));
        }
    }

    /**
     * Adds one exceptional/manual connection; adjacent compatible regions connect automatically.
     *
     * @param link validated connection descriptor
     * @return nonzero native transition identifier
     */
    public long connect(NavigationLink link) {
        Objects.requireNonNull(link, "link");
        requireOwned(link.from());
        requireOwned(link.to());
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment connection = NativeMemory.structure(arena, NativeMemory.NAVIGATION_CONNECTION_SIZE);
            MemorySegment output = arena.allocate(JAVA_LONG);
            NativeMemory.writeNavigationLink(arena, connection, link);
            nativeFunctions().engineConnectRegions(handle(), connection, output);
            return output.get(JAVA_LONG, 0);
        }
    }

    /**
     * Creates an engine-owned path-planning and following agent.
     *
     * @param agent physical limits and allowed domains/actions
     * @param movement path-following tolerances
     * @return deterministic Java owner for the generation-safe native agent
     */
    public NavigationEngineAgent createAgent(AgentProfile agent, MovementControllerConfig movement) {
        Objects.requireNonNull(agent, "agent");
        Objects.requireNonNull(movement, "movement");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeAgent = NativeMemory.structure(arena, NativeMemory.AGENT_PROFILE_SIZE);
            MemorySegment nativeMovement = NativeMemory.structure(arena, NativeMemory.CONTROLLER_CONFIG_SIZE);
            MemorySegment output = arena.allocate(NativeMemory.ENGINE_HANDLE_SIZE, Integer.BYTES);
            NativeMemory.writeAgentProfile(arena, nativeAgent, agent);
            NativeMemory.writeControllerConfig(nativeMovement, movement);
            nativeFunctions().engineAgentCreate(handle(), nativeAgent, nativeMovement, output);
            return new NavigationEngineAgent(
                    this,
                    output.get(JAVA_INT, NativeAbi.EngineHandle.INDEX),
                    output.get(JAVA_INT, NativeAbi.EngineHandle.GENERATION));
        }
    }

    /**
     * Copies renderable ground mesh and last-query annotations for one region.
     *
     * @param region ground region built by this engine
     * @return immutable Java-owned debug snapshot
     */
    public GroundDebugSnapshot captureGroundDebug(NavigationRegion region) {
        Objects.requireNonNull(region, "region");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment snapshot =
                    nativeFunctions().engineGroundDebug(handle(), writeRegionHandle(arena, region), arena);
            try {
                return NativeGroundDebug.read(nativeFunctions(), snapshot, arena);
            } finally {
                nativeFunctions().groundDebugDestroy(snapshot);
            }
        }
    }

    /**
     * Reads immutable build statistics for a ground region.
     *
     * @param region ground region built by this engine
     * @return rasterization, polygon and generated-link counts
     */
    public GroundNavigationInfo groundInfo(NavigationRegion region) {
        Objects.requireNonNull(region, "region");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment info = NativeMemory.structure(arena, NativeMemory.GROUND_INFO_SIZE);
            nativeFunctions().engineGroundInfo(handle(), writeRegionHandle(arena, region), info);
            return new GroundNavigationInfo(
                    NativeMemory.readBounds(info, NativeAbi.GroundInfo.BOUNDS),
                    info.get(JAVA_INT, NativeAbi.GroundInfo.WIDTH),
                    info.get(JAVA_INT, NativeAbi.GroundInfo.DEPTH),
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.TRIANGLE_COUNT),
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.WALKABLE_TRIANGLE_COUNT),
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.SPAN_COUNT),
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.POLYGON_COUNT),
                    info.get(JAVA_LONG, NativeAbi.GroundInfo.GENERATED_LINK_COUNT),
                    new GroundBuildTimings(
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.GEOMETRY_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.RASTERIZATION_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.REGIONS_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.CONTOURS_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.POLYGON_MESH_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.DETAIL_MESH_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.LINKS_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.NAVIGATION_DATA_NANOSECONDS),
                            info.get(JAVA_LONG, NativeAbi.GroundInfo.TOTAL_NANOSECONDS)));
        }
    }

    NavigationEngineStart navigate(int index, int generation, Vec3 currentPosition, Vec3 destination) {
        Objects.requireNonNull(currentPosition, "currentPosition");
        Objects.requireNonNull(destination, "destination");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment current = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            MemorySegment goal = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_START_INFO_SIZE);
            NativeMemory.writeVec3(current, 0, currentPosition);
            NativeMemory.writeVec3(goal, 0, destination);
            nativeFunctions().engineNavigate(handle(), writeHandle(arena, index, generation), current, goal, result);
            return new NavigationEngineStart(
                    result.get(JAVA_LONG, NativeAbi.EngineStartInfo.REQUEST_ID),
                    NativeStatus.fromNative(result.get(JAVA_INT, NativeAbi.EngineStartInfo.PATH_STATUS)));
        }
    }

    NavigationEngineStart navigate(int index, int generation, PathQuery query) {
        Objects.requireNonNull(query, "query");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeQuery = NativeMemory.structure(arena, NativeMemory.PATH_QUERY_SIZE);
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_START_INFO_SIZE);
            NativeMemory.writePathQuery(nativeQuery, 0, query);
            nativeFunctions().engineNavigateQuery(handle(), writeHandle(arena, index, generation), nativeQuery, result);
            return new NavigationEngineStart(
                    result.get(JAVA_LONG, NativeAbi.EngineStartInfo.REQUEST_ID),
                    NativeStatus.fromNative(result.get(JAVA_INT, NativeAbi.EngineStartInfo.PATH_STATUS)));
        }
    }

    NavigationEngineFrame update(int index, int generation, MovementState state, float deltaTime) {
        Objects.requireNonNull(state, "state");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeState = NativeMemory.structure(arena, NativeMemory.MOVEMENT_STATE_SIZE);
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_FRAME_SIZE);
            NativeMemory.writeMovementState(nativeState, state);
            nativeFunctions()
                    .engineUpdate(handle(), writeHandle(arena, index, generation), nativeState, deltaTime, result);
            return readFrame(result);
        }
    }

    NavigationEngineFrame status(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment result = NativeMemory.structure(arena, NativeMemory.ENGINE_FRAME_SIZE);
            nativeFunctions().engineStatus(handle(), writeHandle(arena, index, generation), result);
            return readFrame(result);
        }
    }

    NavigationPath route(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            return new NavigationPath(
                    nativeFunctions(),
                    nativeFunctions().engineRoute(handle(), writeHandle(arena, index, generation), arena));
        }
    }

    void cancel(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions().engineCancel(handle(), writeHandle(arena, index, generation));
        }
    }

    void destroyAgent(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions().engineAgentDestroy(handle(), writeHandle(arena, index, generation));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().engineDestroy(current);
    }

    private static MemorySegment writeTriangles(Arena arena, TriangleMesh geometry) {
        float[] coordinates = geometry.coordinates();
        if (coordinates.length == 0) {
            return MemorySegment.NULL;
        }
        MemorySegment triangles = arena.allocate((long) coordinates.length * Float.BYTES, Float.BYTES);
        triangles.copyFrom(MemorySegment.ofArray(coordinates));
        return triangles;
    }

    private static MemorySegment writeHandle(Arena arena, int index, int generation) {
        MemorySegment result = arena.allocate(NativeMemory.ENGINE_HANDLE_SIZE, Integer.BYTES);
        NativeMemory.writeEngineHandle(result, 0, index, generation);
        return result;
    }

    private MemorySegment writeRegionHandle(Arena arena, NavigationRegion region) {
        requireOwned(region);
        return writeHandle(arena, region.index(), region.generation());
    }

    private void requireOwned(NavigationRegion region) {
        if (region.owner() != this) {
            throw new IllegalArgumentException("region belongs to a different navigation engine");
        }
    }

    private NavigationRegion readRegion(MemorySegment value) {
        return new NavigationRegion(
                this,
                value.get(JAVA_INT, NativeAbi.EngineRegionInfo.HANDLE + NativeAbi.EngineHandle.INDEX),
                value.get(JAVA_INT, NativeAbi.EngineRegionInfo.HANDLE + NativeAbi.EngineHandle.GENERATION),
                value.get(JAVA_LONG, NativeAbi.EngineRegionInfo.DOMAIN),
                NativeMemory.readBounds(value, NativeAbi.EngineRegionInfo.BOUNDS));
    }

    private static NavigationEngineFrame readFrame(MemorySegment value) {
        return new NavigationEngineFrame(
                value.get(JAVA_LONG, NativeAbi.EngineFrame.REQUEST_ID),
                NavigationEngineAgentState.fromNative(value.get(JAVA_INT, NativeAbi.EngineFrame.STATE)),
                NativeStatus.fromNative(value.get(JAVA_INT, NativeAbi.EngineFrame.PATH_STATUS)),
                NativeMemory.readMovementCommand(value, NativeAbi.EngineFrame.MOVEMENT),
                NativeMemory.readVec3(value, NativeAbi.EngineFrame.DESTINATION),
                value.get(JAVA_LONG, NativeAbi.EngineFrame.SEGMENT_INDEX),
                value.get(JAVA_LONG, NativeAbi.EngineFrame.SEGMENT_COUNT),
                value.get(JAVA_INT, NativeAbi.EngineFrame.HAS_TRANSITION) != 0,
                NativeMemory.readMovementProgress(value, NativeAbi.EngineFrame.PROGRESS));
    }
}
