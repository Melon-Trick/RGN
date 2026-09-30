package fr.vriege.beyondthestar.navigation.planners;

import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.geometry.Vec3;
import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QuerySetup;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Consumer;

/** Independently retained planner. Host implementations must be thread-safe. */
@SuppressWarnings("exports")
public final class NavigationPlanner extends NativeResource {
    /** Infrastructure constructor.
     * @param functions native runtime
     * @param handle owned handle
     * @hidden */
    public NavigationPlanner(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }
    /** Queries a volume through this implementation.
     * @param volume input world
     * @param query full policy
     * @return owned path */
    public NavigationPath findPath(NavigationVolume volume, PathQuery query) {
        Objects.requireNonNull(query);
        var world = handleOf(Objects.requireNonNull(volume));
        return withBorrowedHandle(owner -> NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().planner().plannerFindPath(owner, world, request, arena)));
    }
    /** Compiles and independently retains the planner, policy and observer.
     * @param configure complete immutable query policy selection
     * @return owned reusable native pipeline
     */
    public QueryPipeline compile(Consumer<QuerySetup> configure) {
        return compile(PathQuery.between(Vec3.ZERO, Vec3.ZERO, configure));
    }
    /** Compiles query settings. Endpoints are supplied separately on each execution.
     * @param query policy and execution owners
     * @return owned reusable native pipeline
     */
    public QueryPipeline compile(PathQuery query) {
        return withBorrowedHandle(owner -> NativeQueries.execute(
                nativeFunctions(),
                query,
                (request, arena) -> NativeHandles.adopt(
                        nativeFunctions().planner().pipelineCreate(owner, request, arena),
                        value -> new QueryPipeline(nativeFunctions(), value),
                        nativeFunctions().planner()::pipelineDestroy)));
    }
    /** Returns built-in identity, empty for host algorithms.
     * @return algorithm */
    public Optional<SearchAlgorithm> algorithm() {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_INT);
            nativeFunctions().planner().plannerGetAlgorithm(handle(), output);
            int value = output.get(JAVA_INT, 0);
            return value == 0 ? Optional.empty() : Optional.of(SearchAlgorithm.values()[value - 1]);
        }
    }
    /** Returns copied diagnostic name.
     * @return name */
    public String name() {
        return NativeHandles.name(handle(), nativeFunctions().planner()::plannerCopyName);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().planner().plannerDestroy(value);
    }
}
