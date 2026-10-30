package fr.vriege.rgn.navigation.engine;

import static fr.vriege.rgn.internal.coordination.reservation.NativeReservation.readConflict;
import static fr.vriege.rgn.internal.geometry.NativeGeometry.writeTriangles;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.rgn.geometry.Bounds3;
import fr.vriege.rgn.geometry.NavigationTransform;
import fr.vriege.rgn.geometry.TriangleMesh;
import fr.vriege.rgn.geometry.Vec3;
import fr.vriege.rgn.internal.calls.NativeFunctions;
import fr.vriege.rgn.internal.coordination.catalog.NativeReservationCatalog;
import fr.vriege.rgn.internal.coordination.formation.NativeFormationExecution;
import fr.vriege.rgn.internal.coordination.formation.NativeMovingFormation;
import fr.vriege.rgn.internal.coordination.playback.NativePlaybackSchedule;
import fr.vriege.rgn.internal.coordination.reservation.NativeReservationRecovery;
import fr.vriege.rgn.internal.coordination.traffic.NativeReservedTraffic;
import fr.vriege.rgn.internal.coordination.traffic.NativeTraffic;
import fr.vriege.rgn.internal.engine.NativeEngineHandleCodec;
import fr.vriege.rgn.internal.engine.NativeLinkCodec;
import fr.vriege.rgn.internal.execution.NativeExecutionControl;
import fr.vriege.rgn.internal.framework.abi.NativeAbi;
import fr.vriege.rgn.internal.framework.memory.NativeStructures;
import fr.vriege.rgn.internal.geometry.NativeGeometry;
import fr.vriege.rgn.internal.ground.NativeGroundCodec;
import fr.vriege.rgn.internal.ground.NativeGroundDebug;
import fr.vriege.rgn.internal.ground.NativeGroundInfo;
import fr.vriege.rgn.internal.inspection.NativeInspection;
import fr.vriege.rgn.internal.motion.action.NativeActionCodec;
import fr.vriege.rgn.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.rgn.internal.motion.control.NativeControllerCodec;
import fr.vriege.rgn.internal.motion.execution.NativeDrivenActions;
import fr.vriege.rgn.internal.motion.execution.NativeDrivenMotion;
import fr.vriege.rgn.internal.motion.execution.NativeDrivenReceipt;
import fr.vriege.rgn.internal.motion.profile.NativeAgentProfileCodec;
import fr.vriege.rgn.internal.motion.schedule.NativeMotionSchedules;
import fr.vriege.rgn.internal.motion.trajectory.NativeSmoothingStrategy;
import fr.vriege.rgn.internal.query.NativeQueries;
import fr.vriege.rgn.internal.query.services.NativeQueryCapabilities;
import fr.vriege.rgn.internal.surface.NativeSurfaceCodec;
import fr.vriege.rgn.internal.world.NativeVolumeCodec;
import fr.vriege.rgn.navigation.AgentProfile;
import fr.vriege.rgn.navigation.coordination.Congestion;
import fr.vriege.rgn.navigation.coordination.FormationConfig;
import fr.vriege.rgn.navigation.coordination.FormationExecution;
import fr.vriege.rgn.navigation.coordination.FormationSetup;
import fr.vriege.rgn.navigation.coordination.FormationSlot;
import fr.vriege.rgn.navigation.coordination.MotionSchedule;
import fr.vriege.rgn.navigation.coordination.MotionScheduleConfig;
import fr.vriege.rgn.navigation.coordination.ReservationCatalogResult;
import fr.vriege.rgn.navigation.coordination.ReservationConflict;
import fr.vriege.rgn.navigation.coordination.ReservationExecution;
import fr.vriege.rgn.navigation.coordination.ReservationRecovery;
import fr.vriege.rgn.navigation.coordination.ReservationRecoveryConfig;
import fr.vriege.rgn.navigation.coordination.ReservationRecoverySetup;
import fr.vriege.rgn.navigation.coordination.ReservationRouteCatalogConfig;
import fr.vriege.rgn.navigation.coordination.ReservationRouteCatalogSetup;
import fr.vriege.rgn.navigation.coordination.Reservations;
import fr.vriege.rgn.navigation.coordination.ReservedTrafficResult;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionOutcome;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionPolicy;
import fr.vriege.rgn.navigation.engine.actions.NavigationActionTarget;
import fr.vriege.rgn.navigation.engine.actions.PendingNavigationAction;
import fr.vriege.rgn.navigation.ground.GroundDebugSnapshot;
import fr.vriege.rgn.navigation.ground.GroundNavigationConfig;
import fr.vriege.rgn.navigation.ground.GroundNavigationInfo;
import fr.vriege.rgn.navigation.ground.GroundStreamingConfig;
import fr.vriege.rgn.navigation.ground.GroundStreamingState;
import fr.vriege.rgn.navigation.ground.GroundStreamingUpdate;
import fr.vriege.rgn.navigation.inspection.InspectionConfig;
import fr.vriege.rgn.navigation.inspection.InspectionSetup;
import fr.vriege.rgn.navigation.inspection.NavigationInspection;
import fr.vriege.rgn.navigation.models.DrivenConfig;
import fr.vriege.rgn.navigation.models.DrivenSchedule;
import fr.vriege.rgn.navigation.models.DrivenState;
import fr.vriege.rgn.navigation.models.DrivenStepReceipt;
import fr.vriege.rgn.navigation.models.DrivenStepResult;
import fr.vriege.rgn.navigation.models.MotionModel;
import fr.vriege.rgn.navigation.movement.MovementControllerConfig;
import fr.vriege.rgn.navigation.movement.MovementState;
import fr.vriege.rgn.navigation.movement.MovingFormationConfig;
import fr.vriege.rgn.navigation.movement.MovingFormationProgram;
import fr.vriege.rgn.navigation.movement.MovingFormationSetup;
import fr.vriege.rgn.navigation.movement.MovingFormationStep;
import fr.vriege.rgn.navigation.providers.NavigationProvider;
import fr.vriege.rgn.navigation.query.NavigationPath;
import fr.vriege.rgn.navigation.query.PathQuery;
import fr.vriege.rgn.navigation.query.QueryCapabilities;
import fr.vriege.rgn.navigation.trajectory.MotionPlan;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraint;
import fr.vriege.rgn.navigation.trajectory.TrajectoryConstraintStamp;
import fr.vriege.rgn.navigation.world.DomainRoutes;
import fr.vriege.rgn.navigation.world.IncrementalConfig;
import fr.vriege.rgn.navigation.world.NavigationVolume;
import fr.vriege.rgn.navigation.world.VolumeConfig;
import fr.vriege.rgn.runtime.ExecutionControl;
import fr.vriege.rgn.runtime.NativeResource;
import fr.vriege.rgn.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.BiFunction;
import java.util.function.Consumer;

/** High-level owner for regions, agents, route following and native diagnostics. */
@SuppressWarnings("exports")
public final class NavigationEngine extends NativeResource {
    private final NavigationGeometry geometry = new NavigationGeometry(this);
    private final NavigationLinks links = new NavigationLinks(this);
    private final NavigationActionControls actions = new NavigationActionControls(this);

    /** Retains a world-scoped source and captures fresh costs when each request starts planning.
     * Existing routes are unchanged. Hosts provide observations and advance the source clock and
     * world generation. Closing the source wrapper does not invalidate the engine's ownership.
     * @param congestion initialized source, or null to detach
     * @return this engine
     */
    public NavigationEngine congestion(Congestion congestion) {
        return withBorrowedHandle(engine -> {
            if (congestion == null)
                nativeFunctions().engineCoordination().engineSetCongestion(engine, MemorySegment.NULL);
            else
                congestion.borrow(nativeFunctions(), source -> {
                    nativeFunctions().engineCoordination().engineSetCongestion(engine, source);
                    return null;
                });
            return this;
        });
    }

