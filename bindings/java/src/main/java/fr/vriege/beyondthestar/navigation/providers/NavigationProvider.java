package fr.vriege.beyondthestar.navigation.providers;

import fr.vriege.beyondthestar.internal.NativeFunctions;
import fr.vriege.beyondthestar.internal.NativeQueries;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryableNavigation;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.MemorySegment;
import java.util.Objects;

/** Retained native provider, queryable directly or registered in an Engine. */
@SuppressWarnings("exports")
public final class NavigationProvider extends NativeResource implements QueryableNavigation {
    /** Infrastructure constructor.
     * @param functions native runtime
     * @param handle owned provider
     * @hidden */
    public NavigationProvider(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    @Override
    public NavigationPath findPath(PathQuery query) {
        Objects.requireNonNull(query, "query");
        return withBorrowedHandle(owner -> NativeQueries.findPath(
                nativeFunctions(),
                query,
                (request, arena) -> nativeFunctions().providerFindPath(owner, request, arena)));
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().providerDestroy(handle);
    }
}
