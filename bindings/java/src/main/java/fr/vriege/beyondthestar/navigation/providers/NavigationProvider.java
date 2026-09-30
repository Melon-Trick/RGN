package fr.vriege.beyondthestar.navigation.providers;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.Bounds3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.inspection.NativeInspection;
import fr.vriege.beyondthestar.internal.motion.constraints.NativeTrajectoryConstraint;
import fr.vriege.beyondthestar.internal.planning.incremental.NativeIncremental;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.internal.query.services.NativeQueryCapabilities;
import fr.vriege.beyondthestar.internal.world.volume.NativeVolumeView;
import fr.vriege.beyondthestar.navigation.inspection.InspectableNavigation;
import fr.vriege.beyondthestar.navigation.inspection.InspectionConfig;
import fr.vriege.beyondthestar.navigation.inspection.NavigationInspection;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathBatch;
import fr.vriege.beyondthestar.navigation.query.PathBatchConfig;
import fr.vriege.beyondthestar.navigation.query.PathBatchSetup;
import fr.vriege.beyondthestar.navigation.query.PathEstimate;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryCapabilities;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.navigation.trajectory.RetainedTrajectoryConstraint;
import fr.vriege.beyondthestar.navigation.world.IncrementalConfig;
import fr.vriege.beyondthestar.navigation.world.IncrementalSetup;
import fr.vriege.beyondthestar.navigation.world.ProviderRoutes;
import fr.vriege.beyondthestar.navigation.world.SpatialQueries;
import fr.vriege.beyondthestar.navigation.world.VolumeQueryView;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.OptionalLong;
import java.util.function.Consumer;
import java.util.function.Function;

/** Retained native provider, queryable directly or registered in an Engine. */
@SuppressWarnings("exports")
public final class NavigationProvider extends NativeResource implements QueryableNavigation, InspectableNavigation {
    /** Creates retained fine routing on this captured provider.
     * @param configure native quotas and LPA* or D* Lite selection
     * @param flow repair a shared destination field before path extraction
     * @return independently owned native context */
    public ProviderRoutes incremental(Consumer<IncrementalSetup> configure, boolean flow) {
        var config = IncrementalConfig.configure(configure);
        return withBorrowedHandle(source -> NativeHandles.create(
                arena -> {
                    var out = arena.allocate(ADDRESS);
                    NativeIncremental.settings(nativeFunctions(), arena, config, settings -> {
                        nativeFunctions().incremental().providerRoutesCreate(source, settings, flow ? 1 : 0, out);
                        return null;
                    });
                    return out.get(ADDRESS, 0);
                },
                value -> new ProviderRoutes(nativeFunctions(), value),
                nativeFunctions().incremental()::providerRoutesDestroy));
    }
    /** Creates retained fine routing with demand-driven repair.
     * @param configure native quotas and algorithm
     * @return owned context */
    public ProviderRoutes incremental(Consumer<IncrementalSetup> configure) {
        return incremental(configure, false);
    }
    /** Creates a shared-destination fine field context.
     * @param configure native quotas and algorithm
     * @return owned context */
    public ProviderRoutes flowField(Consumer<IncrementalSetup> configure) {
        return incremental(configure, true);
    }

    /** Retains native Volume spatial queries. The mutable volume source stays live;
     * a provider source keeps its captured generation and rejects non-Volume domains.
     * @return independently owned service */
    public SpatialQueries spatialQueries() {
        return withBorrowedHandle(source -> NativeHandles.create(
                arena -> nativeFunctions().spatial().providerSpatialQueries(source, arena),
                value -> new SpatialQueries(nativeFunctions(), value),
                nativeFunctions().spatial()::spatialDestroy));
    }
    /** Provider declaration. Revision fields are coherence tokens, not route certificates.
     * @param domain domain identity
     * @param bounds world bounds
     * @param valid native validity
     * @param revision ordinary revision
     * @param queryRevision checked cache revision; empty means unavailable */
    public record Info(long domain, Bounds3 bounds, boolean valid, long revision, OptionalLong queryRevision) {}

