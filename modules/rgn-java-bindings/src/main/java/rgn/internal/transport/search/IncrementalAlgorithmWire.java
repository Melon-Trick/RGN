// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import java.util.function.Supplier;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnIncrementalAlgorithmDefinition;
import rgn.internal.ffm.RgnIncrementalAlgorithmSnapshot;
import rgn.internal.ffm.RgnIncrementalAlgorithmUpdate;
import rgn.internal.ffm.RgnIncrementalCreateAlgorithm;
import rgn.internal.ffm.RgnIncrementalAdvanceAlgorithm;
import rgn.internal.ffm.RgnIncrementalMutateAlgorithm;
import rgn.internal.ffm.RgnIncrementalFactoryInput;
import rgn.internal.ffm.RgnIncrementalMutationInput;
import rgn.internal.ffm.RgnIncrementalLimits;
import rgn.internal.ffm.RgnIncrementalReport;
import rgn.internal.ffm.RgnIncrementalUpdateReport;
import rgn.internal.ffm.RgnSearchCancelAlgorithm;
import rgn.internal.ffm.RgnSearchCopyAlgorithm;
import rgn.internal.ffm.RgnSearchKey;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.ffm.RgnSearchPresence;
import rgn.internal.ffm.RgnSearchBound;
import rgn.internal.ffm.RgnSearchArc;
import rgn.internal.ffm.RgnSearchArcConsumer;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.search.SearchCallbackState.Diagnostic;
import rgn.internal.transport.search.SearchCallbackState.Slots;
import rgn.internal.transport.search.SearchCallbackState.Entry;
import rgn.internal.transport.search.SearchCallbackState.Table;
import rgn.internal.transport.search.SearchCallbackState.Workspace;
import rgn.internal.transport.search.SearchCallbackState.Output;
import rgn.navigation.search.IncrementalAlgorithm;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Incremental protocol adapter; shared leases/slots/sinks, no Java search math. */
public final class IncrementalAlgorithmWire {
    private final IncrementalAlgorithm factory;
    private final IncrementalAlgorithm.Capabilities capabilities;
    private final long maximumCallbackBytes;
    private final Supplier<Diagnostic> diagnostics;
    private final Table<IncrementalAlgorithm.State> entries;
    public IncrementalAlgorithmWire(IncrementalAlgorithm factory, IncrementalAlgorithm.Capabilities capabilities,
                                    Slots slots, long maximumCallbackBytes, Supplier<Diagnostic> diagnostics) {
        this.factory = factory; this.capabilities = capabilities; this.maximumCallbackBytes = maximumCallbackBytes;
        this.diagnostics = diagnostics; entries = new Table<>(slots);
    }
    public MemorySegment definition(SearchWire.Payload wire, Arena stubs) {
        var out = RgnIncrementalAlgorithmDefinition.allocate(wire);
        RgnIncrementalAlgorithmDefinition.capabilities(out, (capabilities.movingStart() ? RgnNative.rgnIncrementalMovingStart() : 0)
            | (capabilities.refresh() ? RgnNative.rgnIncrementalCanRefresh() : 0));
        RgnIncrementalAlgorithmDefinition.create(out, RgnIncrementalCreateAlgorithm.allocate(this::create, stubs));
        RgnIncrementalAlgorithmDefinition.advance(out, RgnIncrementalAdvanceAlgorithm.allocate((state, token, steps, result) ->
            invoke(state, token, context -> { snapshot(context.view(result, RgnIncrementalAlgorithmSnapshot.sizeof()),
                Objects.requireNonNull(context.entry.state.advance(context, steps))); return RgnNative.rgnReady(); }), stubs));
        RgnIncrementalAlgorithmDefinition.mutate(out, RgnIncrementalMutateAlgorithm.allocate((state, token, input, result) ->
            invoke(state, token, context -> {
                var value = context.view(input, RgnIncrementalMutationInput.sizeof());
                int operation = RgnIncrementalMutationInput.operation(value);
                var change = new IncrementalAlgorithm.Change(operation == RgnNative.rgnIncrementalUpdateOperation()
                    ? IncrementalAlgorithm.Operation.UPDATE : operation == RgnNative.rgnIncrementalReanchorOperation()
                    ? IncrementalAlgorithm.Operation.REANCHOR : operation == RgnNative.rgnIncrementalRefreshOperation()
                    ? IncrementalAlgorithm.Operation.REFRESH : null, GeometryWire.revision(RgnIncrementalMutationInput.graph(value)),
                    IncrementalWire.request(RgnIncrementalMutationInput.request(value)), RgnIncrementalMutationInput.changedStates(value));
                if (change.operation() == null) return RgnNative.rgnInvalid();
                var output = context.view(result, RgnIncrementalAlgorithmUpdate.sizeof());
                var updated = Objects.requireNonNull(context.entry.state.mutate(context, change));
                RgnIncrementalAlgorithmUpdate.status(output, IncrementalWire.disposition(updated.disposition()));
                RgnIncrementalAlgorithmUpdate.problem(output, SearchWire.phase(updated.problem()));
                snapshot(RgnIncrementalAlgorithmUpdate.snapshot(output), updated.snapshot());
                return RgnNative.rgnReady();
            }), stubs));
        RgnIncrementalAlgorithmDefinition.copy(out, RgnSearchCopyAlgorithm.allocate((state, token, target, count) ->
            invoke(state, token, context -> {
                if (count < 0 || count > Long.MAX_VALUE / RgnSearchPathStep.sizeof()) return RgnNative.rgnNumericRange();
                var sink = new Output(context, context.view(target, count * RgnSearchPathStep.sizeof()), count);
                var status = Objects.requireNonNull(context.entry.state.copy(context, sink));
                return status == Status.READY && sink.written != count ? RgnNative.rgnInvalid() : NativeStatus.encode(status);
            }), stubs));
        RgnIncrementalAlgorithmDefinition.cancel(out, RgnSearchCancelAlgorithm.allocate(state -> {
            Entry<IncrementalAlgorithm.State> entry = null;
            try {
                entry = entries.find(state);
                return entry == null ? RgnNative.rgnInvalid() : NativeStatus.encode(Objects.requireNonNull(entry.state.cancel()));
            } catch (SearchException refused) { return NativeStatus.encode(refused.status()); }
            catch (Throwable error) { if (entry != null) entry.diagnostic.failed(error); return RgnNative.rgnCallbackFailure(); }
        }, stubs));
        RgnIncrementalAlgorithmDefinition.destroy(out, RgnSearchCancelAlgorithm.allocate(entries::destroy, stubs));
        return out;
    }
    private static void snapshot(MemorySegment out, IncrementalAlgorithm.Snapshot value) {
        SearchWire.snapshot(RgnIncrementalAlgorithmSnapshot.search(out), value.search());
        RgnIncrementalAlgorithmSnapshot.ownSteps(out, value.ownSteps());
        RgnIncrementalAlgorithmSnapshot.ownExpansions(out, value.ownExpansions());
        RgnIncrementalAlgorithmSnapshot.ownPendingChangedStates(out, value.ownPendingChangedStates());
    }
    private int create(MemorySegment user, long token, MemorySegment input, MemorySegment state, MemorySegment result) {
        Diagnostic diagnostic = null;
        Entry<IncrementalAlgorithm.State> entry = null;
        boolean published = false;
        try {
            diagnostic = diagnostics.get(); entry = entries.reserve(diagnostic);
            try (var context = new Context(entry, token)) {
                var value = context.view(input, RgnIncrementalFactoryInput.sizeof());
                var address = context.view(state, ValueLayout.ADDRESS.byteSize());
                var out = context.view(result, RgnIncrementalAlgorithmSnapshot.sizeof());
                var request = new IncrementalAlgorithm.Input(GeometryWire.revision(RgnIncrementalFactoryInput.graph(value)),
                    IncrementalWire.request(RgnIncrementalFactoryInput.request(value)), IncrementalWire.limits(RgnIncrementalFactoryInput.limits(value)));
                var cell = context.workspace(ValueLayout.ADDRESS.byteSize(), ValueLayout.ADDRESS.byteAlignment());
                entries.publish(entry, cell); address.set(ValueLayout.ADDRESS, 0, cell); published = true;
                entry.state = Objects.requireNonNull(factory.create(request, context));
                snapshot(out, Objects.requireNonNull(entry.state.report()));
                return context.finish(RgnNative.rgnReady());
            }
        } catch (SearchException refused) { return NativeStatus.encode(refused.status()); }
        catch (Throwable error) { if (diagnostic != null) diagnostic.failed(error); return RgnNative.rgnCallbackFailure(); }
        finally { if (!published && entry != null) entries.retire(entry); }
    }
    @FunctionalInterface private interface Invocation { int call(Context context); }
    private int invoke(MemorySegment state, long token, Invocation call) {
        Entry<IncrementalAlgorithm.State> entry = null;
        try {
            entry = entries.find(state);
            if (entry == null || entry.state == null) return RgnNative.rgnInvalid();
            try (var context = new Context(entry, token)) { return context.finish(call.call(context)); }
        } catch (SearchException refused) { return NativeStatus.encode(refused.status()); }
        catch (Throwable error) { if (entry != null) entry.diagnostic.failed(error); return RgnNative.rgnCallbackFailure(); }
    }
    private final class Context extends Workspace<IncrementalAlgorithm.State> implements IncrementalAlgorithm.Context {
        private MemorySegment presence, bound, status, scalar, report, mutation, limits, count, path;
        private boolean delegating;
        Context(Entry<IncrementalAlgorithm.State> entry, long token) { super(entry, token, maximumCallbackBytes); }
        private MemorySegment reuse(MemorySegment slot, long bytes, long alignment) {
            if (slot == null || slot.byteSize() < bytes) return payload().allocate(bytes, alignment);
            payload().charge(bytes); return slot.asSlice(0, bytes);
        }
        private SearchException refused(Status status) { payload().refuse(status); return new SearchException(status); }
        private void ready(int code) { var status = NativeStatus.decode(code); if (status != Status.READY) throw refused(status); }
        private void enterDelegate() { active(); if (delegating) throw refused(Status.INVALID); delegating = true; }
        private MemorySegment reportSlot() {
            report = reuse(report, RgnIncrementalReport.sizeof(), RgnIncrementalReport.layout().byteAlignment()); return report;
        }
        public RevisableSearchGraph.Presence presence(long state) {
            active(); presence = reuse(presence, RgnSearchPresence.sizeof(), RgnSearchPresence.layout().byteAlignment());
            int code; pause(); try { code = RgnNative.rgnIncrementalGraphPresence(token(), state, presence); } finally { resume(); }
            return new RevisableSearchGraph.Presence(code == RgnNative.rgnReady() ? SearchWire.availability(RgnSearchPresence.status(presence))
                : SearchWire.unavailable(code), RgnSearchPresence.present(presence) != 0);
        }
        public RevisableSearchGraph.Bound estimate(long from, long to) {
            active(); bound = reuse(bound, RgnSearchBound.sizeof(), RgnSearchBound.layout().byteAlignment());
            int code; pause(); try { code = RgnNative.rgnIncrementalGraphEstimate(token(), from, to, bound); } finally { resume(); }
            return new RevisableSearchGraph.Bound(code == RgnNative.rgnReady() ? SearchWire.availability(RgnSearchBound.status(bound))
                : SearchWire.unavailable(code), RgnSearchBound.value(bound));
        }
        public SearchSpace.Availability arcs(long state, RevisableSearchGraph.Adjacency direction, IncrementalAlgorithm.Consumer consumer) {
            active(); Objects.requireNonNull(direction); Objects.requireNonNull(consumer);
            status = reuse(status, Integer.BYTES, Integer.BYTES);
            try (var stubs = Arena.ofConfined()) {
                var callback = RgnSearchArcConsumer.allocate((user, token, pointer) -> {
                    try (var child = new Workspace<IncrementalAlgorithm.State>(this, token)) {
                        var edge = child.view(pointer, RgnSearchArc.sizeof());
                        var arc = new RevisableSearchGraph.Arc(RgnSearchArc.from(edge), RgnSearchArc.target(edge), RgnSearchArc.action(edge),
                            RgnSearchArc.cost(edge), RgnSearchArc.priority(edge));
                        return child.finish(consumer.offer(arc, child) ? RgnNative.rgnReady() : RgnNative.rgnRefused());
                    } catch (SearchException refused) { return NativeStatus.encode(refused.status()); }
                    catch (Throwable error) { entry.diagnostic.failed(error); return RgnNative.rgnCallbackFailure(); }
                }, stubs);
                int code; pause();
                try { code = RgnNative.rgnIncrementalGraphArcs(token(), state, direction == RevisableSearchGraph.Adjacency.OUTGOING
                    ? RgnNative.rgnSearchOutgoing() : RgnNative.rgnSearchIncoming(), callback, MemorySegment.NULL, status); }
                finally { resume(); }
                return code == RgnNative.rgnReady() ? SearchWire.availability(status.get(ValueLayout.JAVA_INT, 0)) : SearchWire.unavailable(code);
            }
        }
        public long changedState(long index) {
            active(); if (index < 0) throw refused(Status.INVALID);
            scalar = reuse(scalar, Long.BYTES, Long.BYTES); ready(RgnNative.rgnIncrementalChangedState(token(), index, scalar));
            return scalar.get(ValueLayout.JAVA_LONG, 0);
        }
        public long remainingSteps() {
            active(); scalar = reuse(scalar, Long.BYTES, Long.BYTES); ready(RgnNative.rgnIncrementalRemainingSteps(token(), scalar));
            return scalar.get(ValueLayout.JAVA_LONG, 0);
        }
        public IncrementalAlgorithm.Delegate delegate(String strategy, IncrementalQuery.Limits value) {
            Objects.requireNonNull(strategy); Objects.requireNonNull(value); enterDelegate();
            try {
                var key = RgnSearchKey.allocate(payload()); payload().key(key, strategy, Long.MAX_VALUE);
                limits = reuse(limits, RgnIncrementalLimits.sizeof(), RgnIncrementalLimits.layout().byteAlignment());
                IncrementalWire.limits(limits, value); scalar = reuse(scalar, Long.BYTES, Long.BYTES);
                var output = reportSlot(); int code; pause();
                try { code = RgnNative.rgnIncrementalDelegateCreate(token(), key, limits, scalar, output); } finally { resume(); }
                ready(code);
                return new Delegated(entry, scalar.get(ValueLayout.JAVA_LONG, 0), readReport(output));
            } catch (SearchException error) { payload().refuse(error.status()); throw error; }
            finally { delegating = false; }
        }
        private IncrementalQuery.Report readReport(MemorySegment out) {
            return IncrementalWire.report(Status.READY, out, payload().used(), entry.diagnostic.failure());
        }
    }
    private static final class Delegated implements IncrementalAlgorithm.Delegate {
        private final Entry<IncrementalAlgorithm.State> entry;
        private final long id;
        private IncrementalQuery.Report latest;
        private boolean released;
        Delegated(Entry<IncrementalAlgorithm.State> entry, long id, IncrementalQuery.Report latest) {
            this.entry = entry; this.id = id; this.latest = latest;
        }
        private void owner() { if (Thread.currentThread() != entry.owner) throw new WrongThreadException("Delegated session belongs to another thread"); }
        public IncrementalQuery.Report snapshot() { owner(); return latest; }
        private Context context(IncrementalAlgorithm.Context input) {
            owner();
            if (!(input instanceof IncrementalAlgorithmWire.Context context)) throw new IllegalArgumentException("An RGN incremental context is required");
            context.active();
            if (context.entry != entry || released) throw context.refused(Status.INVALID);
            if (!entry.lease.scope().isAlive()) throw new IllegalStateException("Parent session has retired");
            return context;
        }
        private enum Operation { READ, ADVANCE, CANCEL }
        private IncrementalQuery.Report operate(Context context, Operation operation, long steps) {
            var out = context.reportSlot(); int code; context.pause();
            try { code = switch (operation) {
                case READ -> RgnNative.rgnIncrementalDelegateRead(context.token(), id, out);
                case ADVANCE -> RgnNative.rgnIncrementalDelegateAdvance(context.token(), id, steps, out);
                case CANCEL -> RgnNative.rgnIncrementalDelegateCancel(context.token(), id, out);
            }; } finally { context.resume(); }
            context.ready(code); latest = context.readReport(out); return latest;
        }
        private IncrementalQuery.Report run(IncrementalAlgorithm.Context input, Operation operation, long steps) {
            var context = context(input); context.enterDelegate();
            try { if (steps < 0) throw context.refused(Status.INVALID); return operate(context, operation, steps); }
            finally { context.delegating = false; }
        }
        public IncrementalQuery.Report read(IncrementalAlgorithm.Context context) { return run(context, Operation.READ, 0); }
        public IncrementalQuery.Report advance(IncrementalAlgorithm.Context context, long steps) { return run(context, Operation.ADVANCE, steps); }
        public IncrementalQuery.Report cancel(IncrementalAlgorithm.Context context) { return run(context, Operation.CANCEL, 0); }
        public IncrementalQuery.Mutation mutate(IncrementalAlgorithm.Context input) {
            var context = context(input); context.enterDelegate();
            try {
                context.mutation = context.reuse(context.mutation, RgnIncrementalUpdateReport.sizeof(), RgnIncrementalUpdateReport.layout().byteAlignment());
                int code; context.pause();
                try { code = RgnNative.rgnIncrementalDelegateMutate(context.token(), id, context.mutation); } finally { context.resume(); }
                context.ready(code); latest = context.readReport(RgnIncrementalUpdateReport.current(context.mutation));
                return new IncrementalQuery.Mutation(Status.READY, IncrementalWire.disposition(RgnIncrementalUpdateReport.status(context.mutation)),
                    SearchWire.phase(RgnIncrementalUpdateReport.problem(context.mutation)), RgnIncrementalUpdateReport.work(context.mutation), latest);
            } finally { context.delegating = false; }
        }
        public Status release(IncrementalAlgorithm.Context input) {
            var context = context(input); context.enterDelegate();
            try {
                int code; context.pause(); try { code = RgnNative.rgnIncrementalDelegateRelease(context.token(), id); } finally { context.resume(); }
                context.ready(code); released = true; return Status.READY;
            } finally { context.delegating = false; }
        }
        public Status copy(IncrementalAlgorithm.Context input, SearchAlgorithm.PathSink sink) {
            Objects.requireNonNull(sink); var context = context(input); context.enterDelegate();
            try {
                var snapshot = operate(context, Operation.READ, 0).search();
                if (snapshot.phase() != SearchQuery.Phase.FOUND || sink.expectedSize() != snapshot.pathSize()) return Status.REFUSED;
                long size = snapshot.pathSize();
                if (size < 0 || size > Long.MAX_VALUE / RgnSearchPathStep.sizeof()) throw context.refused(Status.NUMERIC_RANGE);
                context.path = context.reuse(context.path, size * RgnSearchPathStep.sizeof(), RgnSearchPathStep.layout().byteAlignment());
                context.count = context.reuse(context.count, Long.BYTES, Long.BYTES); var out = context.reportSlot(); int code;
                context.pause();
                try { code = RgnNative.rgnIncrementalDelegateCopy(context.token(), id, context.path, size, context.count, out); }
                finally { context.resume(); }
                context.ready(code); latest = context.readReport(out);
                if (context.count.get(ValueLayout.JAVA_LONG, 0) != size) throw context.refused(Status.INVALID);
                // P steps: O(P) staged bytes/DTO conversion, O(1) reusable slots.
                // Remains busy through sink emission. Native validation/work and
                // VM/host/allocator costs are outside this transport bound.
                for (long i = 0; i < size; ++i) {
                    if (!sink.offer(SearchWire.step(RgnSearchPathStep.asSlice(context.path, i)))) {
                        context.payload().refuse(Status.REFUSED); return Status.REFUSED;
                    }
                }
                return Status.READY;
            } finally { context.delegating = false; }
        }
    }
}
