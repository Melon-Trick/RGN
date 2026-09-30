package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.geometry.TriangleMesh;
import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.geometry.NativeGeometry;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.internal.query.resolution.NativeResolution;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.runtime.NativeException;
import fr.vriege.beyondthestar.runtime.NativeResource;
import fr.vriege.beyondthestar.runtime.NativeStatus;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Consumer;

/** Native variable-resolution world. Serialize compound reads, rebuild and close.
 * Rejected builds preserve the old publication. Providers retain immutable volume generations. */
@SuppressWarnings("exports")
public final class NavigationResolution extends NativeResource implements QueryableNavigation {
    /** Infrastructure owner.
     * @param runtime native library
     * @param handle owned runtime
     * @hidden */
    public NavigationResolution(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().resolution().resolutionDestroy(value);
    }
    /** Builds with default admission settings.
     * @param geometry world triangles
     * @param regions regional policies
     * @return publication outcome */
    public ResolutionBuildResult rebuild(TriangleMesh geometry, List<ResolutionRegion> regions) {
        return rebuild(geometry, regions, ResolutionConfig.defaults());
    }
    /** Builds with a callback-local policy.
     * @param geometry world triangles
     * @param regions regional policies
     * @param configure build policy
     * @return publication outcome */
    public ResolutionBuildResult rebuild(
            TriangleMesh geometry, List<ResolutionRegion> regions, Consumer<ResolutionSetup> configure) {
        var setup = new ResolutionSetup();
        Objects.requireNonNull(configure).accept(setup);
        return rebuild(geometry, regions, setup.config());
    }
    /** Builds transactionally with a complete policy.
     * @param geometry world triangles
     * @param input regional policies
     * @param config admission and stitching
     * @return publication outcome, including native refusals */
    public ResolutionBuildResult rebuild(TriangleMesh geometry, List<ResolutionRegion> input, ResolutionConfig config) {
        Objects.requireNonNull(geometry);
        Objects.requireNonNull(config);
        var regions = List.copyOf(input);
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var result = NativeStructures.structure(arena, NativeAbi.ResolutionBuildResult.SIZE);
                nativeFunctions()
                        .resolution()
                        .resolutionBuild(
                                owner,
                                NativeGeometry.writeTriangles(arena, geometry),
                                geometry.triangleCount(),
                                NativeResolution.regions(arena, regions),
                                regions.size(),
                                NativeResolution.settings(arena, config),
                                result);
                return new ResolutionBuildResult(
                        ResolutionBuildStatus.fromNative(result.get(JAVA_INT, NativeAbi.ResolutionBuildResult.STATUS)),
                        result.get(JAVA_LONG, NativeAbi.ResolutionBuildResult.BUILT_REGIONS),
                        result.getString(NativeAbi.ResolutionBuildResult.MESSAGE));
            }
        });
    }

    @Override
    public NavigationPath findPath(PathQuery query) {
        return withBorrowedHandle(owner -> NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().resolution().resolutionFindPath(owner, request, arena)));
    }
    /** Clears the world and advances its generation. Retained providers remain usable. */
    public void clear() {
        nativeFunctions().resolution().resolutionClear(handle());
    }
    /** Reads publication metadata.
     * @return generation and count */
    public ResolutionInfo info() {
        try (var arena = Arena.ofConfined()) {
            var output = NativeStructures.structure(arena, NativeAbi.ResolutionInfo.SIZE);
            nativeFunctions().resolution().resolutionInfo(handle(), output);
            return new ResolutionInfo(
                    output.get(JAVA_LONG, NativeAbi.ResolutionInfo.REGION_COUNT),
                    output.get(JAVA_LONG, NativeAbi.ResolutionInfo.GENERATION));
        }
    }
    /** Copies a complete region policy and label.
     * @param index publication order
     * @return independent value */
    public ResolutionRegion region(long index) {
        return withBorrowedHandle(owner -> NativeResolution.region(nativeFunctions(), owner, index));
    }
    /** Copies all regional policies. Serialize this compound read with mutations.
     * @return independent values */
    public List<ResolutionRegion> regions() {
        int count = Math.toIntExact(info().regionCount());
        var result = new ArrayList<ResolutionRegion>(count);
        for (int i = 0; i < count; i++) result.add(region(i));
        return List.copyOf(result);
    }
    /** Retains one immutable native volume through the common provider contract.
     * @param index publication order
     * @return independently owned provider */
    public NavigationProvider provider(long index) {
        return withBorrowedHandle(owner -> NativeHandles.create(
                arena -> nativeFunctions().resolution().resolutionProvider(owner, index, arena),
                value -> new NavigationProvider(nativeFunctions(), value),
                nativeFunctions().provider()::providerDestroy));
    }
    /** Retains the volume containing a point, if present.
     * @param point world coordinate
     * @return independently owned provider or empty */
    public Optional<NavigationProvider> providerAt(Vec3 point) {
        Objects.requireNonNull(point);
        return withBorrowedHandle(owner -> {
            try {
                return Optional.of(NativeHandles.create(
                        arena -> {
                            var input = arena.allocate(NativeAbi.Size.VEC3, 4);
                            NativeGeometry.writeVec3(input, 0, point);
                            return nativeFunctions().resolution().resolutionProviderAt(owner, input, arena);
                        },
                        value -> new NavigationProvider(nativeFunctions(), value),
                        nativeFunctions().provider()::providerDestroy));
            } catch (NativeException failure) {
                if (failure.status() == NativeStatus.NOT_READY) return Optional.empty();
                throw failure;
            }
        });
    }
}
