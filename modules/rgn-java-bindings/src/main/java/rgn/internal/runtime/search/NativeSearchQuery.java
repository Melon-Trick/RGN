// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.ref.Reference;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchOpenInput;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.ffm.RgnSearchReport;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.search.SearchSourceWire;
import rgn.internal.transport.search.SearchAlgorithmWire.Diagnostic;
import rgn.internal.transport.search.SearchWire;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Owns one C query/source-stub scope, never a second solver or graph. */
public final class NativeSearchQuery implements SearchQuery {
    private final Thread owner = Thread.currentThread();
    private final Arena lifetime;
    private final Request request;
    private SearchSourceWire source;
    private NativeSearchRegistry registry;
    private Diagnostic diagnostic;
    private Throwable closedFailure;
    private MemorySegment handle = MemorySegment.NULL;
    private Report latest;
    private boolean busy;
    private NativeSearchQuery(Request request, Arena lifetime) {
        this.request = request;
        this.lifetime = lifetime;
    }
    public static Build open(SearchSpace host, Request request) {
        return open(host, request, null);
    }
    static Build open(SearchSpace host, Request request, NativeSearchRegistry.Borrow selected) {
        var lifetime = Arena.ofConfined();
        var result = new NativeSearchQuery(request, lifetime);
        if (selected != null) { result.registry = selected.root(); result.diagnostic = selected.diagnostic(); }
        boolean transferred = false;
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, request.transport().maximumWireBytes());
            try {
                var input = RgnSearchOpenInput.allocate(wire);
                var output = RgnSearchReport.allocate(wire);
                var address = wire.allocate(ValueLayout.ADDRESS);
                wire.key(RgnSearchOpenInput.strategy(input), request.strategy(), request.maximumKeyBytes());
                result.source = new SearchSourceWire(host, lifetime, wire, RgnSearchOpenInput.source(input),
                    request.transport().maximumCallbackBytes());
                RgnSearchOpenInput.initial(input, request.initial());
                RgnSearchOpenInput.work(input, request.work());
                SearchWire.limits(RgnSearchOpenInput.limits(input), request.limits());
                RgnSearchOpenInput.maximumKeyBytes(input, request.maximumKeyBytes());
                RgnSearchOpenInput.maximumOutputBytes(input, request.maximumOutputBytes());
                Status status;
                try {
                    status = NativeStatus.decode(selected == null ? RgnNative.rgnSearchOpen(input, address, output)
                        : RgnNative.rgnSearchOpenWithRegistry(selected.handle(), input, address, output));
                } finally {
                    result.handle = address.get(ValueLayout.ADDRESS, 0);
                }
                result.latest = status == Status.REENTRANT
                    ? result.refusal(status, wire.used())
                    : SearchWire.report(status, output, wire.used(), result.failure());
                if (status != Status.READY) return new Build(result.latest, Optional.empty());
                if (result.handle.address() == 0) throw new LinkageError("RGN returned no search owner");
                var published = new Build(result.latest, Optional.of(result));
                transferred = true;
                return published;
            } catch (SearchException refusal) {
                return new Build(result.refusal(refusal.status(), wire.used()), Optional.empty());
            }
        } finally {
            if (!transferred) {
                // This owner has no authority/dependents and remains on its native
                // thread outside any downcall: C destruction cannot refuse it.
                if (result.handle.address() != 0)
                    RgnNative.rgnSearchQueryDestroy(result.handle);
                lifetime.close();
            }
        }
    }
    private Throwable failure() {
        if (source != null && source.failure() != null) return source.failure();
        return diagnostic == null ? closedFailure : diagnostic.failure();
    }
    private Report refusal(Status status, long bytes) {
        return SearchWire.refusal(status, latest, bytes, failure());
    }
    private void requireOwner() {
        if (Thread.currentThread() != owner) throw new WrongThreadException("Search query belongs to another thread");
    }
    private void enter() {
        requireOwner();
        if (handle.address() == 0) throw new IllegalStateException("Search query is closed");
        if (busy) throw new SearchException(Status.REENTRANT);
        busy = true;
    }
    @FunctionalInterface private interface Operation { int call(MemorySegment report); }
    private Report operate(Operation operation) {
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, request.transport().maximumWireBytes());
            try (var selected = registry == null ? null : NativeSearchRegistry.borrow(registry, diagnostic)) {
                var output = RgnSearchReport.allocate(wire);
                var status = NativeStatus.decode(operation.call(output));
                if (status == Status.REENTRANT) return refusal(status, wire.used());
                latest = SearchWire.report(status, output, wire.used(), failure());
                return latest;
            } catch (SearchException refusal) {
                return refusal(refusal.status(), wire.used());
            }
        } finally { Reference.reachabilityFence(this); busy = false; }
    }
    @Override public Report read() { return operate(output -> RgnNative.rgnSearchQueryRead(handle, output)); }
    @Override public Report advance(long maximumExpansions) {
        if (maximumExpansions < 0) throw new IllegalArgumentException("Negative expansion slice");
        return operate(output -> RgnNative.rgnSearchQueryAdvance(handle, maximumExpansions, output));
    }
    @Override public Report cancel() { return operate(output -> RgnNative.rgnSearchQueryCancel(handle, output)); }
    @Override public Copy copyPath() {
        enter();
        long required = 0;
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, request.transport().maximumWireBytes());
            try (var selected = registry == null ? null : NativeSearchRegistry.borrow(registry, diagnostic)) {
                var output = RgnSearchReport.allocate(wire);
                var status = NativeStatus.decode(RgnNative.rgnSearchQueryRead(handle, output));
                if (status != Status.READY) return new Copy(refusal(status, wire.used()), 0, List.of());
                latest = SearchWire.report(status, output, wire.used(), failure());
                if (latest.phase() != Phase.FOUND)
                    return new Copy(refusal(Status.ABSENT, wire.used()), 0, List.of());
                required = latest.pathSize();
                if (required < 0 || required > request.transport().maximumPathSteps())
                    return new Copy(refusal(Status.MEMORY_LIMIT, wire.used()), required, List.of());
                var count = wire.allocate(ValueLayout.JAVA_LONG);
                var path = RgnSearchPathStep.allocateArray(required, wire);
                // P steps: O(P) native staging/conversion and O(P) Java values,
                // bounded by both wire bytes and maximumPathSteps. Reserve the
                // private list before native copying consumes original credits.
                // No public result appears until every conversion succeeds.
                var steps = new ArrayList<Step>((int)required);
                status = NativeStatus.decode(RgnNative.rgnSearchQueryCopyPath(handle, path, required, count, output));
                if (status == Status.REENTRANT) return new Copy(refusal(status, wire.used()), required, List.of());
                latest = SearchWire.report(status, output, wire.used(), failure());
                long actual = count.get(ValueLayout.JAVA_LONG, 0);
                if (status != Status.READY) return new Copy(latest, actual, List.of());
                if (actual != required) throw new LinkageError("RGN search copy size changed");
                for (int i = 0; i < (int)required; ++i) {
                    var step = RgnSearchPathStep.asSlice(path, i);
                    steps.add(new Step(RgnSearchPathStep.state(step),
                        RgnSearchPathStep.hasAction(step) == 0 ? OptionalLong.empty()
                            : OptionalLong.of(RgnSearchPathStep.action(step)), RgnSearchPathStep.cost(step)));
                }
                // O(1) wrapper over a private list that is never mutated afterward;
                // avoids a second P-entry array. VM headers/allocator costs excluded.
                return new Copy(latest, actual, Collections.unmodifiableList(steps));
            } catch (SearchException refusal) {
                return new Copy(refusal(refusal.status(), wire.used()), required, List.of());
            }
        } finally { Reference.reachabilityFence(this); busy = false; }
    }
    @Override public Optional<Throwable> callbackFailure() {
        requireOwner();
        return Optional.ofNullable(failure());
    }
    @Override public void close() {
        requireOwner();
        if (handle.address() == 0) return;
        if (busy) throw new SearchException(Status.REENTRANT);
        busy = true;
        var registryRoot = registry;
        var sourceRoot = source;
        try {
            var status = NativeStatus.decode(RgnNative.rgnSearchQueryDestroy(handle));
            if (status != Status.READY) throw new SearchException(status);
            handle = MemorySegment.NULL;
            closedFailure = failure();
            lifetime.close();
            source = null;
            registry = null;
            diagnostic = null;
        } finally {
            Reference.reachabilityFence(registryRoot);
            Reference.reachabilityFence(sourceRoot);
            busy = false;
        }
    }
}
