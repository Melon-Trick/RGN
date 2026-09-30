package fr.vriege.beyondthestar.internal.query;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.query.policy.NativeQueryPolicy;
import fr.vriege.beyondthestar.navigation.query.NavigationPath;
import fr.vriege.beyondthestar.navigation.query.PathQuery;
import fr.vriege.beyondthestar.navigation.query.QueryObserver;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.function.BiFunction;
import java.util.function.Function;

/** Shared query marshalling and temporary lifetime for direct queries and Engine execution. */
public final class NativeQueries {
    private NativeQueries() {}

    public static <T> T execute(
            NativeFunctions functions, PathQuery query, BiFunction<MemorySegment, Arena, T> operation) {
        Objects.requireNonNull(query, "query");
        return withObserver(
                functions, query.observer(), observer -> executeBorrowed(functions, query, observer, operation, true));
    }

    // Async callbacks report through their native result/events, never an admission-time race.
    public static <T> T submit(
            NativeFunctions functions, PathQuery query, BiFunction<MemorySegment, Arena, T> operation) {
        Objects.requireNonNull(query, "query");
        return withObserver(
                functions, query.observer(), observer -> executeBorrowed(functions, query, observer, operation, false));
    }

    public static <T> T withObserver(
            NativeFunctions functions, QueryObserver observer, Function<MemorySegment, T> operation) {
        return observer == null ? operation.apply(MemorySegment.NULL) : observer.borrow(functions, operation);
    }

    private static <T> T executeBorrowed(
            NativeFunctions functions,
            PathQuery query,
            MemorySegment observer,
            BiFunction<MemorySegment, Arena, T> operation,
            boolean synchronous) {
        try (NativeQueryPolicy policy = new NativeQueryPolicy(functions, query.customPolicy());
                Arena arena = Arena.ofConfined()) {
            MemorySegment request = NativeStructures.structure(arena, NativeAbi.ObservedPathQuery.SIZE);
            NativeQueryCodec.writePathQuery(request, 0, query);
            policy.attach(request, 0);
            request.set(JAVA_INT, 0, NativeAbi.ObservedPathQuery.SIZE);
            request.set(ADDRESS, NativeAbi.ObservedPathQuery.OBSERVER, observer);
            NativeQueryCodec.writeTraversalCosts(
                    request, NativeAbi.ObservedPathQuery.COSTS, query.policy().traversal());
            if (!synchronous) return operation.apply(request, arena);
            T result;
            try {
                result = operation.apply(request, arena);
            } catch (RuntimeException | Error failure) {
                policy.rethrowFailure();
                throw failure;
            }
            try {
                policy.rethrowFailure();
                return result;
            } catch (RuntimeException | Error failure) {
                // A failed query can still return an owned diagnostic result.
                if (result instanceof NativeResource resource) {
                    try {
                        resource.close();
                    } catch (RuntimeException | Error cleanupFailure) {
                        failure.addSuppressed(cleanupFailure);
                    }
                }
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
