package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.VoxelCoordinate;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.inspection.NativeInspection;
import fr.vriege.beyondthestar.internal.motion.trajectory.NativeSmoothingStrategy;
import fr.vriege.beyondthestar.internal.motion.trajectory.NativeTrajectoryCodec;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.navigation.inspection.InspectableNavigation;
import fr.vriege.beyondthestar.navigation.inspection.InspectionConfig;
import fr.vriege.beyondthestar.navigation.inspection.NavigationInspection;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.navigation.query.ReplanConfig;
import fr.vriege.beyondthestar.navigation.query.ReplanSetup;
import fr.vriege.beyondthestar.navigation.query.RouteRepair;
import fr.vriege.beyondthestar.navigation.scheduler.NavigationScheduler;
import fr.vriege.beyondthestar.navigation.trajectory.NavigationTrajectory;
import fr.vriege.beyondthestar.navigation.trajectory.SmoothingConfig;
import fr.vriege.beyondthestar.navigation.trajectory.TrajectoryConfig;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import fr.vriege.beyondthestar.runtime.RetainedMemoryBudget;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;

/**
 * Mutable spatial volume used by direct path queries and trajectory validation.
 *
 * <p>Cell coordinates are integer indices local to this volume, not world-space positions. The
 * local indices use the native power-of-two cubic grid centered on the requested bounds. Its
 * extent may exceed {@link VolumeConfig#bounds()}, especially for noncubic input; do not assume
 * the requested minimum is voxel (0, 0, 0). The cell edge length is the configured voxel size.
 * Occupancy edits may invalidate paths or trajectories derived from an older volume
 * revision; applications that need a coherent read view should assemble the volume into a
 * {@link NavigationWorld} and query a captured {@link NavigationSnapshot}.</p>
 *
 * <p>This object owns native memory and must be closed. Serialize mutation against direct queries,
 * trajectory creation and close unless a later native ABI explicitly documents stronger
 * concurrency guarantees.</p>
 */
