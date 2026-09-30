package fr.vriege.beyondthestar.navigation.world;

import static java.lang.foreign.ValueLayout.ADDRESS;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.planning.incremental.NativeIncremental;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.navigation.providers.NavigationProvider;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QuerySetup;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.Consumer;

/** Retained native search on a provider's internal graph, including body validation and corridors.
 * Keeps the provider alive after its Java handle closes. Captured providers remain snapshots;
 * Engine contexts track live publications. Policy changes invalidate retained costs.
 * Requests must disable partial paths and use a supported graph search configuration. */
@SuppressWarnings("exports")
public final class ProviderRoutes extends NativeResource implements QueryableNavigation {
    /** Infrastructure constructor.
     * @param runtime native runtime
     * @param handle owned native context
     * @hidden */
    public ProviderRoutes(NativeFunctions runtime, MemorySegment handle) {
        super(runtime, handle);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().incremental().providerRoutesDestroy(value);
    }

    @Override
    public NavigationPath findPath(PathQuery query) {
        return withBorrowedHandle(owner -> NativeQueries.findPath(nativeFunctions(), query, (request, arena) -> {
            var out = arena.allocate(ADDRESS);
            nativeFunctions().incremental().providerRoutesFind(owner, request, out);
            return out.get(ADDRESS, 0);
        }));
    }

    /** Repairs and returns the complete fine field for a destination and body/policy.
     * The query start is ignored. Entries are internal terrain states, not executable movement.
     * @param query goal and full query configuration
     * @return field or an explicit refusal without entries */
    public FlowField flowField(PathQuery query) {
        return withBorrowedHandle(owner -> NativeQueries.execute(nativeFunctions(), query, (request, arena) -> {
            var out = arena.allocate(ADDRESS);
            nativeFunctions().incremental().providerRoutesField(owner, request, out);
            return NativeIncremental.flow(nativeFunctions(), out.get(ADDRESS, 0), arena);
        }));
    }

    /** Configures a complete fine field without a terminal builder call.
     * @param goal destination
     * @param configure query configuration
     * @return field result */
    public FlowField flowField(Vec3 goal, Consumer<QuerySetup> configure) {
        return flowField(PathQuery.between(goal, goal, configure));
    }

    /** Last internal repair counters.
     * @return diagnostics */
    public IncrementalInfo info() {
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var data = NativeStructures.structure(arena, NativeAbi.IncrementalInfo.SIZE);
                nativeFunctions().incremental().providerRoutesInfo(owner, data);
                return NativeIncremental.info(data);
            }
        });
    }

    /** Replaces the captured source in the same domain, retaining costs by stable node ID.
     * The new graph is validated on the next query; no old path is returned if capture fails.
     * @param provider next captured generation
     * @return this context */
    public ProviderRoutes source(NavigationProvider provider) {
        Objects.requireNonNull(provider)
                .borrow(
                        nativeFunctions(),
                        next -> withBorrowedHandle(owner -> {
                            nativeFunctions().incremental().providerRoutesSource(owner, next);
                            return null;
                        }));
        return this;
    }

    /** Copies computed costs into an independent mutable context. Immutable terrain is shared;
     * changing the copy's source does not affect the original. Native allocation is O(nodes);
     * the immutable graph topology and terrain remain shared.
     * @return owned independent context */
    public ProviderRoutes copy() {
        return withBorrowedHandle(owner -> {
            try (var arena = Arena.ofConfined()) {
                var output = arena.allocate(ADDRESS);
                nativeFunctions().incremental().providerRoutesCopy(owner, output);
                return new ProviderRoutes(nativeFunctions(), output.get(ADDRESS, 0));
            }
        });
    }

    /** Releases the captured graph and solver state; the source remains retained. */
    public void clear() {
        withBorrowedHandle(owner -> {
            nativeFunctions().incremental().providerRoutesClear(owner);
            return null;
        });
    }
}
