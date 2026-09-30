package fr.vriege.beyondthestar.navigation.query;

import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_INT;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

import fr.vriege.beyondthestar.internal.calls.NativeFunctions;
import fr.vriege.beyondthestar.internal.framework.abi.NativeAbi;
import fr.vriege.beyondthestar.internal.framework.memory.NativeStructures;
import fr.vriege.beyondthestar.internal.framework.ownership.NativeHandles;
import fr.vriege.beyondthestar.internal.query.NativeQueries;
import fr.vriege.beyondthestar.runtime.NativeResource;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Optional;
import java.util.concurrent.locks.ReentrantLock;
import java.util.function.Function;

/** One-shot native batch. Execute synchronously once; cancellation may come from another thread.
 * Results are independent of execution order. A provider revision change invalidates the whole lot.
 * Native query failures, including host callback failures, are reported per entry. */
@SuppressWarnings("exports")
public final class PathBatch extends NativeResource {
    private final ReentrantLock operations = new ReentrantLock();

    private PathBatch(NativeFunctions functions, MemorySegment handle) {
        super(functions, handle);
    }

    /** Entry with an independently owned optional route, to close explicitly.
     * @param status exact native outcome
     * @param path owned route, including a partial route when available */
    public record Entry(PathResultStatus status, Optional<NavigationPath> path) implements AutoCloseable {
        @Override
        public void close() {
            path.ifPresent(NavigationPath::close);
        }
    }

    /** Infrastructure admission. No search runs until execute().
     * @param functions runtime
     * @param provider borrowed provider
     * @param queries inputs
     * @param config limits
     * @return owned batch
     * @hidden */
    public static PathBatch create(
            NativeFunctions functions, MemorySegment provider, List<PathQuery> queries, PathBatchConfig config) {
        var inputs = List.copyOf(queries);
        if (inputs.size() > config.maximumQueries()) throw new IllegalArgumentException("batch request quota exceeded");
        try (var arena = Arena.ofConfined()) {
            var settings = NativeStructures.structure(arena, NativeAbi.PathBatchSettings.SIZE);
            settings.set(JAVA_LONG, NativeAbi.PathBatchSettings.MAXIMUM_QUERIES, config.maximumQueries());
            settings.set(JAVA_LONG, NativeAbi.PathBatchSettings.MAXIMUM_RESULT_BYTES, config.maximumResultBytes());
            settings.set(JAVA_LONG, NativeAbi.PathBatchSettings.WORKER_COUNT, config.workerCount());
            var batch = NativeHandles.adopt(
                    functions.batch().batchCreate(provider, settings, arena),
                    value -> new PathBatch(functions, value),
                    functions.batch()::batchDestroy);
            try {
                for (var query : inputs)
                    NativeQueries.submit(functions, query, (request, temporary) -> {
                        functions.batch().batchAdd(batch.handle(), request);
                        return null;
                    });
                return batch;
            } catch (RuntimeException | Error failure) {
                batch.close();
                throw failure;
            }
        }
    }

    private <T> T operation(Function<MemorySegment, T> call) {
        if (!operations.tryLock()) throw new IllegalStateException("batch operation already running");
        try {
            return withBorrowedHandle(call);
        } finally {
            operations.unlock();
        }
    }
    /** Executes the admitted queries once. Backend errors remain individual outcomes. */
    public void execute() {
        operation(owner -> {
            nativeFunctions().batch().batchExecute(owner);
            return null;
        });
    }
    /** Requests cancellation before or during execution, without replacing per-query cancellation. */
    public void cancel() {
        withBorrowedHandle(owner -> {
            nativeFunctions().batch().batchCancel(owner);
            return null;
        });
    }
    /** Returns admitted request count.
     * @return count */
    public long size() {
        return operation(owner -> {
            try (var arena = Arena.ofConfined()) {
                var out = arena.allocate(JAVA_LONG);
                nativeFunctions().batch().batchCount(owner, out);
                return out.get(JAVA_LONG, 0);
            }
        });
    }
    /** Copies one result after execute() returns. The entry can outlive this batch.
     * @param index original zero-based input index
     * @return owned entry */
    public Entry result(long index) {
        if (index < 0) throw new IllegalArgumentException("negative batch index");
        return operation(owner -> {
            try (var arena = Arena.ofConfined()) {
                var status = arena.allocate(JAVA_INT);
                var path = arena.allocate(ADDRESS);
                nativeFunctions().batch().batchResult(owner, index, status, path);
                var raw = path.get(ADDRESS, 0);
                if (raw.address() == 0)
                    return new Entry(PathResultStatus.values()[status.get(JAVA_INT, 0)], Optional.empty());
                return NativeHandles.adopt(
                        raw,
                        value -> new Entry(
                                PathResultStatus.values()[status.get(JAVA_INT, 0)],
                                Optional.of(new NavigationPath(nativeFunctions(), value))),
                        nativeFunctions().path()::pathDestroy);
            }
        });
    }

    @Override
    protected void destroy(MemorySegment handle) {
        nativeFunctions().batch().batchDestroy(handle);
    }
}
