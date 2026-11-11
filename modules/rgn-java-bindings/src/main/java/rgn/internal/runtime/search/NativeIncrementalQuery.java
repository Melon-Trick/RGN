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
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnIncrementalOpenInput;
import rgn.internal.ffm.RgnIncrementalRequest;
import rgn.internal.ffm.RgnIncrementalReport;
import rgn.internal.ffm.RgnIncrementalUpdateReport;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.search.IncrementalGraphWire;
import rgn.internal.transport.search.IncrementalWire;
import rgn.internal.transport.search.SearchWire;
import rgn.internal.transport.search.SearchCallbackState.Diagnostic;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchChanges;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Status;

/** Owns one native session and its current snapshot stubs; no search math. */
public final class NativeIncrementalQuery implements IncrementalQuery {
    private final Thread owner = Thread.currentThread();
    private final Open input;
    private MemorySegment handle = MemorySegment.NULL;
    private IncrementalGraphWire source, uncertain;
    private Throwable firstFailure;
    private NativeIncrementalRegistry registry;
    private Diagnostic diagnostic;
    private Report latest;
    private boolean busy, poisoned;
    private NativeIncrementalQuery(Open input) { this.input = input; }
    public static Build open(RevisableSearchGraph graph, Open input) {
        return open(graph, input, null);
    }
    static Build open(RevisableSearchGraph graph, Open input, NativeIncrementalRegistry.Borrow selected) {
        var result = new NativeIncrementalQuery(input);
        if (selected != null) { result.registry = selected.root(); result.diagnostic = selected.diagnostic(); }
        var lifetime = Arena.ofConfined();
        boolean transferred = false;
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, input.transport().maximumWireBytes());
            try {
                var value = RgnIncrementalOpenInput.allocate(wire);
                var out = RgnIncrementalReport.allocate(wire);
                var address = wire.allocate(ValueLayout.ADDRESS);
                wire.key(RgnIncrementalOpenInput.strategy(value), input.strategy(), input.maximumKeyBytes());
                result.source = new IncrementalGraphWire(graph, lifetime, wire, input.transport().maximumCallbackBytes());
                RgnIncrementalOpenInput.graph(value, result.source.graph());
                IncrementalWire.request(RgnIncrementalOpenInput.request(value), input.request());
                IncrementalWire.limits(RgnIncrementalOpenInput.limits(value), input.limits());
                RgnIncrementalOpenInput.work(value, input.work());
                RgnIncrementalOpenInput.maximumKeyBytes(value, input.maximumKeyBytes());
                RgnIncrementalOpenInput.maximumOutputBytes(value, input.maximumOutputBytes());
                Status status;
                try { status = NativeStatus.decode(selected == null ? RgnNative.rgnIncrementalOpen(value, address, out)
                    : RgnNative.rgnIncrementalOpenWithRegistry(selected.handle(), value, address, out)); }
                finally { result.handle = address.get(ValueLayout.ADDRESS, 0); }
                result.latest = status == Status.REENTRANT ? result.refusal(status, wire.used())
                    : IncrementalWire.report(status, out, wire.used(), result.failure());
                if (status != Status.READY) return new Build(result.latest, Optional.empty());
                if (result.handle.address() == 0) throw new LinkageError("RGN returned no incremental owner");
                var build = new Build(result.latest, Optional.of(result));
                transferred = true;
                return build;
            } catch (SearchException refusal) {
                return new Build(result.refusal(refusal.status(), wire.used()), Optional.empty());
            }
        } finally {
            if (!transferred) {
                if (result.handle.address() != 0) RgnNative.rgnIncrementalDestroy(result.handle);
                lifetime.close();
            }
        }
    }
    private Throwable failure() {
        if (firstFailure == null && source != null) firstFailure = source.failure();
        if (firstFailure == null && uncertain != null) firstFailure = uncertain.failure();
        if (firstFailure == null && diagnostic != null) firstFailure = diagnostic.failure();
        return firstFailure;
    }
    private Report refusal(Status status, long bytes) { return IncrementalWire.refusal(status, latest, bytes, failure()); }
    private void checkOwner() {
        if (Thread.currentThread() != owner) throw new WrongThreadException("Incremental query belongs to another thread");
    }
    private void enter() {
        checkOwner();
        if (handle.address() == 0) throw new IllegalStateException("Incremental query is closed");
        if (busy) throw new SearchException(Status.REENTRANT);
        if (poisoned) throw new IllegalStateException("Uncertain native call: only close is allowed");
        busy = true;
    }
    @FunctionalInterface private interface Operation { int call(MemorySegment out); }
    private Report operate(Operation operation) {
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, input.transport().maximumWireBytes());
            try (var selected = registry == null ? null : NativeIncrementalRegistry.borrow(registry, diagnostic)) {
                var out = RgnIncrementalReport.allocate(wire);
                var status = NativeStatus.decode(operation.call(out));
                if (status == Status.REENTRANT) return refusal(status, wire.used());
                latest = IncrementalWire.report(status, out, wire.used(), failure());
                return latest;
            } catch (SearchException refusal) { return refusal(refusal.status(), wire.used()); }
        } finally { Reference.reachabilityFence(this); busy = false; }
    }
    @Override public Report read() { return operate(out -> RgnNative.rgnIncrementalRead(handle, out)); }
    @Override public Report advance(long steps) {
        if (steps < 0) throw new IllegalArgumentException("Negative step slice");
        return operate(out -> RgnNative.rgnIncrementalAdvance(handle, steps, out));
    }
    @Override public Report cancel() { return operate(out -> RgnNative.rgnIncrementalCancel(handle, out)); }
    private Mutation refusedMutation(Status status, long bytes) {
        var problem = switch (status) {
            case MEMORY_LIMIT -> SearchQuery.Phase.MEMORY_LIMIT;
            case WORK_LIMIT -> SearchQuery.Phase.WORK_LIMIT;
            case REENTRANT -> SearchQuery.Phase.IN_PROGRESS;
            default -> SearchQuery.Phase.INVALID_SOURCE;
        };
        return new Mutation(status, status == Status.REENTRANT ? Disposition.BUSY : Disposition.REFUSED,
            problem, 0, refusal(status, bytes));
    }
    private Mutation mutate(RevisableSearchGraph graph, SearchChanges changes, Request request, long work, int operation) {
        Objects.requireNonNull(request);
        if (work < 0) throw new IllegalArgumentException("Negative episode grant");
        enter();
        IncrementalGraphWire candidate = null;
        Arena candidateLifetime = null;
        boolean entered = false;
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, input.transport().maximumWireBytes());
            try (var selected = registry == null ? null : NativeIncrementalRegistry.borrow(registry, diagnostic);
                 var batch = changes == null ? null : NativeSearchChanges.borrow(changes)) {
                var out = RgnIncrementalUpdateReport.allocate(wire);
                var value = RgnIncrementalRequest.allocate(wire);
                IncrementalWire.request(value, request);
                if (graph != null) {
                    candidateLifetime = Arena.ofConfined();
                    candidate = new IncrementalGraphWire(graph, candidateLifetime, wire, input.transport().maximumCallbackBytes());
                }
                int code;
                entered = true;
                if (operation == 0) code = RgnNative.rgnIncrementalUpdate(handle, candidate.graph(), batch.handle(), value, work, out);
                else if (operation == 1) code = RgnNative.rgnIncrementalReanchor(handle, value, work, out);
                else code = RgnNative.rgnIncrementalRefresh(handle, value, work, out);
                var status = NativeStatus.decode(code);
                if (status == Status.REENTRANT) { entered = false; return refusedMutation(status, wire.used()); }
                var disposition = IncrementalWire.disposition(RgnIncrementalUpdateReport.status(out));
                if (firstFailure == null && candidate != null) firstFailure = candidate.failure();
                if (disposition == Disposition.ACCEPTED && candidate != null) {
                    var old = source;
                    source = candidate; candidate = null; candidateLifetime = null;
                    old.close();
                }
                entered = false;
                latest = IncrementalWire.report(status, RgnIncrementalUpdateReport.current(out), wire.used(), failure());
                return new Mutation(status, disposition, SearchWire.phase(RgnIncrementalUpdateReport.problem(out)),
                    RgnIncrementalUpdateReport.work(out), latest);
            } catch (SearchException refusal) {
                if (entered) throw refusal;
                return refusedMutation(refusal.status(), wire.used());
            }
        } catch (Throwable error) {
            if (entered) {
                // O(1) additional snapshot ownership after uncertain native entry.
                // Do not guess adoption or call again: preserve both arenas until
                // destruction. Native session/model costs remain separate.
                poisoned = true;
                uncertain = candidate; candidate = null; candidateLifetime = null;
            }
            throw error;
        } finally {
            if (candidateLifetime != null) candidateLifetime.close();
            Reference.reachabilityFence(changes); Reference.reachabilityFence(this); busy = false;
        }
    }
    @Override public Mutation update(RevisableSearchGraph graph, SearchChanges changes, Request request, long work) {
        return mutate(Objects.requireNonNull(graph), Objects.requireNonNull(changes), request, work, 0);
    }
    @Override public Mutation reanchor(Request request, long work) { return mutate(null, null, request, work, 1); }
    @Override public Mutation refresh(Request request, long work) { return mutate(null, null, request, work, 2); }
    @Override public Copy copyPath() {
        enter();
        long required = 0;
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, input.transport().maximumWireBytes());
            try (var selected = registry == null ? null : NativeIncrementalRegistry.borrow(registry, diagnostic)) {
                var out = RgnIncrementalReport.allocate(wire);
                var status = NativeStatus.decode(RgnNative.rgnIncrementalRead(handle, out));
                if (status != Status.READY) return new Copy(refusal(status, wire.used()), 0, List.of());
                latest = IncrementalWire.report(status, out, wire.used(), failure());
                if (latest.search().phase() != SearchQuery.Phase.FOUND)
                    return new Copy(refusal(Status.ABSENT, wire.used()), 0, List.of());
                required = latest.search().pathSize();
                if (required < 0 || required > input.transport().maximumPathSteps())
                    return new Copy(refusal(Status.MEMORY_LIMIT, wire.used()), required, List.of());
                var count = wire.allocate(ValueLayout.JAVA_LONG);
                var path = RgnSearchPathStep.allocateArray(required, wire);
                // P steps: O(P) conversion and private list bytes, bounded before
                // native copy by wire/path caps. Native staging/work excluded.
                var steps = new ArrayList<SearchQuery.Step>((int)required);
                status = NativeStatus.decode(RgnNative.rgnIncrementalCopyPath(handle, path, required, count, out));
                if (status == Status.REENTRANT) return new Copy(refusal(status, wire.used()), required, List.of());
                latest = IncrementalWire.report(status, out, wire.used(), failure());
                long actual = count.get(ValueLayout.JAVA_LONG, 0);
                if (status != Status.READY) return new Copy(latest, actual, List.of());
                if (actual != required) throw new LinkageError("RGN incremental copy size changed");
                for (int i = 0; i < (int)required; ++i) {
                    var step = RgnSearchPathStep.asSlice(path, i);
                    steps.add(new SearchQuery.Step(RgnSearchPathStep.state(step), RgnSearchPathStep.hasAction(step) == 0
                        ? OptionalLong.empty() : OptionalLong.of(RgnSearchPathStep.action(step)), RgnSearchPathStep.cost(step)));
                }
                // O(1) wrapper over a private, never mutated again list; no second
                // P-entry array. VM headers/allocator metadata remain excluded.
                return new Copy(latest, actual, Collections.unmodifiableList(steps));
            } catch (SearchException refusal) { return new Copy(refusal(refusal.status(), wire.used()), required, List.of()); }
        } finally { Reference.reachabilityFence(this); busy = false; }
    }
    @Override public Optional<Throwable> callbackFailure() { checkOwner(); return Optional.ofNullable(failure()); }
    @Override public void close() {
        checkOwner();
        if (handle.address() == 0) return;
        if (busy) throw new SearchException(Status.REENTRANT);
        busy = true;
        try (var selected = registry == null ? null : NativeIncrementalRegistry.borrow(registry, diagnostic)) {
            var status = NativeStatus.decode(RgnNative.rgnIncrementalDestroy(handle));
            if (status != Status.READY) throw new SearchException(status);
            handle = MemorySegment.NULL;
            failure();
            source.close(); source = null;
            if (uncertain != null) { uncertain.close(); uncertain = null; }
            registry = null; diagnostic = null;
        } finally { Reference.reachabilityFence(this); busy = false; }
    }
}
