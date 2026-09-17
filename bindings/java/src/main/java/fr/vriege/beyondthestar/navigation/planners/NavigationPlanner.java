package fr.vriege.beyondthestar.navigation.planners;

import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeHandles;
import fr.vriege.beyondthestar.internal.NativeQueries;
import fr.vriege.beyondthestar.navigation.SearchAlgorithm;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.world.NavigationVolume;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;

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
                (request, arena) -> nativeFunctions().plannerFindPath(owner, world, request, arena)));
    }
    /** Returns built-in identity, empty for host algorithms.
     * @return algorithm */
    public Optional<SearchAlgorithm> algorithm() {
        try (Arena arena = Arena.ofConfined()) {
            var output = arena.allocate(JAVA_INT);
            nativeFunctions().plannerGetAlgorithm(handle(), output);
            int value = output.get(JAVA_INT, 0);
            return value == 0 ? Optional.empty() : Optional.of(SearchAlgorithm.values()[value - 1]);
        }
    }
    /** Returns copied diagnostic name.
     * @return name */
    public String name() {
        return NativeHandles.name(handle(), nativeFunctions()::plannerCopyName);
    }

    @Override
    protected void destroy(MemorySegment value) {
        nativeFunctions().plannerDestroy(value);
    }
}