    /** Reads the provider's own declaration without inferring it from its domain.
     * @return metadata */
    public Info info() {
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var out = NativeStructures.structure(arena, NativeAbi.ProviderInfo.SIZE);
                nativeFunctions().provider().providerInfo(owner, out);
                return new Info(
                        out.get(JAVA_LONG, NativeAbi.ProviderInfo.DOMAIN),
                        new Bounds3(
                                NativeGeometry.readVec3(out, NativeAbi.ProviderInfo.BOUNDS),
                                NativeGeometry.readVec3(out, NativeAbi.ProviderInfo.BOUNDS + NativeAbi.Size.VEC3)),
                        out.get(JAVA_INT, NativeAbi.ProviderInfo.VALID) != 0,
                        out.get(JAVA_LONG, NativeAbi.ProviderInfo.REVISION),
                        out.get(JAVA_INT, NativeAbi.ProviderInfo.HAS_QUERY_REVISION) == 0
                                ? OptionalLong.empty()
                                : OptionalLong.of(out.get(JAVA_LONG, NativeAbi.ProviderInfo.QUERY_REVISION)));
            }
        });
    }
    /** Reads effective query capabilities.
     * @return native declaration */
    public QueryCapabilities queryCapabilities() {
        return withBorrowedHandle(owner -> NativeQueryCapabilities.read(
                (out, arena) -> nativeFunctions().provider().providerQueryCapabilities(owner, out)));
    }
    /** Captures common debug primitives with explicit budgets and availability.
     * @param config layers and budgets
     * @return immutable inspection */
    public NavigationInspection inspect(InspectionConfig config) {
        return NativeTrajectoryConstraint.call(() -> withBorrowedHandle(owner -> NativeInspection.capture(
                nativeFunctions(),
                config,
                (request, arena) -> nativeFunctions().provider().providerInspect(owner, request, arena))));
    }
    /** Retains a matching geometric oracle; unsupported or stale paths report NOT_SUPPORTED.
     * @param path route whose exact source generation is required
     * @return independent native oracle, to close explicitly */
    public RetainedTrajectoryConstraint captureMotionConstraint(NavigationPath path) {
        return NativeTrajectoryConstraint.call(() -> withBorrowedHandle(owner -> path.borrow(
                nativeFunctions(),
                route -> NativeHandles.create(
                        arena -> nativeFunctions().provider().providerCaptureConstraint(owner, route, arena),
                        value -> new RetainedTrajectoryConstraint(nativeFunctions(), value),
                        nativeFunctions().constraints()::constraintDestroy))));
    }
    /** Estimates a route through the provider's native estimator.
     * @param query endpoints and complete query policy
     * @return independent estimate, to close explicitly */
    public PathEstimate estimatePath(PathQuery query) {
        return withBorrowedHandle(owner -> NativeQueries.execute(
                nativeFunctions(),
                query,
                (request, arena) -> NativeHandles.adopt(
                        nativeFunctions().provider().providerEstimate(owner, request, arena),
                        value -> new PathEstimate(nativeFunctions(), value),
                        nativeFunctions().provider()::estimateDestroy)));
    }
    /** Infrastructure constructor.
     * @param functions native runtime
     * @param handle owned provider
     * @hidden */
    public NavigationProvider(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /** Reads immutable voxels during a confined callback. The view must not escape the callback.
     * Non-volume providers explicitly return NOT_SUPPORTED through NativeException.
     * @param reader synchronous reader
     * @param <T> result type
     * @return reader result */
    public <T> T readVolume(Function<VolumeQueryView, T> reader) {
        Objects.requireNonNull(reader, "reader");
        return withBorrowedHandle(owner -> {
            try (Arena arena = Arena.ofConfined()) {
                var data = NativeStructures.structure(arena, NativeAbi.PluginVolumeView.SIZE);
                nativeFunctions().provider().providerVolumeView(owner, data);
                var thread = Thread.currentThread();
                Runnable guard = () -> {
                    if (!arena.scope().isAlive() || Thread.currentThread() != thread)
                        throw new IllegalStateException("volume view is outside its reader scope");
                };
                return reader.apply(NativeVolumeView.optional(data, guard).orElseThrow());
            }
        });
    }

    /** Prepares an owned native batch; execute it once, then read entries in input order.
     * @param queries complete independent policies
     * @param configure batch quotas and worker count
     * @return prepared batch, to close explicitly */
    public PathBatch batch(List<PathQuery> queries, Consumer<PathBatchSetup> configure) {
        var config = PathBatchConfig.configure(configure);
        return withBorrowedHandle(owner -> PathBatch.create(nativeFunctions(), owner, queries, config));
    }

    @Override
    public NavigationPath findPath(PathQuery query) {
        Objects.requireNonNull(query, "query");
        return withBorrowedHandle(owner -> NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().provider().providerFindPath(owner, request, arena)));
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().provider().providerDestroy(handle);
    }
}
