package fr.vriege.beyondthestar.internal;

import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.BiFunction;

/** Shared query marshalling and temporary lifetime for direct queries and Engine execution. */
public final class NativeQueries {
    private NativeQueries() {}

    public static <T> T execute(
            NativeFunctions functions, PathQuery query, BiFunction<MemorySegment, Arena, T> operation) {
        Objects.requireNonNull(query, "query");
        try (NativeQueryPolicy policy = new NativeQueryPolicy(functions, query.customPolicy());
                Arena arena = Arena.ofConfined()) {
            MemorySegment request = NativeMemory.structure(arena, NativeMemory.PATH_QUERY_SIZE);
            NativeMemory.writePathQuery(request, 0, query);
            policy.attach(request, 0);
            try {
                T result = operation.apply(request, arena);
                policy.rethrowFailure();
                return result;
            } catch (RuntimeException failure) {
                policy.rethrowFailure();
                throw failure;
            }
        }
    }

    public static NavigationPath findPath(
            NativeFunctions functions, PathQuery query, BiFunction<MemorySegment, Arena, MemorySegment> operation) {
        return execute(
                functions, query, (request, arena) -> new NavigationPath(functions, operation.apply(request, arena)));
    }
}