@SuppressWarnings("exports")
public final class NavigationVolume extends NativeResource implements InspectableNavigation, QueryableNavigation {
    /** Retains native Volume spatial queries. The mutable volume source stays live;
     * a provider source keeps its captured generation and rejects non-Volume domains.
     * @return independently owned service */
    public SpatialQueries spatialQueries() {
        return withBorrowedHandle(source -> NativeHandles.create(
                arena -> nativeFunctions().spatial().volumeSpatialQueries(source, arena),
                value -> new SpatialQueries(nativeFunctions(), value),
                nativeFunctions().spatial()::spatialDestroy));
    }
    /** Repairs a single-volume route through the native bounded replanner.
     * Provider topology and action boundaries are refused in the returned diagnostic.
     * @param current original route, never modified
     * @param query current position, goal and complete query policy
     * @param config work and escalation limits
     * @return owned result, including failures and diagnostics */
    public RouteRepair repair(NavigationPath current, PathQuery query, ReplanConfig config) {
        Objects.requireNonNull(config, "config");
        return withBorrowedHandle(volume -> current.borrow(
                nativeFunctions(),
                path -> NativeQueries.execute(nativeFunctions(), query, (request, arena) -> {
                    var limits = NativeStructures.structure(arena, NativeAbi.ReplanSettings.SIZE);
                    limits.set(
                            JAVA_LONG,
                            NativeAbi.ReplanSettings.MAXIMUM_VALIDATED_SEGMENTS,
                            config.maximumValidatedSegments());
                    limits.set(
                            JAVA_LONG,
                            NativeAbi.ReplanSettings.MAXIMUM_REPAIR_CANDIDATES,
                            config.maximumRepairCandidates());
                    limits.set(
                            JAVA_INT,
                            NativeAbi.ReplanSettings.ENABLE_PARTIAL_REPLAN,
                            config.enablePartialReplan() ? 1 : 0);
                    return NativeHandles.adopt(
                            nativeFunctions().volume().volumeRepair(volume, path, request, limits, arena),
                            value -> new RouteRepair(nativeFunctions(), value),
                            nativeFunctions().provider()::replanDestroy);
                })));
    }
    /** Repairs with shared defaults.
     * @param current route
     * @param query current position, goal and policy
     * @return owned result */
    public RouteRepair repair(NavigationPath current, PathQuery query) {
        return repair(current, query, ReplanConfig.defaults());
    }
    /** Configures repair without a terminal builder call.
     * @param current route
     * @param query current position, goal and policy
     * @param configure synchronous setup
     * @return owned result */
    public RouteRepair repair(NavigationPath current, PathQuery query, Consumer<ReplanSetup> configure) {
        return repair(current, query, ReplanConfig.configure(configure));
    }
    /** Creates independently owned temporary occupancy without an admission ledger.
     * @return occupancy owner */
    public NavigationOcclusion occlusion() {
        return occlusion(null);
    }
    /** Creates temporary occupancy sharing an optional native ledger.
     * @param budget ledger, or null for unrestricted admission
     * @return occupancy owner */
    public NavigationOcclusion occlusion(RetainedMemoryBudget budget) {
        return withBorrowedHandle(volume -> NativeHandles.create(
                arena -> budget == null
                        ? nativeFunctions().modifiers().occlusionCreate(volume, MemorySegment.NULL, arena)
                        : budget.borrow(
                                nativeFunctions(),
                                value -> nativeFunctions().modifiers().occlusionCreate(volume, value, arena)),
                value -> new NavigationOcclusion(nativeFunctions(), value),
                nativeFunctions().modifiers()::occlusionDestroy));
    }
    /** Captures immutable query data that survives mutations and close.
     * @return independently owned provider */
    public NavigationProvider captureProvider() {
        return withBorrowedHandle(volume -> {
            try (Arena arena = Arena.ofConfined()) {
                return new NavigationProvider(
                        nativeFunctions(), nativeFunctions().volume().volumeCaptureProvider(volume, arena));
            }
        });
    }

    @Override
    public NavigationInspection inspect(InspectionConfig config) {
        return NativeInspection.capture(
                nativeFunctions(),
                Objects.requireNonNull(config, "config"),
                (request, arena) -> nativeFunctions().inspection().volumeInspect(handle(), request, arena));
    }

    /**
     * Infrastructure constructor used by the SDK facade.
     *
     * @param nativeFunctions resolved ABI functions
     * @param handle owned native handle
     * @hidden
     */
    public NavigationVolume(NativeFunctions nativeFunctions, MemorySegment handle) {
        super(nativeFunctions, handle);
    }

    /**
     * Returns the process-local stable identifier assigned to this native volume.
     *
     * <p>The identifier is suitable for {@link NavigationWorld#removeVolume(long)} while the native
     * runtime instance remains loaded. It is not a persistent asset identifier.</p>
     *
     * @return a nonzero native volume identifier
     * @throws IllegalStateException if this volume is closed
     */
    public long id() {
        return nativeFunctions().volume().volumeId(handle());
    }

    /**
     * Marks or clears one voxel cell and updates the volume's navigation state.
     *
     * @param x local cell index on the first axis
     * @param y local cell index on the second axis
     * @param z local cell index on the third axis
     * @param occupied {@code true} for blocked geometry; {@code false} for traversable space
     * @throws IllegalStateException if this volume is closed
     * @throws NativeException if an index is outside the volume or the incremental update fails
     */
    public void setOccupied(int x, int y, int z, boolean occupied) {
        nativeFunctions().volume().volumeSetOccupied(handle(), x, y, z, occupied);
    }

