// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchChanges;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Revision;
import rgn.support.Status;

/** Public incremental contract over one native session, without a Java solver or batch copy. */
public final class BoundIncrementalQuery implements IncrementalQuery {
    private final Thread owner = Thread.currentThread();
    private final NativeRawQuery peer;
    private Throwable diagnostic;
    private boolean closed;

    private BoundIncrementalQuery(NativeRawQuery peer, Throwable diagnostic) {
        this.peer = peer;
        this.diagnostic = diagnostic;
    }

    public static Build open(RevisableSearchGraph graph, Open input) {
        return open(null, graph, input);
    }
    static Build open(NativeRegistries registries, RevisableSearchGraph graph, Open input) {
        Objects.requireNonNull(graph);
        Objects.requireNonNull(input);
        if (NativeRawQuery.ownerCallActive())
            return new Build(new Report(QueryReports.refusal(Status.REENTRANT), new Revision(0, 0),
                                        0, 0, 0, 0, 0),
                             Optional.empty());
        var limits = QueryReports.limits(input.work(), input.maximumKeyBytes(),
                                         input.maximumOutputBytes(), input.transport(), true);
        var built = registries == null
                        ? NativeRawQuery.openIncremental(graph, input.strategy(), input.request(),
                                                         input.limits(), limits)
                        : NativeRawQuery.openIncremental(registries, graph, input.strategy(),
                                                         input.request(), input.limits(), limits);
        boolean transferred = false;
        try {
            var report = report(built.report(),
                                built.query().isPresent() ? Status.READY : built.report().status());
            var query = built.query().map(value
                                          -> (IncrementalQuery) new BoundIncrementalQuery(
                                              value, built.report().failure().orElse(null)));
            var result = new Build(report, query);
            transferred = true;
            return result;
        } finally {
            if (!transferred)
                built.query().ifPresent(NativeRawQuery::close);
        }
    }

    private static Report report(RawValues.IncrementalReport value, Status status) {
        var facts = value.search();
        return new Report(
            QueryReports.report(facts.search(), value.metrics(), value.failure(), status),
            facts.graph(), facts.episode(), facts.totalWork(), facts.peakScratchBytes(),
            facts.pendingChangedStates(), value.metrics().grantWork());
    }
    private Report observe(RawValues.IncrementalReport value, Status status) {
        if (diagnostic == null)
            diagnostic = value.failure().orElse(null);
        return report(value, status);
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Incremental query belongs to another thread");
    }
    private void active() {
        requireOwner();
        if (closed)
            throw new IllegalStateException("Incremental query is closed");
        if (NativeRawQuery.ownerCallActive())
            throw new SearchException(Status.REENTRANT);
    }
    @Override
    public Report read() {
        active();
        return observe(peer.readIncremental(), Status.READY);
    }
    @Override
    public Report advance(long maximum) {
        if (maximum < 0)
            throw new IllegalArgumentException("Negative step slice");
        active();
        var value = peer.advanceIncremental(maximum);
        return observe(value, QueryReports.phase(value.search().search().status()));
    }
    @Override
    public Report cancel() {
        active();
        var value = peer.cancelIncremental();
        return observe(value, QueryReports.phase(value.search().search().status()));
    }
    @Override
    public Copy copyPath() {
        active();
        var copy = peer.copyIncremental();
        var value = copy.report();
        var status = value.status();
        if (status == Status.REFUSED && value.search().search().status() != SearchQuery.Phase.FOUND)
            status = Status.ABSENT;
        return new Copy(observe(value, status), copy.requiredSteps(), copy.path());
    }
    private Mutation mutation(NativeRawQuery.Mutation value) {
        return new Mutation(value.status(), value.disposition(), value.problem(), value.work(),
                            observe(value.current(), value.status()));
    }
    private void mutation(IncrementalQuery.Request request, long work) {
        Objects.requireNonNull(request);
        if (work < 0)
            throw new IllegalArgumentException("Negative episode grant");
        active();
    }
    @Override
    public Mutation update(RevisableSearchGraph graph, SearchChanges changes, Request request,
                           long work) {
        Objects.requireNonNull(graph);
        Objects.requireNonNull(changes);
        mutation(request, work);
        if (!(changes instanceof BoundSearchChanges batch))
            throw new IllegalArgumentException("An RGN JNI change owner is required");
        return mutation(peer.update(graph, batch.nativeValue(), request, work));
    }
    @Override
    public Mutation reanchor(Request request, long work) {
        mutation(request, work);
        return mutation(peer.reanchor(request, work));
    }
    @Override
    public Mutation refresh(Request request, long work) {
        mutation(request, work);
        return mutation(peer.refresh(request, work));
    }
    @Override
    public Optional<Throwable> callbackFailure() {
        requireOwner();
        return Optional.ofNullable(diagnostic);
    }
    @Override
    public void close() {
        requireOwner();
        if (closed)
            return;
        active();
        peer.close();
        closed = true;
        if (diagnostic == null)
            diagnostic = peer.closedFailureValue();
    }
}
