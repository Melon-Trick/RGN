// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.jni.support.NativeQueryContext;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Callback-local view; its lease alone owns the longer-lived workspace arena. */
class FactoryContext implements SearchAlgorithm.Workspace, AutoCloseable {
    // The creating lease exists before C++ can retain create()'s result. Carry
    // it through synchronous consumers too; no additional native global root.
    record ConsumerTarget(SearchAlgorithm.Consumer consumer, FactoryLifecycle.Storage<?> lease) {}
    interface Access {
        long workspace(long token, long bytes, long alignment);
        Status failure(long token);
        Status reject(long token);
        boolean offer(long token, SearchQuery.Step step);
    }
    private static final Access STATIC = new Access() {
        public long workspace(long token, long bytes, long alignment) {
            return FactoryNative.workspace(token, bytes, alignment);
        }
        public Status failure(long token) { return FactoryNative.failure(token); }
        public Status reject(long token) { return FactoryNative.reject(token); }
        public boolean offer(long token, SearchQuery.Step step) {
            return FactoryNative.offer(token, step);
        }
    };
    final FactoryLifecycle.Storage<?> lease;
    private final Access access;
    private final NativeQueryContext scope;
    FactoryContext(FactoryLifecycle.Storage<?> lease, long token) { this(lease, token, STATIC); }
    FactoryContext(FactoryLifecycle.Storage<?> lease, long token, Access access) {
        this.access = access;
        this.lease = lease;
        scope = NativeQueryContext.open(token);
    }
    final long token() { return scope.token(); }
    final SearchQuery.SearchException invalidParent() {
        return new SearchQuery.SearchException(access.reject(token()));
    }
    // Constant work and space. Only a missing response needs a native scope lookup.
    final <T> T requireResult(T result) {
        if (result != null)
            return result;
        var status = access.failure(token());
        if (status != Status.READY)
            throw new SearchQuery.SearchException(status);
        throw new NullPointerException("Missing search callback result");
    }
    @Override
    public long remainingWork() {
        return scope.remainingWork();
    }
    @Override
    public boolean consume(long credits) {
        return scope.consume(credits);
    }
    @Override
    public MemorySegment allocate(long bytes, long alignment) {
        try {
            return scope.allocate(bytes, alignment);
        } catch (NativeQueryContext.ResourceRefusal error) {
            var status = access.failure(token());
            if (status == Status.READY)
                throw error;
            throw new SearchQuery.SearchException(status);
        }
    }
    @Override
    public MemorySegment workspace(long bytes, long alignment) {
        long token = token();
        if (bytes <= 0 || alignment <= 0 || (alignment & (alignment - 1)) != 0)
            throw new IllegalArgumentException("Invalid search workspace size/alignment");
        long address = access.workspace(token, bytes, alignment);
        if (address == 0) {
            var status = access.failure(token);
            if (status == Status.READY)
                throw new IllegalStateException("Missing native workspace");
            throw new SearchQuery.SearchException(status);
        }
        return MemorySegment.ofAddress(address).reinterpret(bytes, lease.memory, null);
    }
    @Override
    public void close() {
        scope.close();
    }
    private static void ready(Status status) {
        if (status != Status.READY)
            throw new SearchQuery.SearchException(status);
    }

    static final class SearchView extends FactoryContext implements SearchAlgorithm.Context {
        SearchView(FactoryLifecycle.Lease lease, long token) { super(lease, token); }
        @Override
        public SearchSpace.Evaluation evaluate(long state) {
            return FactoryNative.evaluate(token(), state);
        }
        @Override
        public SearchSpace.Availability expand(long state, SearchAlgorithm.Consumer consumer) {
            return FactoryNative.expand(
                token(), state, new ConsumerTarget(Objects.requireNonNull(consumer), lease));
        }
        @Override
        public SearchSpace.Availability exhaustion() {
            return FactoryNative.exhaustion(token());
        }
        @Override
        public SearchAlgorithm.Delegate delegate(String strategy, SearchQuery.Limits limits) {
            var result = FactoryNative.delegate(token(), Objects.requireNonNull(strategy),
                                                Objects.requireNonNull(limits));
            ready(result.status());
            return new Delegate(lease, result.id(), result.snapshot());
        }
    }
    private static final class Delegate implements SearchAlgorithm.Delegate {
        private final FactoryLifecycle.Storage<?> parent;
        private final long id;
        private SearchAlgorithm.Snapshot latest;
        Delegate(FactoryLifecycle.Storage<?> parent, long id, SearchAlgorithm.Snapshot initial) {
            this.parent = parent;
            this.id = id;
            latest = initial;
        }
        private long token(SearchAlgorithm.Context context) {
            parent.requireOwner();
            if (!(context instanceof SearchView view))
                throw new IllegalArgumentException("Delegate requires its creating query context");
            if (view.lease != parent)
                throw view.invalidParent();
            return view.token();
        }
        @Override
        public SearchAlgorithm.Snapshot snapshot() {
            parent.requireOwner();
            return latest;
        }
        @Override
        public SearchAlgorithm.Snapshot read(SearchAlgorithm.Context context) {
            return latest = FactoryNative.readDelegate(token(context), id);
        }
        @Override
        public SearchAlgorithm.Snapshot advance(SearchAlgorithm.Context context, long maximum) {
            if (maximum < 0)
                throw new IllegalArgumentException("Negative search slice");
            return latest = FactoryNative.advanceDelegate(token(context), id, maximum);
        }
        @Override
        public SearchAlgorithm.Snapshot cancel(SearchAlgorithm.Context context) {
            return latest = FactoryNative.cancelDelegate(token(context), id);
        }
        @Override
        public Status copy(SearchAlgorithm.Context context, SearchAlgorithm.PathSink output) {
            long token = token(context);
            Objects.requireNonNull(output);
            long size = output.expectedSize();
            if (size < 0)
                throw new IllegalArgumentException("Negative path size");
            var result = FactoryNative.copyDelegate(token, id, output, size);
            latest = FactoryNative.readDelegate(token, id);
            return result;
        }
    }
    static final class Output implements SearchAlgorithm.PathSink {
        private final FactoryContext context;
        private final long expected;
        Output(FactoryContext context, long expected) {
            this.context = context;
            this.expected = expected;
        }
        @Override
        public long expectedSize() {
            context.token();
            return expected;
        }
        @Override
        public boolean offer(SearchQuery.Step step) {
            return context.access.offer(context.token(), Objects.requireNonNull(step));
        }
    }
}
