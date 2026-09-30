package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_FLOAT;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.internal.query.topology.NativeTopology;
import fr.vriege.beyondthestar.internal.surface.streaming.NativeSurfaceStreaming;
import fr.vriege.beyondthestar.internal.world.residency.NativeResidency;
import fr.vriege.beyondthestar.internal.world.streaming.NativeInvoker;
import fr.vriege.beyondthestar.navigation.engine.SurfaceNavigationConfig;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Consumer;

/** Invoker-driven native Surface runtime. Serialize operations; callbacks cannot reenter this owner.
 * Retained tiles and paths survive unload, rebuild and close. Positive-radius queries remain unsupported. */
@SuppressWarnings("exports")
public final class SurfaceStreaming extends NativeResource implements QueryableNavigation {
    /** Infrastructure constructor.
     * @param runtime native functions
     * @param handle owned runtime
     * @hidden */
    public SurfaceStreaming(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    /** Registers a lazy source; building occurs during update.
     * @param id nonzero tile identity
     * @param bounds advertised bounds
     * @param estimatedBytes residency estimate
     * @param build complete surface policy
     * @param loader retained geometry source */
    public void register(
            long id, Bounds3 bounds, long estimatedBytes, SurfaceNavigationConfig build, SurfaceTileLoader loader) {
        withBorrowedHandle(stream -> {
            NativeSurfaceStreaming.register(nativeFunctions(), stream, id, bounds, estimatedBytes, build, loader);
            return null;
        });
    }
    /** Removes descriptor and resident provider.
     * @param id tile identity */
    public void unregister(long id) {
        nativeFunctions().surface().surfaceStreamingUnregister(handle(), id);
    }
    /** Adds a moving residency source.
     * @param position observed position
     * @param loadRadius load distance
     * @param unloadRadius unload distance
     * @return invoker identity */
    public long addInvoker(Vec3 position, float loadRadius, float unloadRadius) {
        return NativeInvoker.invoke(
                0,
                position,
                loadRadius,
                unloadRadius,
                (data, arena) -> nativeFunctions().surface().surfaceStreamingAddInvoker(handle(), data, arena));
    }
    /** Updates a residency source.
     * @param id invoker identity
     * @param position observed position
     * @param loadRadius load distance
     * @param unloadRadius unload distance */
    public void updateInvoker(long id, Vec3 position, float loadRadius, float unloadRadius) {
        NativeInvoker.invoke(id, position, loadRadius, unloadRadius, (data, arena) -> {
            nativeFunctions().surface().surfaceStreamingUpdateInvoker(handle(), data);
            return null;
        });
    }
    /** Removes a residency source.
     * @param id invoker identity */
    public void removeInvoker(long id) {
        nativeFunctions().surface().surfaceStreamingRemoveInvoker(handle(), id);
    }
    /** Loads and unloads tiles. Per-tile failures increment stats; callback exceptions are rethrown afterwards. */
    public void update() {
        withBorrowedHandle(stream -> {
            nativeFunctions().surface().surfaceStreamingUpdate(stream);
            return null;
        });
    }
    /** Clears descriptors, invokers and residency; cumulative counters survive. */
    public void clear() {
        nativeFunctions().surface().surfaceStreamingClear(handle());
    }
    /** Transactionally replaces a resident tile; failed builds preserve its old generation.
     * @param id resident tile
     * @param geometry replacement geometry */
    public void rebuild(long id, TriangleMesh geometry) {
        Objects.requireNonNull(geometry);
        try (var arena = Arena.ofConfined()) {
            nativeFunctions()
                    .surface()
                    .surfaceStreamingRebuild(
                            handle(), id, NativeGeometry.writeTriangles(arena, geometry), geometry.triangleCount());
        }
    }
    /** Retains the current tile as a common queryable provider.
     * @param id resident tile identity
     * @return independently owned provider
     * @throws fr.vriege.beyondthestar.runtime.NativeException if the tile is not resident */
    public NavigationProvider tile(long id) {
        return NativeHandles.create(
                arena -> nativeFunctions().surface().surfaceStreamingTile(handle(), id, arena),
                owner -> new NavigationProvider(nativeFunctions(), owner),
                nativeFunctions().provider()::providerDestroy);
    }
    /** Projects onto currently loaded surfaces.
     * @param point source point
     * @return closest projection, if within a tile's configured distance */
    public Optional<SurfaceProjection> project(Vec3 point) {
        try (var arena = Arena.ofConfined()) {
            var input = arena.allocate(NativeAbi.Size.VEC3, 4);
            NativeGeometry.writeVec3(input, 0, Objects.requireNonNull(point));
            var output = NativeStructures.structure(arena, NativeAbi.SurfaceProjection.SIZE);
            nativeFunctions().surface().surfaceStreamingProject(handle(), input, output);
            return output.get(JAVA_INT, NativeAbi.SurfaceProjection.FOUND) == 0
                    ? Optional.empty()
                    : Optional.of(new SurfaceProjection(
                            output.get(JAVA_LONG, NativeAbi.SurfaceProjection.PATCH),
                            NativeGeometry.readVec3(output, NativeAbi.SurfaceProjection.POSITION),
                            NativeGeometry.readVec3(output, NativeAbi.SurfaceProjection.NORMAL),
                            output.get(JAVA_FLOAT, NativeAbi.SurfaceProjection.DISTANCE)));
        }
    }
    /** Reads copied native counters.
     * @return current residency and cumulative publication counters */
    public SurfaceStreamingStats stats() {
        try (var arena = Arena.ofConfined()) {
            var output = NativeStructures.structure(arena, NativeAbi.SurfaceStreamingStats.SIZE);
            nativeFunctions().surface().surfaceStreamingStats(handle(), output);
            return new SurfaceStreamingStats(
                    output.get(JAVA_LONG, NativeAbi.SurfaceStreamingStats.REGISTERED_TILES),
                    output.get(JAVA_LONG, NativeAbi.SurfaceStreamingStats.LOADED_TILES),
                    output.get(JAVA_LONG, NativeAbi.SurfaceStreamingStats.LOADED_BYTES),
                    output.get(JAVA_LONG, NativeAbi.SurfaceStreamingStats.LOAD_COUNT),
                    output.get(JAVA_LONG, NativeAbi.SurfaceStreamingStats.UNLOAD_COUNT),
                    output.get(JAVA_LONG, NativeAbi.SurfaceStreamingStats.REBUILD_COUNT),
                    output.get(JAVA_LONG, NativeAbi.SurfaceStreamingStats.FAILED_BUILD_COUNT));
        }
    }

    @Override
    public NavigationPath findPath(PathQuery query) {
        return withBorrowedHandle(stream -> NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().surface().surfaceStreamingFindPath(stream, request, arena)));
    }

