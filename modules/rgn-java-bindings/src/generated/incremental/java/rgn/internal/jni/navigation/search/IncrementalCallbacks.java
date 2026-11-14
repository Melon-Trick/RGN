// Generated incremental callback roles; do not edit.
package rgn.internal.jni.navigation.search;
import java.util.Objects;
import rgn.internal.jni.support.NativeCallback;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.support.Status;
final class IncrementalCallbacks extends NativeCallback {
    private IncrementalCallbacks() {}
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
    private static IncrementalAlgorithm.Snapshot failed(IncrementalAlgorithm.Input input,
                                                        Status code) {
        var phase = refusal(code);
        return new IncrementalAlgorithm.Snapshot(
            new SearchAlgorithm.Snapshot(input.request().revision(), phase, 0, 0, 0, 0, 0), 0, 0,
            0);
    }
    static IncrementalLifecycle.Lease create(IncrementalAlgorithm algorithm,
                                             IncrementalAlgorithm.Input input, long token,
                                             FactoryLifecycle life) {
        try {
            return IncrementalLifecycle.create(life, algorithm, input, token);
        } catch (SearchQuery.SearchException error) {
            return IncrementalLifecycle.refused(life, input, failed(input, error.status()));
        }
    }
    static IncrementalAlgorithm.Snapshot initial(IncrementalLifecycle.Lease lease) {
        return lease.initial;
    }
    static IncrementalAlgorithm.Snapshot advance(IncrementalLifecycle.Lease lease, long token,
                                                 long maximum) {
        try (var context = new IncrementalContext(lease, token)) {
            return Objects.requireNonNull(lease.state.advance(context, maximum));
        } catch (SearchQuery.SearchException error) {
            return failed(lease.input, error.status());
        }
    }
    static IncrementalAlgorithm.Mutation mutate(IncrementalLifecycle.Lease lease, long token,
                                                IncrementalAlgorithm.Change change) {
        try (var context = new IncrementalContext(lease, token)) {
            var result = Objects.requireNonNull(lease.state.mutate(context, change));
            if (result.disposition() == IncrementalQuery.Disposition.ACCEPTED)
                lease.input = new IncrementalAlgorithm.Input(change.graph(), change.request(),
                                                             lease.input.limits());
            return result;
        } catch (SearchQuery.SearchException error) {
            return new IncrementalAlgorithm.Mutation(IncrementalQuery.Disposition.REFUSED,
                                                     refusal(error.status()),
                                                     failed(lease.input, error.status()));
        }
    }
    static Status cancel(IncrementalLifecycle.Lease lease) {
        try {
            return Objects.requireNonNull(lease.state.cancel());
        } catch (SearchQuery.SearchException error) {
            return error.status();
        }
    }
    static Status copy(IncrementalLifecycle.Lease lease, long token, long expected) {
        try (var context = new IncrementalContext(lease, token)) {
            return Objects.requireNonNull(
                lease.state.copy(context, new FactoryContext.Output(context, expected)));
        } catch (SearchQuery.SearchException error) {
            return error.status();
        }
    }
    static boolean consumer(IncrementalContext.ConsumerTarget target, RevisableSearchGraph.Arc arc,
                            long token) {
        try (var context = new FactoryContext(target.lease(), token, IncrementalContext.ACCESS)) {
            return target.consumer().offer(arc, context);
        } catch (SearchQuery.SearchException error) {
            if (IncrementalNative.failure(token) == Status.READY)
                throw error;
            return false;
        }
    }
    static boolean sink(SearchAlgorithm.PathSink output, SearchQuery.Step step) {
        return output.offer(step);
    }
}