    /** Collects observed live agents and attaches the resulting native traffic snapshot.
     * Call once per frame after observing every agent. Unobserved and destroyed agents are absent.
     * @param source world-scoped source, initialized atomically by this call
     * @param stamp authoritative world identity and generation
     * @param seconds absolute simulation time
     * @param padding additional influence around each agent radius
     * @param pressure added traversal cost per world unit and agent
     * @return this engine
     */
    public NavigationEngine collectCongestion(
            Congestion source, TrajectoryConstraintStamp stamp, double seconds, float padding, float pressure) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(stamp);
        return withBorrowedHandle(engine -> source.borrow(nativeFunctions(), congestion -> {
            nativeFunctions()
                    .engineCoordination()
                    .engineCollectCongestion(
                            engine,
                            congestion,
                            stamp.domain(),
                            stamp.source(),
                            stamp.revision(),
                            seconds,
                            padding,
                            pressure);
            return this;
        }));
    }

    /** Returns controls for host-executed native actions.
     * @return external action registration facade owned by this engine
     */
    public NavigationActionControls actions() {
        return actions;
    }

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

    /** Configures and creates an agent in one call, using existing profile/movement validation.
     * The callback must only configure its setup. If it throws, this call creates no agent.
     * @param configure synchronous configuration callback
     * @return owned native agent
     */
    public NavigationEngineAgent agent(Consumer<NavigationAgentSetup> configure) {
        NavigationAgentSetup setup = new NavigationAgentSetup();
        Objects.requireNonNull(configure, "configure").accept(setup);
        var agent = createAgent(setup.snapshot(), setup.movement(), setup.observation());
        try {
            agent.traffic(setup.traffic());
            setup.attachRouting(agent);
            if (setup.reservationExecution() != null) agent.reservations(setup.reservationExecution());
            return agent;
        } catch (RuntimeException | Error failure) {
            agent.close();
            throw failure;
        }
    }

    /** Creates an agent with the existing SDK defaults.
     * @return owned native agent
     */
    public NavigationEngineAgent agent() {
        return createAgent(AgentProfile.defaults(), MovementControllerConfig.defaults());
    }

    /** Configures and publishes a connection without a separate build/add step.
     * The callback must only configure its setup, not mutate the engine itself.
     * @param from source region
     * @param to destination region
     * @param configure synchronous connection configuration
     * @return nonzero transition identifier
     */
    public long connect(NavigationRegion from, NavigationRegion to, Consumer<NavigationLinkSetup> configure) {
        NavigationLinkBuilder setup = links.between(from, to);
        Objects.requireNonNull(configure, "configure").accept(setup);
        return setup.add();
    }

    /**
     * Invalidates cached paths touching host geometry that changed in these bounds.
     * A change intersecting a registered region also cancels unpublished native queries
     * conservatively because they have no corridor yet. Their destinations are retained;
     * the next agent update schedules a replacement. Existing request observers stay cancelled.
     *
     * @param changedBounds authoritative world-space changed area
     */
    public void notifyChanged(Bounds3 changedBounds) {
        Objects.requireNonNull(changedBounds, "changedBounds");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment bounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            NativeGeometry.writeBounds(bounds, 0, changedBounds);
            nativeFunctions().engineWorld().engineNotifyChanged(handle(), bounds);
        }
    }

    /**
     * Returns scheduling, automatic-repath and managed-cache counters.
     *
     * @return immutable native runtime counters
     */
    public NavigationEngineRuntimeStats runtimeStats() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment stats = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_RUNTIME_STATS);
            nativeFunctions().engine().engineRuntimeStats(handle(), stats);
            return new NavigationEngineRuntimeStats(
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.QUEUED_JOBS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.RUNNING_JOBS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.SUBMITTED_JOBS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.COMPLETED_JOBS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.CANCELLED_JOBS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.AUTOMATIC_REPATHS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.LOCAL_INVALIDATIONS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.CACHED_PATHS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.CACHE_HITS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.CACHE_MISSES),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.CACHE_EVICTIONS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.CACHE_INVALIDATIONS),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.CACHE_RETAINED_BYTES),
                    stats.get(JAVA_LONG, NativeAbi.EngineRuntimeStats.RETAINED_PAYLOAD_BYTES));
        }
    }

    /**
     * Feeds one moving-object observation to native stationary-obstacle promotion.
     * Volume preparation failures preserve the previous occupancy and observation state.
     * Unchanged observations retain Volume revisions; Ground rebuilding is scheduled separately
     * after the native commit and may fail independently.
     *
     * @param observation authoritative host observation
     * @return current promotion lifecycle state
     */
    public TemporaryObstacleState observeTemporaryObstacle(TemporaryObstacleObservation observation) {
        Objects.requireNonNull(observation, "observation");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeObservation =
                    NativeStructures.structure(arena, NativeAbi.Size.TEMPORARY_OBSTACLE_OBSERVATION);
            nativeObservation.set(JAVA_LONG, NativeAbi.TemporaryObstacleObservation.ID, observation.id());
            NativeGeometry.writeBounds(
                    nativeObservation, NativeAbi.TemporaryObstacleObservation.BOUNDS, observation.bounds());
            nativeObservation.set(JAVA_FLOAT, NativeAbi.TemporaryObstacleObservation.SPEED, observation.speed());
            nativeObservation.set(
                    JAVA_FLOAT, NativeAbi.TemporaryObstacleObservation.DELTA_SECONDS, observation.deltaSeconds());
            nativeObservation.set(
                    JAVA_INT, NativeAbi.TemporaryObstacleObservation.ENABLED, observation.enabled() ? 1 : 0);
            MemorySegment output = arena.allocate(JAVA_INT);
            return TemporaryObstacleState.fromNative(nativeFunctions()
                    .engineWorld()
                    .engineObserveTemporaryObstacle(handle(), nativeObservation, output));
        }
    }

    /**
     * Removes a previously observed temporary obstacle.
     *
     * @param obstacleId stable nonzero host identity
     */
    public void removeTemporaryObstacle(long obstacleId) {
        if (obstacleId == 0L) {
            throw new IllegalArgumentException("obstacleId must be non-zero");
        }
        nativeFunctions().engineWorld().engineRemoveTemporaryObstacle(handle(), obstacleId);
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
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_REGION_INFO);
            nativeFunctions().engineWorld().engineAddVolume(handle(), handleOf(volume), result);
            return readRegion(result);
        }
    }

    /** Registers a host provider and retains its callbacks independently of its Java handle.
     * @param provider owner from this SDK instance
     * @return engine region
     */
    public NavigationRegion addProvider(NavigationProvider provider) {
        Objects.requireNonNull(provider);
        try (Arena arena = Arena.ofConfined()) {
            var result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_REGION_INFO);
            return withBorrowedHandle(owner -> {
                nativeFunctions().engineWorld().engineAddProvider(owner, handleOf(provider), result);
                return readRegion(result);
            });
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
            MemorySegment settings = NativeStructures.structure(arena, NativeAbi.Size.VOLUME_CONFIG);
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_REGION_INFO);
            NativeVolumeCodec.writeVolumeConfig(settings, config);
            nativeFunctions()
                    .engineWorld()
                    .engineBuildVolume(handle(), triangles, geometry.triangleCount(), settings, result);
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
            MemorySegment settings = NativeStructures.structure(arena, NativeAbi.Size.SURFACE_SETTINGS);
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_REGION_INFO);
            NativeSurfaceCodec.writeSurfaceConfig(settings, config);
            nativeFunctions()
                    .engineWorld()
                    .engineBuildSurface(handle(), triangles, geometry.triangleCount(), settings, result);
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
        return publishGround(geometry, bounds, config, null);
    }

    /** Replaces one monolithic Ground region atomically through its native owner.
     * @param region live monolithic region belonging to this engine
     * @param geometry replacement triangle geometry
     * @param bounds unchanged logical rasterization bounds
     * @param config complete replacement build policy
     * @return metadata carrying the same region handle
     */
    public NavigationRegion replaceGround(
            NavigationRegion region, TriangleMesh geometry, Bounds3 bounds, GroundNavigationConfig config) {
        Objects.requireNonNull(region, "region");
        requireOwned(region);
        return publishGround(geometry, bounds, config, region);
    }

    // Shared input transport; a present replacement selects the existing native replace command.
    // Neither conversion nor a refused native publication changes an already registered region.
    private NavigationRegion publishGround(
            TriangleMesh geometry, Bounds3 bounds, GroundNavigationConfig config, NavigationRegion replacement) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(bounds, "bounds");
        Objects.requireNonNull(config, "config");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = writeTriangles(arena, geometry);
            MemorySegment nativeBounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            MemorySegment settings = NativeStructures.structure(arena, NativeAbi.Size.GROUND_SETTINGS);
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_REGION_INFO);
            NativeGeometry.writeBounds(nativeBounds, 0, bounds);
            NativeGroundCodec.writeGroundConfig(settings, config);
            if (replacement == null) {
                nativeFunctions()
                        .engineWorld()
                        .engineBuildGround(
                                handle(), triangles, geometry.triangleCount(), nativeBounds, settings, result);
            } else {
                nativeFunctions()
                        .engineWorld()
                        .engineReplaceGround(
                                handle(),
                                writeRegionHandle(arena, replacement),
                                triangles,
                                geometry.triangleCount(),
                                nativeBounds,
                                settings,
                                result);
            }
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
        return buildGroundStream(geometry, bounds, groundConfig, streamingConfig, GroundLodPolicy.defaults());
    }

    /** Builds every overlapping Ground level in one native transaction.
     * @param geometry shared initial geometry
     * @param bounds authoritative extent
     * @param levels non-empty complete per-level policies
     * @return independently addressable streams, all published or none
     * @throws GroundLodBuildException native failure with phase and level diagnostics
     */
    public List<GroundStream> buildGroundLod(TriangleMesh geometry, Bounds3 bounds, List<GroundLodLevel> levels) {
        return GroundLodTransport.build(this, nativeFunctions(), handle(), geometry, bounds, levels);
    }

    GroundStream buildGroundStream(
            TriangleMesh geometry,
            Bounds3 bounds,
            GroundNavigationConfig groundConfig,
            GroundStreamingConfig streamingConfig,
            GroundLodPolicy lodPolicy) {
        Objects.requireNonNull(geometry, "geometry");
        Objects.requireNonNull(bounds, "bounds");
        Objects.requireNonNull(groundConfig, "groundConfig");
        Objects.requireNonNull(streamingConfig, "streamingConfig");
        Objects.requireNonNull(lodPolicy, "lodPolicy");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment triangles = writeTriangles(arena, geometry);
            MemorySegment nativeBounds = arena.allocate(NativeAbi.Size.AABB, Float.BYTES);
            MemorySegment groundSettings = NativeStructures.structure(arena, NativeAbi.Size.GROUND_SETTINGS);
            MemorySegment streamingSettings =
                    NativeStructures.structure(arena, NativeAbi.Size.GROUND_STREAMING_SETTINGS);
            MemorySegment outputRegion = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_REGION_INFO);
            MemorySegment outputUpdate = NativeStructures.structure(arena, NativeAbi.Size.GROUND_STREAMING_UPDATE);
            NativeGeometry.writeBounds(nativeBounds, 0, bounds);
            NativeGroundCodec.writeGroundConfig(groundSettings, groundConfig);
            NativeGroundCodec.writeGroundStreamingConfig(streamingSettings, streamingConfig, lodPolicy);
            nativeFunctions()
                    .engineWorld()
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
                    NativeGroundCodec.readGroundStreamingUpdate(outputUpdate));
        }
    }

    /**
     * Polls published Ground resolution and refinement without waiting for a background job.
     *
     * @param region persistent Ground region owned by this engine
     * @return current native snapshot, including refinement failures without throwing for them
     */
    public GroundStreamingState groundStreamState(NavigationRegion region) {
        Objects.requireNonNull(region, "region");
        requireOwned(region);
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment output = NativeStructures.structure(arena, NativeAbi.Size.GROUND_STREAMING_STATE);
            nativeFunctions()
                    .engineWorld()
                    .engineGetGroundStreamState(handle(), writeRegionHandle(arena, region), output);
            return NativeGroundCodec.readGroundStreamingState(output);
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
            MemorySegment groundSettings = NativeStructures.structure(arena, NativeAbi.Size.GROUND_SETTINGS);
            MemorySegment streamingSettings =
                    NativeStructures.structure(arena, NativeAbi.Size.GROUND_STREAMING_SETTINGS);
            MemorySegment outputUpdate = NativeStructures.structure(arena, NativeAbi.Size.GROUND_STREAMING_UPDATE);
            NativeGeometry.writeBounds(nativeBounds, 0, bounds);
            NativeGroundCodec.writeGroundConfig(groundSettings, groundConfig);
            NativeGroundCodec.writeGroundStreamingConfig(streamingSettings, streamingConfig);
            nativeFunctions()
                    .engineWorld()
                    .engineSynchronizeGroundStream(
                            handle(),
                            writeRegionHandle(arena, region),
                            triangles,
                            geometry.triangleCount(),
                            nativeBounds,
                            groundSettings,
                            streamingSettings,
                            outputUpdate);
            return NativeGroundCodec.readGroundStreamingUpdate(outputUpdate);
        }
    }

    /**
     * Removes a registered region and invalidates its generation.
     * Graph publication needs temporary metadata headroom; allocation failure is reported
     * as a native OUT_OF_MEMORY error.
     *
     * @param region region previously returned by this engine
     */
    public void removeRegion(NavigationRegion region) {
        Objects.requireNonNull(region, "region");
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions().engineWorld().engineRemoveRegion(handle(), writeRegionHandle(arena, region));
        }
    }

    /**
     * Adds one exceptional/manual connection; adjacent compatible regions connect automatically.
     *
     * @param link structurally valid descriptor; this entry point does not certify collision
     * @return nonzero native transition identifier
     */
    public long connect(NavigationLink link) {
        return connectImpl(link, null, 0.0F);
    }

    /** Validates and publishes an exact guided rail through the native kernel.
     * Callback exceptions are rethrown after returning from native; nothing is published on failure.
     * Closing this engine from a callback is rejected. The oracle is not retained.
     * @param link complete guided descriptor
     * @param collision whole-segment collision snapshot; unknown space must be rejected
     * @param radius spherical agent clearance, finite and nonnegative
     * @return nonzero committed transition identifier
     */
    public long connectGuided(NavigationLink link, TrajectoryConstraint collision, float radius) {
        return connectImpl(link, Objects.requireNonNull(collision, "collision"), radius);
    }

    private long connectImpl(NavigationLink link, TrajectoryConstraint collision, float radius) {
        Objects.requireNonNull(link, "link");
        requireOwned(link.from());
        requireOwned(link.to());
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment connection = NativeStructures.structure(arena, NativeAbi.Size.NAVIGATION_CONNECTION);
            MemorySegment output = arena.allocate(JAVA_LONG);
            NativeLinkCodec.writeNavigationLink(arena, connection, link);
            if (collision == null) {
                nativeFunctions().engineWorld().engineConnectRegions(handle(), connection, output);
            } else {
                withBorrowedHandle(current ->
                        NativeTrajectoryConstraint.execute(nativeFunctions(), arena, collision, descriptor -> {
                            nativeFunctions()
                                    .engineWorld()
                                    .engineConnectGuidedRegions(current, connection, descriptor, radius, output);
                            return null;
                        }));
            }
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
        return createAgent(agent, movement, NavigationObservationConfig.defaults());
    }
    /** Creates an agent with an explicit observation/execution policy.
     * @param agent physical footprint and allowed domains/actions
     * @param movement movement and arrival tolerances
     * @param observation host observation and deviation recovery policy
     * @return registered agent owned by this engine */
    public NavigationEngineAgent createAgent(
            AgentProfile agent, MovementControllerConfig movement, NavigationObservationConfig observation) {
        Objects.requireNonNull(observation, "observation");
        Objects.requireNonNull(agent, "agent");
        Objects.requireNonNull(movement, "movement");
        try (NativeSmoothingStrategy strategy = new NativeSmoothingStrategy(
                        nativeFunctions(), movement.motionPlan().smoothing());
                Arena arena = Arena.ofConfined()) {
            MemorySegment nativeAgent = NativeStructures.structure(arena, NativeAbi.Size.AGENT_PROFILE);
            MemorySegment nativeMovement = NativeStructures.structure(arena, NativeAbi.Size.CONTROLLER_CONFIG);
            MemorySegment output = arena.allocate(NativeAbi.Size.ENGINE_HANDLE, Integer.BYTES);
            NativeAgentProfileCodec.writeAgentProfile(arena, nativeAgent, agent);
            NativeControllerCodec.writeControllerConfig(nativeMovement, movement);
            strategy.attachController(nativeMovement);
            if (observation.equals(NavigationObservationConfig.defaults())) {
                nativeFunctions().engineAgents().engineAgentCreate(handle(), nativeAgent, nativeMovement, output);
            } else {
                var nativeObservation = arena.allocate(NativeAbi.ObservationSettings.SIZE, Integer.BYTES);
                nativeObservation.set(
                        JAVA_INT, NativeAbi.ObservationSettings.STRUCT_SIZE, NativeAbi.ObservationSettings.SIZE);
                nativeObservation.set(JAVA_INT, NativeAbi.ObservationSettings.STRUCT_VERSION, 1);
                nativeObservation.set(
                        JAVA_INT, NativeAbi.ObservationSettings.NO_LOCOMOTION, observation.noLocomotion() ? 1 : 0);
                nativeObservation.set(
                        JAVA_INT,
                        NativeAbi.ObservationSettings.REPLAN_ON_DEVIATION,
                        observation.replanOnDeviation() ? 1 : 0);
                nativeObservation.set(
                        JAVA_FLOAT, NativeAbi.ObservationSettings.MAXIMUM_DEVIATION, observation.maximumDeviation());
                nativeObservation.set(
                        JAVA_FLOAT,
                        NativeAbi.ObservationSettings.REPLAN_INTERVAL_SECONDS,
                        observation.replanIntervalSeconds());
                nativeFunctions()
                        .engineAgents()
                        .engineAgentCreateConfigured(handle(), nativeAgent, nativeMovement, nativeObservation, output);
            }
            return new NavigationEngineAgent(
                    this,
                    output.get(JAVA_INT, NativeAbi.EngineHandle.INDEX),
                    output.get(JAVA_INT, NativeAbi.EngineHandle.GENERATION));
        }
    }

    /**
     * Reads the actual registered provider declaration.
     * @param region region owned by this engine
     * @return capabilities, including unknown declarations from custom providers
     */
    public QueryCapabilities queryCapabilities(NavigationRegion region) {
        Objects.requireNonNull(region, "region");
        return NativeQueryCapabilities.read((output, arena) -> nativeFunctions()
                .engineQueries()
                .engineQueryCapabilities(handle(), writeRegionHandle(arena, region), output));
    }

    /**
     * Inspects any supported region through the common native provider contract.
     * @param region region owned by this engine
     * @param config layer selection and output budget
     * @return Java-owned snapshot with explicit capabilities
     */
    public NavigationInspection inspect(NavigationRegion region, InspectionConfig config) {
        Objects.requireNonNull(region, "region");
        return NativeInspection.capture(
                nativeFunctions(),
                Objects.requireNonNull(config, "config"),
                (request, arena) -> nativeFunctions()
                        .engineQueries()
                        .engineInspect(handle(), writeRegionHandle(arena, region), request, arena));
    }

    /**
     * Inspects a region using the shared configuration callback.
     * @param region region owned by this engine
     * @param configure layer selection and output budget
     * @return Java-owned native evidence
     */
    public NavigationInspection inspect(NavigationRegion region, Consumer<InspectionSetup> configure) {
        return inspect(region, InspectionConfig.configure(configure));
    }

    /**
     * Inspects a region with the native default limits.
     * @param region region owned by this engine
     * @return Java-owned native evidence
     */
    public NavigationInspection inspect(NavigationRegion region) {
        return inspect(region, InspectionConfig.defaults());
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
            MemorySegment snapshot = nativeFunctions()
                    .engineWorld()
                    .engineGroundDebug(handle(), writeRegionHandle(arena, region), arena);
            try {
                return NativeGroundDebug.read(nativeFunctions(), snapshot, arena);
            } finally {
                nativeFunctions().ground().groundDebugDestroy(snapshot);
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
            MemorySegment info = NativeStructures.structure(arena, NativeAbi.Size.GROUND_INFO);
            nativeFunctions().engineWorld().engineGroundInfo(handle(), writeRegionHandle(arena, region), info);
            return NativeGroundInfo.read(info);
        }
    }

    NavigationEngineStart navigate(int index, int generation, Vec3 currentPosition, Vec3 destination) {
        Objects.requireNonNull(currentPosition, "currentPosition");
        Objects.requireNonNull(destination, "destination");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment current = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            MemorySegment goal = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_START_INFO);
            NativeGeometry.writeVec3(current, 0, currentPosition);
            NativeGeometry.writeVec3(goal, 0, destination);
            nativeFunctions()
                    .engineQueries()
                    .engineNavigate(handle(), writeHandle(arena, index, generation), current, goal, result);
            return new NavigationEngineStart(
                    result.get(JAVA_LONG, NativeAbi.EngineStartInfo.REQUEST_ID),
                    NativeStatus.fromNative(result.get(JAVA_INT, NativeAbi.EngineStartInfo.PATH_STATUS)));
        }
    }

    NavigationEngineRequest navigateAsync(int index, int generation, Vec3 currentPosition, Vec3 destination) {
        Objects.requireNonNull(currentPosition, "currentPosition");
        Objects.requireNonNull(destination, "destination");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment current = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            MemorySegment goal = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            NativeGeometry.writeVec3(current, 0, currentPosition);
            NativeGeometry.writeVec3(goal, 0, destination);
            return new NavigationEngineRequest(
                    nativeFunctions(),
                    nativeFunctions()
                            .engineQueries()
                            .engineNavigateAsync(
                                    handle(), writeHandle(arena, index, generation), current, goal, arena));
        }
    }

    NavigationEngineStart navigateThrough(int index, int generation, Vec3 currentPosition, List<Vec3> destinations) {
        Objects.requireNonNull(currentPosition, "currentPosition");
        Objects.requireNonNull(destinations, "destinations");
        if (destinations.isEmpty() || destinations.stream().anyMatch(Objects::isNull)) {
            throw new IllegalArgumentException("destinations must be non-empty and contain no null");
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment current = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            MemorySegment nativeDestinations =
                    arena.allocate((long) destinations.size() * NativeAbi.Size.VEC3, Float.BYTES);
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_START_INFO);
            NativeGeometry.writeVec3(current, 0, currentPosition);
            for (int indexValue = 0; indexValue < destinations.size(); ++indexValue) {
                NativeGeometry.writeVec3(
                        nativeDestinations, (long) indexValue * NativeAbi.Size.VEC3, destinations.get(indexValue));
            }
            nativeFunctions()
                    .engineQueries()
                    .engineNavigateThrough(
                            handle(),
                            writeHandle(arena, index, generation),
                            current,
                            nativeDestinations,
                            destinations.size(),
                            result);
            return new NavigationEngineStart(
                    result.get(JAVA_LONG, NativeAbi.EngineStartInfo.REQUEST_ID),
                    NativeStatus.fromNative(result.get(JAVA_INT, NativeAbi.EngineStartInfo.PATH_STATUS)));
        }
    }

    void appendDestination(int index, int generation, Vec3 destination) {
        Objects.requireNonNull(destination, "destination");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeDestination = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
            NativeGeometry.writeVec3(nativeDestination, 0, destination);
            nativeFunctions()
                    .engineQueries()
                    .engineAppendDestination(handle(), writeHandle(arena, index, generation), nativeDestination);
        }
    }

    NavigationEngineStart navigate(int index, int generation, PathQuery query) {
        return NativeQueries.execute(nativeFunctions(), query, (nativeQuery, arena) -> {
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_START_INFO);
            nativeFunctions()
                    .engineQueries()
                    .engineNavigateQuery(handle(), writeHandle(arena, index, generation), nativeQuery, result);
            return new NavigationEngineStart(
                    result.get(JAVA_LONG, NativeAbi.EngineStartInfo.REQUEST_ID),
                    NativeStatus.fromNative(result.get(JAVA_INT, NativeAbi.EngineStartInfo.PATH_STATUS)));
        });
    }

    void incremental(int index, int generation, DomainRoutes routes) {
        withBorrowedHandle(engine -> {
            try (var arena = Arena.ofConfined()) {
                nativeFunctions()
                        .engineWorld()
                        .engineSetDomainRoutes(
                                engine,
                                writeHandle(arena, index, generation),
                                routes == null ? MemorySegment.NULL : handleOf(routes));
                return null;
            }
        });
    }

    void incremental(int index, int generation, IncrementalConfig config, boolean flow) {
        try (var routes = DomainRoutes.create(nativeFunctions(), config, flow)) {
            incremental(index, generation, routes);
        }
    }

    void reservations(int index, int generation, ReservationExecution execution) {
        withBorrowedHandle(engine -> {
            try (var arena = Arena.ofConfined()) {
                var agent = writeHandle(arena, index, generation);
                if (execution == null) {
                    nativeFunctions()
                            .engineCoordination()
                            .engineSetReservationExecution(
                                    engine, agent, MemorySegment.NULL, 0, 0, 0, MemorySegment.NULL);
                } else {
                    var offset = arena.allocate(NativeAbi.Size.VEC3, Float.BYTES);
                    NativeGeometry.writeVec3(offset, 0, execution.centerOffset());
                    execution.table().borrow(nativeFunctions(), table -> {
                        nativeFunctions()
                                .engineCoordination()
                                .engineSetReservationExecution(
                                        engine,
                                        agent,
                                        table,
                                        execution.revision(),
                                        execution.identity(),
                                        execution.radius(),
                                        offset);
                        return null;
                    });
                }
                return null;
            }
        });
    }

    void braking(int index, int generation, boolean value) {
        withBorrowedHandle(engine -> {
            try (var arena = Arena.ofConfined()) {
                nativeFunctions().engineAgents().engineSetBraking(engine, writeHandle(arena, index, generation), value);
                return null;
            }
        });
    }

    void traffic(int index, int generation, TrafficConfig config) {
        withBorrowedHandle(engine -> {
            try (var arena = Arena.ofConfined()) {
                nativeFunctions()
                        .engineCoordination()
                        .engineSetTraffic(
                                engine, writeHandle(arena, index, generation), NativeTraffic.write(arena, config));
                return null;
            }
        });
    }

    TrafficResult trafficStatus(int index, int generation) {
        return withBorrowedHandle(engine -> {
            try (var arena = Arena.ofConfined()) {
                var info = NativeStructures.structure(arena, NativeAbi.TrafficInfo.SIZE);
                nativeFunctions()
                        .engineCoordination()
                        .engineGetTraffic(engine, writeHandle(arena, index, generation), info);
                return NativeTraffic.read(info);
            }
        });
    }

    ReservationConflict reservationExecutionStatus(int index, int generation) {
        return withBorrowedHandle(engine -> {
            try (var arena = Arena.ofConfined()) {
                var output = NativeStructures.structure(arena, NativeAbi.ReservationConflict.SIZE);
                nativeFunctions()
                        .engineCoordination()
                        .engineReservationExecutionStatus(engine, writeHandle(arena, index, generation), output);
                return readConflict(output);
            }
        });
    }

    /** Replaces a complete group atomically from actual host states at the table clock.
     * Failure preserves schedules and retained controllers; success resumes recoverable agents.
     * Serialize world edits, table updates and movement with this call. Pure action
     * predictors on observations enable composite kinematic routes; physical models support continuous routes. A conflict requires physical braking or replanning by the host.
     * @param table initialized table already attached to all observed agents
     * @param observations complete recovery group
     * @param config bounded integration and storage limits
     * @return publication outcome and diagnostic previews */
    public ReservationRecovery recoverReservations(
            Reservations table, List<NavigationReservationObservation> observations, ReservationRecoveryConfig config) {
        return reconcileReservations(table, observations, config, false, List.of());
    }

    /** Requeries retained destinations and request policies, then atomically replaces routes,
     * controllers and schedules. Failure preserves the previous group. Pure predictors on
     * observations support external actions before engagement; running actions cannot be
     * replaced. Serialize world edits, clock updates and observations.
     * @param table table attached to all observations
     * @param observations complete observed group
     * @param config bounded integration and storage options
     * @return atomic replanning outcome */
    public ReservationRecovery replanReservations(
            Reservations table, List<NavigationReservationObservation> observations, ReservationRecoveryConfig config) {
        return reconcileReservations(table, observations, config, true, List.of());
    }

    /** Replans a reserved group with fluent configuration.
     * @param table attached table
     * @param observations actual host states
     * @param configure bounded preview and scheduling options
     * @return atomic replanning outcome */
    public ReservationRecovery replanReservations(
            Reservations table,
            List<NavigationReservationObservation> observations,
            Consumer<ReservationRecoverySetup> configure) {
        return replanReservations(table, observations, ReservationRecoveryConfig.configure(configure));
    }

    /** Starts or replaces destinations, fine routes and schedules for a complete reserved group.
     * Queued waypoints are replaced only on success. Idle bound agents are accepted. Each
     * destination corresponds to the observation at the same index; profiles and policies remain
     * agent-specific. Failure preserves every previous route, queue and request identity.
     * @param table table already attached to all agents
     * @param observations actual physical states
     * @param destinations new goals in observation order
     * @param config bounded preview and scheduling limits
     * @return atomic admission outcome */
    public ReservationRecovery navigateReservations(
            Reservations table,
            List<NavigationReservationObservation> observations,
            List<Vec3> destinations,
            ReservationRecoveryConfig config) {
        var goals = List.copyOf(destinations);
        if (goals.isEmpty()) throw new IllegalArgumentException("group destinations are required");
        return reconcileReservations(table, observations, config, true, goals);
    }

    /** Starts a reserved group with fluent scheduling configuration.
     * @param table attached table
     * @param observations observed group
     * @param destinations new goals in observation order
     * @param configure preview and scheduling options
     * @return atomic admission outcome */
    public ReservationRecovery navigateReservations(
            Reservations table,
            List<NavigationReservationObservation> observations,
            List<Vec3> destinations,
            Consumer<ReservationRecoverySetup> configure) {
        return navigateReservations(table, observations, destinations, ReservationRecoveryConfig.configure(configure));
    }

    /** Assigns reachable formation targets and atomically publishes the group's fine paths
     * and schedules. Uses each agent's profile and retained query/controller policies. Requires
     * continuous kinematic execution and a reservation table bound to every agent.
     * Custom slots are in world space; pass an empty list for a generated layout.
     * Failure preserves the previous group. A successful matching alone does not imply admission.
     * @param table attached initialized table
     * @param observations complete group in stable input order
     * @param frame origin and orientation for generated targets
     * @param formation bounded layout and matching options
     * @param slots custom target candidates, or empty for generated layouts
     * @param recovery bounded physical preview and scheduling options
     * @return matching and atomic admission outcomes
     */
    public FormationExecution navigateFormation(
            Reservations table,
            List<NavigationReservationObservation> observations,
            NavigationTransform frame,
            FormationConfig formation,
            List<FormationSlot> slots,
            ReservationRecoveryConfig recovery) {
        Objects.requireNonNull(table);
        Objects.requireNonNull(frame);
        Objects.requireNonNull(formation);
        Objects.requireNonNull(recovery);
        var group = List.copyOf(observations);
        var targets = List.copyOf(slots);
        if (group.isEmpty()
                || group.size() > formation.maximumAgents()
                || group.size() > recovery.maximumAgents()
                || targets.size() > formation.maximumSlots())
            throw new IllegalArgumentException("invalid formation group or target count");
        return withRecoveryGroup(table, group, (engine, source) -> {
            try (var actions = new NativeDrivenActions(nativeFunctions());
                    var arena = Arena.ofShared()) {
                return NativeFormationExecution.navigate(
                        nativeFunctions(),
                        engine,
                        source,
                        recoveryObservations(arena, actions, group, true),
                        group.size(),
                        frame,
                        formation,
                        targets,
                        recovery,
                        group.stream()
                                .map(NavigationReservationObservation::actionPrediction)
                                .toList());
            }
        });
    }
    /** Assigns and starts a formation using fluent configuration.
     * @param table attached initialized table
     * @param observations complete observed group
     * @param frame generated layout frame
     * @param formation layout and matching configuration
     * @param slots optional custom world-space targets
     * @param recovery physical preview and scheduling configuration
     * @return matching and admission outcomes
     */
    public FormationExecution navigateFormation(
            Reservations table,
            List<NavigationReservationObservation> observations,
            NavigationTransform frame,
            Consumer<FormationSetup> formation,
            List<FormationSlot> slots,
            Consumer<ReservationRecoverySetup> recovery) {
        return navigateFormation(
                table,
                observations,
                frame,
                FormationConfig.configure(formation),
                slots,
                ReservationRecoveryConfig.configure(recovery));
    }

    /** Compares complete reserved routes against one captured traffic state and publishes
     * only a sufficiently better, conflict-free group. Interval and cooldown use the table clock.
     * Both forecasts include departure waits and use the same observations and fixed step.
     * Requires continuous kinematic routes and serialized world/clock/observation updates.
     * @param table attached initialized table
     * @param observations complete group of actual states
     * @param traffic hysteresis and forecast limits
     * @param recovery scheduling limits; time step must match the traffic forecast
     * @return decision and both diagnostic previews
     */
    public ReservedTrafficResult reconsiderReservations(
            Reservations table,
            List<NavigationReservationObservation> observations,
            TrafficConfig traffic,
            ReservationRecoveryConfig recovery) {
        Objects.requireNonNull(table);
        Objects.requireNonNull(traffic);
        Objects.requireNonNull(recovery);
        var group = List.copyOf(observations);
        if (group.isEmpty() || group.size() > recovery.maximumAgents())
            throw new IllegalArgumentException("invalid traffic group size");
        return withRecoveryGroup(table, group, (engine, source) -> {
            try (var actions = new NativeDrivenActions(nativeFunctions());
                    var arena = Arena.ofShared()) {
                return NativeReservedTraffic.reconsider(
                        nativeFunctions(),
                        engine,
                        source,
                        recoveryObservations(arena, actions, group, true),
                        group.size(),
                        traffic,
                        recovery,
                        group.stream()
                                .map(NavigationReservationObservation::actionPrediction)
                                .toList());
            }
        });
    }

    /** Reconsiders a reserved group with fluent configuration.
     * @param table attached initialized table
     * @param observations actual physical states
     * @param traffic traffic and hysteresis configuration
     * @param recovery scheduling configuration with matching fixed step
     * @return collective publication decision and previews
     */
    public ReservedTrafficResult reconsiderReservations(
            Reservations table,
            List<NavigationReservationObservation> observations,
            Consumer<TrafficSetup> traffic,
            Consumer<ReservationRecoverySetup> recovery) {
        return reconsiderReservations(
                table, observations, TrafficConfig.configure(traffic), ReservationRecoveryConfig.configure(recovery));
    }

    /** Prepares native fine-route alternatives and atomically installs the selected physical group.
     * Alternatives preserve individual profiles, destination and observations. This searches a
     * finite generated catalog; refusal preserves requests and reservations.
     * @param table attached table
     * @param observations coherent actual group state
     * @param destinations one destination per observation
     * @param routes native route generation limits
     * @param recovery physical forecast and CBS limits
     * @return selected routes, forecasts and measured native work */
    public ReservationCatalogResult navigateReservationCatalog(
            Reservations table,
            List<NavigationReservationObservation> observations,
            List<Vec3> destinations,
            ReservationRouteCatalogConfig routes,
            ReservationRecoveryConfig recovery) {
        var goals = List.copyOf(destinations);
        if (goals.isEmpty()) throw new IllegalArgumentException("catalog destinations required");
        return reservationCatalog(table, observations, goals, routes, recovery);
    }
    /** Recalculates a finite native catalog toward the currently retained group destinations.
     * @param table attached table
     * @param observations coherent actual group state
     * @param routes native route generation limits
     * @param recovery physical forecast and CBS limits
     * @return atomic selection and native work */
    public ReservationCatalogResult replanReservationCatalog(
            Reservations table,
            List<NavigationReservationObservation> observations,
            ReservationRouteCatalogConfig routes,
            ReservationRecoveryConfig recovery) {
        return reservationCatalog(table, observations, List.of(), routes, recovery);
    }
    /** Configures native generation and admission fluently.
     * @param table attached table
     * @param observations coherent actual group state
     * @param destinations one goal per observation
     * @param routes route catalog configuration
     * @param recovery scheduling configuration
     * @return atomic selected group */
    public ReservationCatalogResult navigateReservationCatalog(
            Reservations table,
            List<NavigationReservationObservation> observations,
            List<Vec3> destinations,
            Consumer<ReservationRouteCatalogSetup> routes,
            Consumer<ReservationRecoverySetup> recovery) {
        return navigateReservationCatalog(
                table,
                observations,
                destinations,
                ReservationRouteCatalogConfig.configure(routes),
                ReservationRecoveryConfig.configure(recovery));
    }
    /** Configures a native catalog replan fluently.
     * @param table attached table
     * @param observations coherent actual group state
     * @param routes route catalog configuration
     * @param recovery scheduling configuration
     * @return atomic selected group */
    public ReservationCatalogResult replanReservationCatalog(
            Reservations table,
            List<NavigationReservationObservation> observations,
            Consumer<ReservationRouteCatalogSetup> routes,
            Consumer<ReservationRecoverySetup> recovery) {
        return replanReservationCatalog(
                table,
                observations,
                ReservationRouteCatalogConfig.configure(routes),
                ReservationRecoveryConfig.configure(recovery));
    }

    private ReservationCatalogResult reservationCatalog(
            Reservations table,
            List<NavigationReservationObservation> observations,
            List<Vec3> destinations,
            ReservationRouteCatalogConfig routes,
            ReservationRecoveryConfig recovery) {
        Objects.requireNonNull(table);
        Objects.requireNonNull(routes);
        Objects.requireNonNull(recovery);
        var group = List.copyOf(observations);
        if (group.isEmpty()
                || group.size() > recovery.maximumAgents()
                || (!destinations.isEmpty() && destinations.size() != group.size()))
            throw new IllegalArgumentException("invalid route catalog group");
        return withRecoveryGroup(table, group, (engine, source) -> {
            try (var actions = new NativeDrivenActions(nativeFunctions());
                    var arena = Arena.ofShared()) {
                var input = recoveryObservations(arena, actions, group, true);
                var goals = MemorySegment.NULL;
                if (!destinations.isEmpty()) {
                    goals = arena.allocate(
                            Math.multiplyExact((long) destinations.size(), NativeAbi.Size.VEC3), Float.BYTES);
                    for (int i = 0; i < destinations.size(); ++i)
                        NativeGeometry.writeVec3(goals, (long) i * NativeAbi.Size.VEC3, destinations.get(i));
                }
                return NativeReservationCatalog.engine(
                        nativeFunctions(),
                        engine,
                        source,
                        input.storage(),
                        group.stream()
                                .map(NavigationReservationObservation::actionPrediction)
                                .toList(),
                        goals,
                        routes,
                        recovery);
            }
        });
    }

    private <T> T withRecoveryGroup(
            Reservations table,
            List<NavigationReservationObservation> group,
            BiFunction<MemorySegment, MemorySegment, T> operation) {
        var owners = new ArrayList<NativeResource>();
        owners.add(this);
        owners.add(table);
        for (var observation : group) if (observation.model() != null) owners.add(observation.model());
        return NativeResource.borrowAll(
                nativeFunctions(), owners, handles -> operation.apply(handles.get(0), handles.get(1)));
    }

    private NativeReservationRecovery.Observations recoveryObservations(
            Arena arena, NativeDrivenActions actions, List<NavigationReservationObservation> group, boolean playback) {
        boolean models = playback || group.stream().anyMatch(item -> item.model() != null);
        long stride =
                models ? NativeAbi.ReservationModelObservation.SIZE : NativeAbi.ReservationRecoveryObservation.SIZE;
        var input = arena.allocate(Math.multiplyExact((long) group.size(), stride), 8);
        for (int i = 0; i < group.size(); ++i) {
            var item = input.asSlice((long) i * stride, stride);
            var observation = group.get(i);
            if (observation.model() != null) {
                var modelInput = observation
                        .model()
                        .borrow(
                                nativeFunctions(),
                                model -> NativeDrivenMotion.input(
                                        arena,
                                        actions,
                                        MemorySegment.NULL,
                                        model,
                                        observation.config(),
                                        observation.dynamics()));
                item.set(ADDRESS, NativeAbi.ReservationModelObservation.DYNAMICS, modelInput);
            }

            observation.agent().writeRecoveryIdentity(this, item);
            var state = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            NativeControllerCodec.writeMovementState(state, observation.observed());
            MemorySegment.copy(state, 0, item, NativeAbi.ReservationRecoveryObservation.OBSERVED, state.byteSize());
        }
        return new NativeReservationRecovery.Observations(input, models);
    }

    private ReservationRecovery reconcileReservations(
            Reservations table,
            List<NavigationReservationObservation> observations,
            ReservationRecoveryConfig config,
            boolean replan,
            List<Vec3> destinations) {
        Objects.requireNonNull(table);
        Objects.requireNonNull(config);
        var group = List.copyOf(observations);
        if (group.isEmpty() || group.size() > config.maximumAgents())
            throw new IllegalArgumentException("invalid recovery group size");
        if (!destinations.isEmpty() && destinations.size() != group.size())
            throw new IllegalArgumentException("one destination is required per observation");
        boolean playback = group.stream().anyMatch(item -> item.actionPrediction() != null);
        return withRecoveryGroup(table, group, (engine, source) -> {
            try (var actions = new NativeDrivenActions(nativeFunctions());
                    var arena = Arena.ofShared()) {
                var input = recoveryObservations(arena, actions, group, playback);
                var goals = MemorySegment.NULL;
                if (!destinations.isEmpty()) {
                    goals = arena.allocate(
                            Math.multiplyExact((long) destinations.size(), NativeAbi.Size.VEC3), Float.BYTES);
                    for (int i = 0; i < destinations.size(); ++i)
                        NativeGeometry.writeVec3(goals, (long) i * NativeAbi.Size.VEC3, destinations.get(i));
                }
                if (playback)
                    return NativePlaybackSchedule.recover(
                            nativeFunctions(),
                            engine,
                            source,
                            input.storage(),
                            group.stream()
                                    .map(NavigationReservationObservation::actionPrediction)
                                    .toList(),
                            config,
                            replan,
                            goals);
                return NativeReservationRecovery.recover(
                        nativeFunctions(), engine, source, input, group.size(), config, replan, goals);
            }
        });
    }
    /** Recovers a group with fluent configuration.
     * @param table attached reservation table
     * @param observations actual host states
     * @param configure bounded recovery options
     * @return atomic publication outcome */
    public ReservationRecovery recoverReservations(
            Reservations table,
            List<NavigationReservationObservation> observations,
            Consumer<ReservationRecoverySetup> configure) {
        return recoverReservations(table, observations, ReservationRecoveryConfig.configure(configure));
    }

    MotionSchedule reservationTrajectory(int index, int generation, MovementState state, MotionScheduleConfig config) {
        return withBorrowedHandle(engine -> {
            try (var arena = Arena.ofConfined()) {
                return NativeMotionSchedules.preview(
                        nativeFunctions(), engine, writeHandle(arena, index, generation), state, config);
            }
        });
    }

    NavigationDrivenFrame drive(
            int index, int generation, MotionModel model, DrivenState state, float dt, DrivenConfig config) {
        return executeDrivenStep(index, generation, model, state, dt, config, false, (result, receipt) -> result);
    }

    DrivenStepResult<NavigationDrivenFrame> driveWithReceipt(
            int index, int generation, MotionModel model, DrivenState state, float dt, DrivenConfig config) {
        return executeDrivenStep(index, generation, model, state, dt, config, true, DrivenStepResult::new);
    }

    private <T> T executeDrivenStep(
            int index,
            int generation,
            MotionModel model,
            DrivenState state,
            float dt,
            DrivenConfig config,
            boolean includeReceipt,
            BiFunction<NavigationDrivenFrame, Optional<DrivenStepReceipt>, T> decode) {
        return NativeResource.borrowAll(nativeFunctions(), List.of(this, model), handles -> {
            try (var actions = new NativeDrivenActions(nativeFunctions());
                    var arena = Arena.ofShared()) {
                var frame = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_FRAME);
                var movement = NativeStructures.structure(arena, NativeAbi.DrivenMovement.SIZE);
                var handle = writeHandle(arena, index, generation);
                var source =
                        NativeDrivenMotion.input(arena, actions, MemorySegment.NULL, handles.get(1), config, state);
                var receipt = includeReceipt
                        ? NativeStructures.structure(arena, NativeAbi.DrivenStepReceipt.SIZE)
                        : MemorySegment.NULL;
                if (includeReceipt)
                    nativeFunctions()
                            .engineModels()
                            .engineDrivenStepWithReceipt(handles.get(0), handle, source, dt, frame, movement, receipt);
                else
                    nativeFunctions()
                            .engineModels()
                            .engineDrivenStep(handles.get(0), handle, source, dt, frame, movement);
                var result = new NavigationDrivenFrame(
                        NativeEngineFrames.read(frame), NativeDrivenMotion.readMovement(movement));
                return decode.apply(result, includeReceipt ? NativeDrivenReceipt.read(receipt) : Optional.empty());
            }
        });
    }

    DrivenSchedule drivenSchedule(
            int index,
            int generation,
            MotionModel model,
            DrivenState state,
            DrivenConfig config,
            MotionScheduleConfig schedule) {
        return NativeResource.borrowAll(nativeFunctions(), List.of(this, model), handles -> {
            try (var actions = new NativeDrivenActions(nativeFunctions());
                    var arena = Arena.ofShared()) {
                var settings = NativeStructures.structure(arena, NativeAbi.MotionScheduleSettings.SIZE);
                NativeMotionSchedules.writeSettings(settings, schedule);
                long capacity = Math.addExact(schedule.maximumSteps(), 2);
                var points = arena.allocate(Math.multiplyExact(capacity, NativeAbi.TimedPoint.SIZE), 8);
                var out = NativeStructures.structure(arena, NativeAbi.DrivenScheduleInfo.SIZE);
                nativeFunctions()
                        .engineModels()
                        .engineDrivenSchedule(
                                handles.get(0),
                                writeHandle(arena, index, generation),
                                NativeDrivenMotion.input(
                                        arena, actions, MemorySegment.NULL, handles.get(1), config, state),
                                settings,
                                points,
                                capacity,
                                out);
                return NativeDrivenMotion.readSchedule(out, points);
            }
        });
    }

    NavigationEngineFrame update(int index, int generation, MovementState state, float deltaTime) {
        Objects.requireNonNull(state, "state");
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment nativeState = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_FRAME);
            NativeControllerCodec.writeMovementState(nativeState, state);
            nativeFunctions()
                    .engineAgents()
                    .engineUpdate(handle(), writeHandle(arena, index, generation), nativeState, deltaTime, result);
            return NativeEngineFrames.read(result);
        }
    }

    NavigationEngineFrame updateAction(
            int index,
            int generation,
            PendingNavigationAction action,
            MovementState observed,
            MovementState proposed,
            float dt) {
        Objects.requireNonNull(observed, "observed");
        Objects.requireNonNull(proposed, "proposed");
        return withBorrowedHandle(current -> {
            try (var arena = Arena.ofConfined()) {
                var state = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                var next = NativeStructures.structure(arena, NativeAbi.Size.MOVEMENT_STATE);
                var output = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_FRAME);
                NativeControllerCodec.writeMovementState(state, observed);
                NativeControllerCodec.writeMovementState(next, proposed);
                nativeFunctions()
                        .engineActions()
                        .engineUpdateAction(
                                current,
                                writeHandle(arena, index, generation),
                                action.executionId(),
                                action.requestId(),
                                state,
                                next,
                                dt,
                                output);
                return NativeEngineFrames.read(output);
            }
        });
    }

    NavigationPlayback snapshotPlayback(int index, int generation) {
        return withBorrowedHandle(current -> {
            try (var arena = Arena.ofConfined()) {
                return new NavigationPlayback(
                        nativeFunctions(),
                        nativeFunctions()
                                .enginePlayback()
                                .engineCapturePlayback(current, writeHandle(arena, index, generation), arena));
            }
        });
    }

    NavigationEngineFrame status(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment result = NativeStructures.structure(arena, NativeAbi.Size.ENGINE_FRAME);
            nativeFunctions().engineAgents().engineStatus(handle(), writeHandle(arena, index, generation), result);
            return NativeEngineFrames.read(result);
        }
    }

    NavigationPath route(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            return new NavigationPath(
                    nativeFunctions(),
                    nativeFunctions()
                            .engineAgents()
                            .engineRoute(handle(), writeHandle(arena, index, generation), arena));
        }
    }

    void registerExternalAction(NavigationActionTarget target, long identity, NavigationActionPolicy policy) {
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions()
                    .engineActions()
                    .engineRegisterExternalAction(
                            handle(), target.nativeValue(), identity, NativeActionCodec.writePolicy(arena, policy));
        }
    }

    void unregisterExternalAction(NavigationActionTarget target, long identity) {
        nativeFunctions().engineActions().engineUnregisterExternalAction(handle(), target.nativeValue(), identity);
    }

    Optional<PendingNavigationAction> pendingAction(NavigationEngineAgent owner, int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            return NativeActionCodec.capture(
                    nativeFunctions(), handle(), writeHandle(arena, index, generation), owner, arena);
        }
    }

    void completeAction(int index, int generation, PendingNavigationAction action, NavigationActionOutcome outcome) {
        Objects.requireNonNull(action, "action");
        Objects.requireNonNull(outcome, "outcome");
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions()
                    .engineActions()
                    .engineCompleteAction(
                            handle(),
                            writeHandle(arena, index, generation),
                            action.executionId(),
                            action.requestId(),
                            outcome.nativeValue());
        }
    }

    MotionPlan motionPlan(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            return new MotionPlan(
                    nativeFunctions(),
                    nativeFunctions()
                            .engineAgents()
                            .engineMotionPlan(handle(), writeHandle(arena, index, generation), arena));
        }
    }

    void cancel(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions().engineAgents().engineCancel(handle(), writeHandle(arena, index, generation));
        }
    }

    void destroyAgent(int index, int generation) {
        try (Arena arena = Arena.ofConfined()) {
            nativeFunctions().engineAgents().engineAgentDestroy(handle(), writeHandle(arena, index, generation));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().engine().engineDestroy(current);
    }

    private static MemorySegment writeHandle(Arena arena, int index, int generation) {
        MemorySegment result = arena.allocate(NativeAbi.Size.ENGINE_HANDLE, Integer.BYTES);
        NativeEngineHandleCodec.writeEngineHandle(result, 0, index, generation);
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

    NavigationRegion readRegion(MemorySegment value) {
        return new NavigationRegion(
                this,
                value.get(JAVA_INT, NativeAbi.EngineRegionInfo.HANDLE + NativeAbi.EngineHandle.INDEX),
                value.get(JAVA_INT, NativeAbi.EngineRegionInfo.HANDLE + NativeAbi.EngineHandle.GENERATION),
                value.get(JAVA_LONG, NativeAbi.EngineRegionInfo.DOMAIN),
                NativeGeometry.readBounds(value, NativeAbi.EngineRegionInfo.BOUNDS));
    }
    /** Prepares and atomically admits one continuous native group for already routed kinematic agents.
     * @param table shared reservation table bound to every agent
     * @param observations current states in member order
     * @param guide common formation frames
     * @param config native geometry, adaptation and execution settings
     * @param control shared admission and interruption control
     * @return retained program; inspect snapshot status before executing */
    public MovingFormationProgram prepareMovingFormation(
            Reservations table,
            List<NavigationReservationObservation> observations,
            List<NavigationTransform> guide,
            MovingFormationConfig config,
            ExecutionControl control) {
        var group = List.copyOf(observations);
        var frames = List.copyOf(guide);
        if (group.isEmpty()
                || group.size() > config.formation().maximumAgents()
                || frames.isEmpty()
                || frames.size() > config.maximumFrames())
            throw new IllegalArgumentException("invalid moving formation dimensions");
        requireKinematicFormation(group);
        if (config.smoothing().strategy() != null)
            throw new UnsupportedOperationException(
                    "moving formation custom knot callbacks require retained native transport");
        return withRecoveryGroup(
                table,
                group,
                (engine, source) -> NativeExecutionControl.withControl(nativeFunctions(), control, execution -> {
                    try (var arena = Arena.ofConfined();
                            var actions = new NativeDrivenActions(nativeFunctions())) {
                        var input = recoveryObservations(arena, actions, group, false);
                        var nativeFrames =
                                arena.allocate(Math.multiplyExact((long) frames.size(), NativeAbi.Transform.SIZE), 4);
                        for (int i = 0; i < frames.size(); ++i) {
                            var frame = frames.get(i);
                            NativeGeometry.writeTransform(
                                    nativeFrames,
                                    (long) i * NativeAbi.Transform.SIZE,
                                    frame.translation(),
                                    frame.forward(),
                                    frame.up());
                        }
                        var policy = NativeMovingFormation.writeSettings(arena, config);
                        policy.set(ADDRESS, NativeAbi.MovingFormationSettings.EXECUTION, execution);
                        var out = arena.allocate(ADDRESS);
                        try {
                            NativeTrajectoryConstraint.checked(() -> {
                                nativeFunctions()
                                        .engineCoordination()
                                        .enginePrepareMovingFormation(
                                                engine,
                                                source,
                                                input.storage(),
                                                group.size(),
                                                nativeFrames,
                                                frames.size(),
                                                policy,
                                                out);
                                return null;
                            });
                            var program = new MovingFormationProgram(nativeFunctions(), out.get(ADDRESS, 0));
                            out.set(ADDRESS, 0, MemorySegment.NULL);
                            return program;
                        } finally {
                            if (out.get(ADDRESS, 0).address() != 0)
                                nativeFunctions().formation().movingFormationDestroy(out.get(ADDRESS, 0));
                        }
                    }
                }));
    }
    /** Prepares an Engine group with fluent native settings.
     * @param table common table
     * @param observations actual group states
     * @param guide common guide frames
     * @param configure native configuration
     * @return retained group */
    public MovingFormationProgram prepareMovingFormation(
            Reservations table,
            List<NavigationReservationObservation> observations,
            List<NavigationTransform> guide,
            Consumer<MovingFormationSetup> configure) {
        return prepareMovingFormation(
                table, observations, guide, MovingFormationConfig.configure(configure), ExecutionControl.defaults());
    }
    /** Advances every member through the same native cursor after validating all observations.
     * @param program program prepared by this Engine
     * @param observations actual current group states
     * @param control interruption and admission control
     * @return whole group proposal; failure preserves the cursor */
    public MovingFormationStep updateMovingFormation(
            MovingFormationProgram program,
            List<NavigationReservationObservation> observations,
            ExecutionControl control) {
        var group = List.copyOf(observations);
        requireKinematicFormation(group);
        return NativeResource.borrowAll(
                nativeFunctions(),
                List.of(this, program),
                handles -> NativeExecutionControl.withControl(nativeFunctions(), control, execution -> {
                    try (var arena = Arena.ofConfined();
                            var actions = new NativeDrivenActions(nativeFunctions())) {
                        var input = recoveryObservations(arena, actions, group, false);
                        var out = NativeMovingFormation.stepBuffers(arena, group.size());
                        NativeTrajectoryConstraint.checked(() -> {
                            nativeFunctions()
                                    .engineCoordination()
                                    .engineUpdateMovingFormation(
                                            handles.get(0),
                                            handles.get(1),
                                            input.storage(),
                                            group.size(),
                                            execution,
                                            out.info(),
                                            out.statePointers(),
                                            out.commandPointers());
                            return null;
                        });
                        return NativeMovingFormation.readStep(out);
                    }
                }));
    }
    /** Advances one group using its retained ledger and no deadline.
     * @param program retained Engine program
     * @param observations actual states
     * @return complete next-state proposal */
    public MovingFormationStep updateMovingFormation(
            MovingFormationProgram program, List<NavigationReservationObservation> observations) {
        return updateMovingFormation(program, observations, ExecutionControl.defaults());
    }

    private static void requireKinematicFormation(List<NavigationReservationObservation> group) {
        if (group.stream().anyMatch(item -> item.model() != null || item.actionPrediction() != null))
            throw new UnsupportedOperationException("moving formations require continuous kinematic support");
    }
}
