// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;
import java.util.Objects;
import java.util.Optional;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Revision;
import rgn.support.Status;
/** Public value/exception policy over one JNI owner; no search, native handle or grant here. */
public final class BoundSearchQuery implements SearchQuery {
    private final Thread owner = Thread.currentThread();
    private final NativeRawQuery peer;
    private boolean closed;
    private Optional<Throwable> diagnostic = Optional.empty();
    private BoundSearchQuery(NativeRawQuery peer) { this.peer = peer; }
    public static Build open(SearchSpace source, Request input) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(input);
        if (NativeRawQuery.ownerCallActive())
            return new Build(refusal(Status.REENTRANT), Optional.empty());
        var controls = NativeRawQuery.controls();
        // Structural fixed controls, formerly outside the public payload quota.
        // No behavioral default or retry: all variable caps come from the request.
        long fixed = Math.addExact(controls.peerBytes(), Math.addExact(controls.staticSourceBytes(),
                                                                       controls.grantBytes()));
        var limits = new RawValues.Limits(
            input.work(), input.maximumKeyBytes(), input.maximumOutputBytes(),
            input.transport().maximumCallbackBytes(), input.transport().maximumWireBytes(), fixed,
            input.transport().maximumPathSteps());
        var built = NativeRawQuery.openStatic(source, input.strategy(), input.initial(),
                                              input.limits(), limits);
        boolean transferred = false;
        try {
            var report = report(built.report(),
                                built.query().isPresent() ? Status.READY : built.report().status());
            if (built.query().isEmpty() && built.report().failure().isEmpty())
                report = new Report(report.status(), report.revision(), Phase.INVALID_SOURCE,
                                    report.pathSize(), report.cost(), report.statistics(),
                                    report.outputPeakBytes(), report.transportControlBytes(),
                                    report.wireBytes(), report.callbackFailure());
            var query = built.query().map(value -> (SearchQuery) new BoundSearchQuery(value));
            var result = new Build(report, query);
            transferred = true;
            return result;
        } finally {
            if (!transferred)
                built.query().ifPresent(NativeRawQuery::close);
        }
    }
    private static Report refusal(Status code) {
        return new Report(code, new Revision(0, 0), Phase.INVALID_SOURCE, 0, 0,
                          new Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), 0, 0, 0, Optional.empty());
    }
    private static Report report(RawValues.StaticReport value, Status code) {
        var search = value.search();
        var memory = value.metrics();
        return new Report(code, search.revision(), search.status(), search.pathSize(),
                          search.cost(), search.statistics(), memory.outputPeakBytes(),
                          memory.controlBytes(), memory.wireBytes(), value.failure());
    }
    private Report observe(RawValues.StaticReport value, Status code) {
        // Synchronous operations are the only cause publishers. Keep a copied
        // first-cause view for pure inspection, including inside a callback;
        // this owns no native state/grant and never reenters the peer.
        if (diagnostic.isEmpty() && value.failure().isPresent())
            diagnostic = value.failure();
        return report(value, code);
    }
    private static Status phase(Phase phase) {
        return switch (phase) {
            case IN_PROGRESS -> Status.PLANNING;
            case FOUND -> Status.READY;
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
        return observe(value, phase(value.search().status()));
    }
    @Override
    public Report cancel() {
        active();
        var value = peer.cancelStatic();
        return observe(value, phase(value.search().status()));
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
        return diagnostic;
    }
    @Override
    public void close() {
        requireOwner();
        if (closed)
            return;
        active();
        peer.close();
        closed = true;
    }
}
