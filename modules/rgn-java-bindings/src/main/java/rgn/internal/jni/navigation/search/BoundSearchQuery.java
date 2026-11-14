// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;
import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;
/** Public value/exception policy over one JNI owner; no search, native handle or grant here. */
public final class BoundSearchQuery implements SearchQuery {
    private final Thread owner = Thread.currentThread();
    private final NativeRawQuery peer;
    private boolean closed;
    private Throwable diagnostic;
    private BoundSearchQuery(NativeRawQuery peer, Throwable diagnostic) {
        this.peer = peer;
        this.diagnostic = diagnostic;
    }
    public static Build open(SearchSpace source, Request input) {
        return open(null, source, input);
    }
    static Build open(NativeRegistries registries, SearchSpace source, Request input) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(input);
        if (NativeRawQuery.ownerCallActive())
            return new Build(QueryReports.refusal(Status.REENTRANT), Optional.empty());
        var limits = QueryReports.limits(input.work(), input.maximumKeyBytes(),
                                         input.maximumOutputBytes(), input.transport(), false);
        var built = registries == null
                        ? NativeRawQuery.openStatic(source, input.strategy(), input.initial(),
                                                    input.limits(), limits)
                        : NativeRawQuery.openStatic(registries, source, input.strategy(),
                                                    input.initial(), input.limits(), limits);
        boolean transferred = false;
        try {
            var report = report(built.report(),
                                built.query().isPresent() ? Status.READY : built.report().status());
            if (built.query().isEmpty() && built.report().failure().isEmpty())
                report = new Report(report.status(), report.revision(), Phase.INVALID_SOURCE,
                                    report.pathSize(), report.cost(), report.statistics(),
                                    report.outputPeakBytes(), report.transportControlBytes(),
                                    report.wireBytes(), report.callbackFailure());
            var query = built.query().map(value
                                          -> (SearchQuery) new BoundSearchQuery(
                                              value, built.report().failure().orElse(null)));
            var result = new Build(report, query);
            transferred = true;
            return result;
        } finally {
            if (!transferred)
                built.query().ifPresent(NativeRawQuery::close);
        }
    }
    private static Report report(RawValues.StaticReport value, Status code) {
        return QueryReports.report(value.search(), value.metrics(), value.failure(), code);
    }
    private Report observe(RawValues.StaticReport value, Status code) {
        // Synchronous operations are the only cause publishers. Keep a copied
        // first-cause view for pure inspection, including inside a callback;
        // this owns no native state/grant and never reenters the peer.
        if (diagnostic == null)
            diagnostic = value.failure().orElse(null);
        return report(value, code);
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner)
            throw new WrongThreadException("Search query belongs to another thread");
    }
    private void active() {
        requireOwner();
        if (closed)
            throw new IllegalStateException("Search query is closed");
        if (NativeRawQuery.ownerCallActive())
            throw new SearchException(Status.REENTRANT);
    }
    @Override
    public Report read() {
        active();
        return observe(peer.readStatic(), Status.READY);
    }
    @Override
    public Report advance(long maximum) {
        if (maximum < 0)
            throw new IllegalArgumentException("Negative expansion slice");
        active();
        var value = peer.advanceStatic(maximum);
        return observe(value, QueryReports.phase(value.search().status()));
    }
    @Override
    public Report cancel() {
        active();
        var value = peer.cancelStatic();
        return observe(value, QueryReports.phase(value.search().status()));
    }
    @Override
    public Copy copyPath() {
        active();
        var copy = peer.copyStatic();
        var value = copy.report();
        var code = value.status();
        if (code == Status.REFUSED && value.search().status() != Phase.FOUND)
            code = Status.ABSENT;
        return new Copy(observe(value, code), copy.requiredSteps(), copy.path());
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