    /**
     * Atomically replaces static occupancy inside a world-space region.
     *
     * <p>Coordinates are local voxel indices. Cells intersecting {@code area} but absent from
     * {@code occupiedCoordinates} become traversable. The batch crosses the native boundary once
     * and repairs hierarchy and clearance once, making it suitable for chunk streaming.</p>
     *
     * @param area world-space subregion to replace
     * @param occupiedCoordinates unique occupied voxel coordinates within the area
     * @return number of cells whose occupancy changed
     */
    public long replaceOccupied(Bounds3 area, List<VoxelCoordinate> occupiedCoordinates) {
        Objects.requireNonNull(area, "area");
        Objects.requireNonNull(occupiedCoordinates, "occupiedCoordinates");
        return nativeFunctions().volume().volumeReplaceOccupied(handle(), area, List.copyOf(occupiedCoordinates));
    }

    /**
     * Performs a synchronous path search against the current mutable volume revision.
     *
     * <p>Use this method for editor tools, deterministic single-threaded simulations and requests
     * that are already outside a latency-sensitive thread. For bounded background work across one
     * or more volumes, capture a snapshot and use {@link NavigationScheduler}.</p>
     *
     * @param query start, goal, search algorithm and constraints
     * @return an independently owned path
     * @throws NullPointerException if {@code query} is null
     * @throws NativeException with {@link NativeStatus#NO_PATH} when no allowed path exists, or
     *     another status when validation/allocation fails
     */
    @Override
    public NavigationPath findPath(PathQuery query) {
        return NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().path().pathFind(handle(), request, arena));
    }

    /**
     * Fits and validates a continuous trajectory through an existing path.
     *
     * <p>The returned object retains both Java resources to prevent accidental garbage-collection,
     * but callers must still close the trajectory before manually closing its path or volume.</p>
     *
     * @param path discrete path created by this SDK instance
     * @param config curve-fitting, subdivision and repair limits
     * @return an owned continuous trajectory
     * @throws NullPointerException if an argument is null
     * @throws NativeException if fitting or collision validation fails
     */
    public NavigationTrajectory createTrajectory(NavigationPath path, TrajectoryConfig config) {
        return createTrajectory(path, config, null);
    }
    /** Builds with explicit smoothing using the native fitter.
     * @param path source route
     * @param config certification policy
     * @param smoothing comfort preferences, or null for legacy rounded fitting
     * @return owned native trajectory
     */
    public NavigationTrajectory createTrajectory(
            NavigationPath path, TrajectoryConfig config, SmoothingConfig smoothing) {
        Objects.requireNonNull(path, "path");
        Objects.requireNonNull(config, "config");
        requireSameLibrary(path);
        try (NativeSmoothingStrategy strategy = new NativeSmoothingStrategy(nativeFunctions(), smoothing);
                Arena arena = Arena.ofConfined()) {
            MemorySegment nativeConfig = NativeStructures.structure(arena, NativeAbi.Size.TRAJECTORY_CONFIG);
            NativeTrajectoryCodec.writeTrajectoryConfig(nativeConfig, config);
            MemorySegment nativeSmoothing = arena.allocate(24, 4);
            if (smoothing != null) NativeTrajectoryCodec.writeSmoothingConfig(nativeSmoothing, smoothing);
            MemorySegment trajectory = strategy.invoke(() -> smoothing == null
                    ? nativeFunctions().trajectory().trajectoryCreate(handleOf(path), handle(), nativeConfig, arena)
                    : smoothing.strategy() == null
                            ? nativeFunctions()
                                    .trajectory()
                                    .trajectoryCreate(handleOf(path), handle(), nativeConfig, nativeSmoothing, arena)
                            : nativeFunctions()
                                    .trajectory()
                                    .trajectoryCreateCustom(
                                            handleOf(path),
                                            handle(),
                                            nativeConfig,
                                            nativeSmoothing,
                                            strategy.handle(),
                                            arena));
            return new NavigationTrajectory(nativeFunctions(), trajectory, path, this);
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().volume().volumeDestroy(current);
    }
}
