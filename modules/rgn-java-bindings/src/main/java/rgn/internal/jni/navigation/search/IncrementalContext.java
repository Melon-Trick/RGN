// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Callback-local typed graph/mutation views over the same native planning session. */
final class IncrementalContext extends FactoryContext implements IncrementalAlgorithm.Context {
    static final Access ACCESS = new Access() {
        public long workspace(long token, long bytes, long alignment) {
            return IncrementalNative.workspace(token, bytes, alignment);
        }
        public Status failure(long token) { return IncrementalNative.failure(token); }
        public Status reject(long token) { return IncrementalNative.reject(token); }
        public boolean offer(long token, SearchQuery.Step step) {
            return IncrementalNative.offer(token, step);
        }
    };
    record
        ConsumerTarget(IncrementalAlgorithm.Consumer consumer, FactoryLifecycle.Storage<?> lease) {}
    IncrementalContext(IncrementalLifecycle.Lease lease, long token) {
        super(lease, token, ACCESS);
    }
    private static void ready(Status code) {
        if (code != Status.READY)
            throw new SearchQuery.SearchException(code);
    }
    @Override
    public RevisableSearchGraph.Presence presence(long state) {
        return IncrementalNative.presence(token(), state);
    }
    @Override
    public RevisableSearchGraph.Bound estimate(long from, long to) {
        return IncrementalNative.estimate(token(), from, to);
    }
    @Override
    public SearchSpace.Availability arcs(long state, RevisableSearchGraph.Adjacency direction,
                                         IncrementalAlgorithm.Consumer consumer) {
        return IncrementalNative.arcs(token(), state, Objects.requireNonNull(direction),
                                      new ConsumerTarget(Objects.requireNonNull(consumer), lease));
    }
    @Override
    public long changedState(long index) {
        if (index < 0)
            throw new IllegalArgumentException("Negative change index");
        long token = token();
        long value = IncrementalNative.changedState(token, index);
        ready(IncrementalNative.failure(token));
        return value;
    }
    @Override
    public long remainingSteps() {
        return IncrementalNative.remainingSteps(token());
    }
    @Override
    public IncrementalAlgorithm.Delegate delegate(String key, IncrementalQuery.Limits limits) {
        var result = IncrementalNative.delegate(token(), Objects.requireNonNull(key),
                                                Objects.requireNonNull(limits));
        ready(result.status());
        return new Delegate(lease, result.id(), report(result.report(), result.grantWork()));
    }
    private static Status status(SearchQuery.Phase phase) {
        return switch (phase) {
            case IN_PROGRESS, FOUND -> Status.READY;
            case NO_PATH -> Status.NO_PATH;
            case WORK_LIMIT -> Status.WORK_LIMIT;
            case MEMORY_LIMIT, STATE_LIMIT, FRONTIER_LIMIT -> Status.MEMORY_LIMIT;
            case MISSING_DATA -> Status.MISSING_DATA;
            case STALE -> Status.STALE;
            case UNSUPPORTED -> Status.UNSUPPORTED;
            case INVALID_SOURCE -> Status.INVALID;
            case CANCELLED -> Status.CANCELLED;
            case ALLOCATION_FAILURE -> Status.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> Status.CALLBACK_FAILURE;
            case NUMERIC_RANGE -> Status.NUMERIC_RANGE;
        };
    }
    static IncrementalQuery.Report report(IncrementalValues.Report value, long grantWork) {
        var search = value.search();
        // Borrowed delegate view has no output page/wire buffer or independent
        // transport owner. Those three fields are not applicable, structurally zero.
        var copied = new SearchQuery.Report(status(search.status()), search.revision(),
                                            search.status(), search.pathSize(), search.cost(),
                                            search.statistics(), 0, 0, 0, Optional.empty());
        return new IncrementalQuery.Report(copied, value.graph(), value.episode(),
                                           value.totalWork(), value.peakScratchBytes(),
                                           value.pendingChangedStates(), grantWork);
    }
    private static final class Delegate implements IncrementalAlgorithm.Delegate {
        private final FactoryLifecycle.Storage<?> parent;
        private final long id;
        private IncrementalQuery.Report latest;
        Delegate(FactoryLifecycle.Storage<?> parent, long id, IncrementalQuery.Report report) {
            this.parent = parent;
            this.id = id;
            latest = report;
        }
        private long token(IncrementalAlgorithm.Context context) {
            parent.requireOwner();
            if (!(context instanceof IncrementalContext view))
                throw new IllegalArgumentException(
                    "Delegate requires its creating incremental context");
            if (view.lease != parent)
                throw view.invalidParent();
            return view.token();
        }
        private IncrementalQuery.Report update(IncrementalValues.DelegateReport value) {
            if (value.id() != id) {
                ready(value.status());
                throw new IllegalStateException("Missing delegated query identity");
            }
            latest = report(value.report(), value.grantWork());
            ready(value.status());
            return latest;
        }
        @Override
        public IncrementalQuery.Report snapshot() {
            parent.requireOwner();
            return latest;
        }
        @Override
        public IncrementalQuery.Report read(IncrementalAlgorithm.Context context) {
            return update(IncrementalNative.readDelegate(token(context), id));
        }
        @Override
        public IncrementalQuery.Report advance(IncrementalAlgorithm.Context context, long maximum) {
            if (maximum < 0)
                throw new IllegalArgumentException("Negative incremental slice");
            return update(IncrementalNative.advanceDelegate(token(context), id, maximum));
        }
        @Override
        public IncrementalQuery.Report cancel(IncrementalAlgorithm.Context context) {
            return update(IncrementalNative.cancelDelegate(token(context), id));
        }
        @Override
        public IncrementalQuery.Mutation mutate(IncrementalAlgorithm.Context context) {
            var value = IncrementalNative.mutateDelegate(token(context), id);
            ready(value.status());
            latest = report(value.current(), value.grantWork());
            return new IncrementalQuery.Mutation(value.status(), value.disposition(),
                                                 value.problem(), value.work(), latest);
        }
        @Override
        public Status copy(IncrementalAlgorithm.Context context, SearchAlgorithm.PathSink sink) {
            long token = token(context);
            Objects.requireNonNull(sink);
            long expected = sink.expectedSize();
            if (expected < 0)
                throw new IllegalArgumentException("Negative expected path length");
            Status code = IncrementalNative.copyDelegate(token, id, sink, expected);
            update(IncrementalNative.readDelegate(token, id));
            return code;
        }
        @Override
        public Status release(IncrementalAlgorithm.Context context) {
            return IncrementalNative.releaseDelegate(token(context), id);
        }
    }
}