    /** Configures shared residency policy; takes effect on the next update.
     * @param configure fluent options */
    public void residency(Consumer<ResidencySetup> configure) {
        NativeResidency.configure(
                ResidencyConfig.configure(configure),
                data -> nativeFunctions().surface().surfaceStreamingResidency(handle(), data));
    }
    /** Sets corridor pinning and host rebuild cost for a registered terrain.
     * @param id terrain identity
     * @param configure fluent hint; defaults release pin and reset cost */
    public void residencyHint(long id, Consumer<ResidencyHintSetup> configure) {
        NativeResidency.hint(
                ResidencyHint.configure(configure),
                data -> nativeFunctions().surface().surfaceStreamingResidencyHint(handle(), id, data));
    }
    /** Sets linear prediction velocity; updateInvoker resets it to zero.
     * @param id invoker identity
     * @param velocity world units per second */
    public void invokerVelocity(long id, Vec3 velocity) {
        try (var arena = Arena.ofConfined()) {
            nativeFunctions()
                    .surface()
                    .surfaceStreamingInvokerVelocity(handle(), id, NativeTopology.point(arena, velocity));
        }
    }

    @Override
    protected void destroy(MemorySegment current) {
        nativeFunctions().surface().surfaceStreamingDestroy(current);
    }
}
