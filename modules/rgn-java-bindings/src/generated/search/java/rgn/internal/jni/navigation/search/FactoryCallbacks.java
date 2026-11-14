// Generated from the native query roles; do not edit.
package rgn.internal.jni.navigation.search;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;
final class FactoryCallbacks extends NativeCallback {
    private FactoryCallbacks() {}
    private static SearchQuery.Phase refusal(Status code) {
        return switch (code) {
            case WORK_LIMIT -> SearchQuery.Phase.WORK_LIMIT;
            case MEMORY_LIMIT -> SearchQuery.Phase.MEMORY_LIMIT;
            case ALLOCATION_FAILURE -> SearchQuery.Phase.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> SearchQuery.Phase.CALLBACK_FAILURE;
            case MISSING_DATA -> SearchQuery.Phase.MISSING_DATA;
            case STALE -> SearchQuery.Phase.STALE;
            case UNSUPPORTED -> SearchQuery.Phase.UNSUPPORTED;
            case NUMERIC_RANGE -> SearchQuery.Phase.NUMERIC_RANGE;
            case CANCELLED -> SearchQuery.Phase.CANCELLED;
            default -> SearchQuery.Phase.INVALID_SOURCE;
        };
    }
    private static SearchAlgorithm.Snapshot failed(SearchAlgorithm.Input input, Status code) {
        var phase = refusal(code);
        return new SearchAlgorithm.Snapshot(input.revision(), phase, 0, 0, 0, 0, 0);
    }
    static FactoryLifecycle.Lease create(SearchAlgorithm algorithm, SearchAlgorithm.Input input,
                                         long token, FactoryLifecycle life) {
        try {
            return life.create(algorithm, input, token);
        } catch (SearchQuery.SearchException error) {
            return life.refused(input, failed(input, error.status()));
        }
    }
    static SearchAlgorithm.Snapshot initial(FactoryLifecycle.Lease lease) { return lease.initial; }
    static SearchAlgorithm.Snapshot advance(FactoryLifecycle.Lease lease, long token,
                                            long maxExpansions) {
        try (var context = new FactoryContext.SearchView(lease, token)) {
            return Objects.requireNonNull(lease.state.advance(context, maxExpansions));
        } catch (SearchQuery.SearchException error) {
            return failed(lease.input, error.status());
        }
    }
    static Status cancel(FactoryLifecycle.Lease lease) {
        try {
            return Objects.requireNonNull(lease.state.cancel());
        } catch (SearchQuery.SearchException error) {
            return error.status();
        }
    }
    static Status copy(FactoryLifecycle.Lease lease, long token, long expected) {
        try (var context = new FactoryContext.SearchView(lease, token)) {
            return Objects.requireNonNull(
                lease.state.copy(context, new FactoryContext.Output(context, expected)));
        } catch (SearchQuery.SearchException error) {
            return error.status();
        }
    }
    static boolean consumer(FactoryContext.ConsumerTarget target, SearchSpace.Transition transition,
                            long token) {
        try (var context = new FactoryContext(target.lease(), token)) {
            return target.consumer().offer(transition, context);
        } catch (SearchQuery.SearchException error) {
            if (FactoryNative.failure(token) == Status.READY)
                throw error;
            return false;
        }
    }
    static boolean sink(SearchAlgorithm.PathSink output, SearchQuery.Step step) {
        return output.offer(step);
    }
}
