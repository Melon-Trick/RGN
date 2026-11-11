// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.HashMap;
import java.util.Objects;
import java.util.function.Supplier;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchAdvanceAlgorithm;
import rgn.internal.ffm.RgnSearchAlgorithmDefinition;
import rgn.internal.ffm.RgnSearchCancelAlgorithm;
import rgn.internal.ffm.RgnSearchCopyAlgorithm;
import rgn.internal.ffm.RgnSearchCreateAlgorithm;
import rgn.internal.ffm.RgnSearchDestroyAlgorithm;
import rgn.internal.ffm.RgnSearchEvaluation;
import rgn.internal.ffm.RgnSearchFactoryInput;
import rgn.internal.ffm.RgnSearchLimits;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.ffm.RgnSearchReport;
import rgn.internal.ffm.RgnSearchStatistics;
import rgn.internal.ffm.RgnSearchTransition;
import rgn.internal.ffm.RgnSearchTransitionConsumer;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;
import rgn.support.Status;

/** Per-definition state/stub adapter. State slots share a registry quota, never a global table. */
public final class SearchAlgorithmWire {
    public static final class Diagnostic {
        private Throwable failure;
        public Throwable failure() { return failure; }
        public void failed(Throwable error) { if (failure == null) failure = error; }
    }
    public static final class Slots {
        private final int maximum;
        private int live;
        private long retirements;
        private Throwable retirementFailure;
        public Slots(int maximum) { this.maximum = maximum; }
        public int live() { return live; }
        public long retirements() { return retirements; }
        public Throwable retirementFailure() { return retirementFailure; }
        private void reserve() {
            if (live == maximum) throw new SearchException(Status.MEMORY_LIMIT);
            ++live;
        }
        private void retired(Throwable error) {
            if (retirements != Long.MAX_VALUE) ++retirements;
            if (retirementFailure == null) retirementFailure = error;
        }
    }
    private final class Entry {
        final Arena lease = Arena.ofConfined();
        final Diagnostic diagnostic;
        SearchAlgorithm.State state;
        Entry(Diagnostic diagnostic) { this.diagnostic = diagnostic; }
        void retire() {
            try { if (state != null) state.close(); }
            catch (Throwable error) { diagnostic.failed(error); slots.retired(error); }
            finally { state = null; try { lease.close(); } finally { --slots.live; } }
        }
    }
    private static final class Address {
        long value;
        Address(long value) { this.value = value; }
        @Override public int hashCode() { return Long.hashCode(value); }
        @Override public boolean equals(Object other) { return other instanceof Address key && key.value == value; }
    }
    private final SearchAlgorithm factory;
    private final Slots slots;
    private final long maximumCallbackBytes;
    private final Supplier<Diagnostic> diagnostics;
    private HashMap<Address, Entry> entries;
    // One mutable lookup probe; stored keys never mutate. Callbacks are serialized
    // and public reentry is refused. Q slots: O(Q) retained keys, average O(1)
    // lookup/worst O(Q), with no per-advance/copy/cancel/destroy key boxing.
    // VM/FFM/host allocations are excluded from this technical lookup bound.
    private final Address lookup = new Address(0);
    public SearchAlgorithmWire(SearchAlgorithm factory, Slots slots, long maximumCallbackBytes,
                               Supplier<Diagnostic> diagnostics) {
        this.factory = factory;
        this.slots = slots;
        this.maximumCallbackBytes = maximumCallbackBytes;
        this.diagnostics = diagnostics;
    }
    public MemorySegment definition(SearchWire.Payload wire, Arena stubs) {
        var output = RgnSearchAlgorithmDefinition.allocate(wire);
        RgnSearchAlgorithmDefinition.create(output, RgnSearchCreateAlgorithm.allocate(
            (user, token, input, state, report) -> create(token, input, state, report), stubs));
        RgnSearchAlgorithmDefinition.advance(output, RgnSearchAdvanceAlgorithm.allocate(
            (state, token, maximum, report) -> invoke(state, token, context -> {
                var result = Objects.requireNonNull(context.entry.state.advance(context, maximum));
                snapshot(context.view(report, RgnSearchReport.sizeof()), result);
                return RgnNative.rgnReady();
            }), stubs));
        RgnSearchAlgorithmDefinition.copy(output, RgnSearchCopyAlgorithm.allocate(
            (state, token, target, count) -> invoke(state, token, context -> {
                if (count < 0 || count > Long.MAX_VALUE / RgnSearchPathStep.sizeof())
                    return RgnNative.rgnNumericRange();
                var sink = new Output(context, context.view(target, count * RgnSearchPathStep.sizeof()), count);
                var code = Objects.requireNonNull(context.entry.state.copy(context, sink));
                if (code == Status.READY && sink.written != count) return RgnNative.rgnInvalid();
                return NativeStatus.encode(code);
            }), stubs));
        RgnSearchAlgorithmDefinition.cancel(output, RgnSearchCancelAlgorithm.allocate(pointer -> {
            Entry entry = null;
            try {
                entry = find(pointer);
                if (entry == null) return RgnNative.rgnInvalid();
                return NativeStatus.encode(Objects.requireNonNull(entry.state.cancel()));
            }
            catch (SearchException refusal) { return NativeStatus.encode(refusal.status()); }
            catch (Throwable error) { if (entry != null) entry.diagnostic.failed(error); return RgnNative.rgnCallbackFailure(); }
        }, stubs));
        RgnSearchAlgorithmDefinition.destroy(output, RgnSearchDestroyAlgorithm.allocate(pointer -> {
            // C invokes once while workspace is still alive. Retire the lease
            // before map maintenance; even a VM allocation failure during map
            // maintenance cannot leave a live segment over released C storage.
            Entry entry = null;
            try {
                entry = find(pointer);
                try { if (entry != null) entry.retire(); }
                finally {
                    lookup.value = pointer.address();
                    if (entries != null) {
                        entries.remove(lookup);
                        if (entries.isEmpty()) entries = null;
                    }
                }
            } catch (Throwable error) {
                slots.retired(error);
                if (entry != null) entry.diagnostic.failed(error);
            }
        }, stubs));
        return output;
    }
    private int create(long token, MemorySegment inputPointer, MemorySegment statePointer, MemorySegment reportPointer) {
        Diagnostic diagnostic = null;
        Entry entry = null;
        Address key = null;
        boolean reserved = false, published = false;
        try {
            diagnostic = diagnostics.get();
            slots.reserve();
            reserved = true;
            entry = new Entry(diagnostic);
            try (var context = new Context(entry, token)) {
                var input = context.view(inputPointer, RgnSearchFactoryInput.sizeof());
                var address = context.view(statePointer, ValueLayout.ADDRESS.byteSize());
                var report = context.view(reportPointer, RgnSearchReport.sizeof());
                var limits = RgnSearchFactoryInput.limits(input);
                var value = new SearchAlgorithm.Input(GeometryWire.revision(RgnSearchFactoryInput.revision(input)),
                    RgnSearchFactoryInput.initial(input), new SearchQuery.Limits(RgnSearchLimits.maximumStates(limits),
                        RgnSearchLimits.maximumQueuedEntries(limits), RgnSearchLimits.maximumBytes(limits)));
                var cell = context.workspace(ValueLayout.ADDRESS.byteSize(), ValueLayout.ADDRESS.byteAlignment());
                // Q live slots: O(Q) VM references, average O(1) map operations,
                // worst O(Q), excluding VM/host/allocator costs. No max-sized table.
                if (entries == null) entries = new HashMap<>();
                key = new Address(cell.address());
                entries.put(key, entry);
                address.set(ValueLayout.ADDRESS, 0, cell);
                published = true;
                entry.state = Objects.requireNonNull(factory.create(value, context));
                snapshot(report, Objects.requireNonNull(entry.state.report()));
                return context.finish(RgnNative.rgnReady());
            }
        } catch (SearchException refusal) {
            return NativeStatus.encode(refusal.status());
        } catch (Throwable error) {
            if (diagnostic != null) diagnostic.failed(error);
            return RgnNative.rgnCallbackFailure();
        } finally {
            if (!published && reserved) {
                try {
                    if (entry != null) entry.retire();
                    else --slots.live;
                } catch (Throwable error) { if (diagnostic != null) diagnostic.failed(error); }
                if (key != null && entries != null) {
                    try { entries.remove(key); if (entries.isEmpty()) entries = null; }
                    catch (Throwable error) { if (diagnostic != null) diagnostic.failed(error); }
                }
            }
        }
    }
    @FunctionalInterface private interface Operation { int call(Context context); }
    private Entry find(MemorySegment pointer) {
        lookup.value = pointer.address();
        return entries == null ? null : entries.get(lookup);
    }
    private int invoke(MemorySegment pointer, long token, Operation operation) {
        Entry entry = null;
        try {
            entry = find(pointer);
            if (entry == null || entry.state == null) return RgnNative.rgnInvalid();
            try (var context = new Context(entry, token)) {
                return context.finish(operation.call(context));
            }
        } catch (SearchException refusal) {
            return NativeStatus.encode(refusal.status());
        } catch (Throwable error) {
            if (entry != null) entry.diagnostic.failed(error);
            return RgnNative.rgnCallbackFailure();
        }
    }
    private static void snapshot(MemorySegment output, SearchAlgorithm.Snapshot value) {
        GeometryWire.write(RgnSearchReport.revision(output), value.revision());
        RgnSearchReport.status(output, SearchWire.phase(value.phase()));
        RgnSearchReport.pathSize(output, value.pathSize());
        RgnSearchReport.cost(output, value.cost());
        var stats = RgnSearchReport.statistics(output);
        RgnSearchStatistics.states(stats, value.states());
        RgnSearchStatistics.queued(stats, value.queued());
        RgnSearchStatistics.staleEntries(stats, value.staleEntries());
    }
    private class Workspace extends SearchCallback implements SearchAlgorithm.Workspace {
        final Entry entry;
        Workspace(Entry entry, long token) { super(token, maximumCallbackBytes); this.entry = entry; }
        Workspace(Workspace parent, long token) { super(parent, token); entry = parent.entry; }
        @Override public MemorySegment workspace(long bytes, long alignment) {
            active();
            if (bytes <= 0 || alignment <= 0 || (alignment & (alignment - 1)) != 0)
                throw new IllegalArgumentException("Invalid workspace size/alignment");
            var status = NativeStatus.decode(RgnNative.rgnSearchWorkspaceAllocate(token(), bytes, alignment, allocationSlot()));
            if (status != Status.READY) throw new SearchException(status);
            return allocationSlot().get(ValueLayout.ADDRESS, 0).reinterpret(bytes, entry.lease, null);
        }
    }
    private final class Context extends Workspace implements SearchAlgorithm.Context {
        private MemorySegment evaluation, sourceStatus;
        Context(Entry entry, long token) { super(entry, token); }
        @Override public SearchSpace.Evaluation evaluate(long state) {
            active();
            if (evaluation == null) evaluation = RgnSearchEvaluation.allocate(payload());
            else payload().charge(RgnSearchEvaluation.sizeof());
            int code;
            pause();
            try { code = RgnNative.rgnSearchSourceEvaluate(token(), state, evaluation); }
            finally { resume(); }
            int source = RgnSearchEvaluation.status(evaluation);
            var availability = code != RgnNative.rgnReady() && source == RgnNative.rgnSearchSourceInvalid()
                ? unavailable(code) : SearchWire.availability(source);
            return new SearchSpace.Evaluation(availability, RgnSearchEvaluation.goal(evaluation) != 0,
                RgnSearchEvaluation.heuristic(evaluation));
        }
        private MemorySegment statusSlot() {
            if (sourceStatus == null) sourceStatus = payload().allocate(ValueLayout.JAVA_INT);
            else payload().charge(ValueLayout.JAVA_INT.byteSize());
            return sourceStatus;
        }
        @Override public SearchSpace.Availability exhaustion() {
            active();
            var output = statusSlot();
            int code;
            pause();
            try { code = RgnNative.rgnSearchSourceExhaustion(token(), output); }
            finally { resume(); }
            return code == RgnNative.rgnReady() ? SearchWire.availability(output.get(ValueLayout.JAVA_INT, 0)) : unavailable(code);
        }
        @Override public SearchSpace.Availability expand(long state, SearchAlgorithm.Consumer consumer) {
            active();
            Objects.requireNonNull(consumer);
            var output = statusSlot();
            try (var stubs = Arena.ofConfined()) {
                var callback = RgnSearchTransitionConsumer.allocate((user, token, pointer) -> {
                    try (var context = new Workspace(this, token)) {
                        var edge = context.view(pointer, RgnSearchTransition.sizeof());
                        var value = new SearchSpace.Transition(RgnSearchTransition.target(edge), RgnSearchTransition.action(edge),
                            RgnSearchTransition.cost(edge), RgnSearchTransition.priority(edge));
                        return context.finish(consumer.offer(value, context) ? RgnNative.rgnReady() : RgnNative.rgnRefused());
                    } catch (SearchException refusal) { return NativeStatus.encode(refusal.status()); }
                    catch (Throwable error) { entry.diagnostic.failed(error); return RgnNative.rgnCallbackFailure(); }
                }, stubs);
                int code;
                pause();
                try { code = RgnNative.rgnSearchSourceExpand(token(), state, callback, MemorySegment.NULL, output); }
                finally { resume(); }
                return code == RgnNative.rgnReady() ? SearchWire.availability(output.get(ValueLayout.JAVA_INT, 0)) : unavailable(code);
            }
        }
    }
    private static SearchSpace.Availability unavailable(int code) {
        return switch (NativeStatus.decode(code)) {
            case MISSING_DATA -> SearchSpace.Availability.MISSING_DATA;
            case UNSUPPORTED -> SearchSpace.Availability.UNSUPPORTED;
            case WORK_LIMIT -> SearchSpace.Availability.WORK_LIMIT;
            case MEMORY_LIMIT -> SearchSpace.Availability.MEMORY_LIMIT;
            case STALE -> SearchSpace.Availability.STALE;
            case ALLOCATION_FAILURE -> SearchSpace.Availability.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> SearchSpace.Availability.CALLBACK_FAILURE;
            case NUMERIC_RANGE -> SearchSpace.Availability.NUMERIC_RANGE;
            default -> SearchSpace.Availability.INVALID;
        };
    }
    private static final class Output implements SearchAlgorithm.PathSink {
        private final SearchCallback context;
        private final MemorySegment output;
        private final long count;
        private long written;
        Output(SearchCallback context, MemorySegment output, long count) {
            this.context = context; this.output = output; this.count = count;
        }
        @Override public long expectedSize() { context.active(); return count; }
        @Override public boolean offer(SearchQuery.Step value) {
            context.active();
            if (written == count) { context.payload().refuse(Status.INVALID); return false; }
            var step = RgnSearchPathStep.asSlice(output, written++);
            RgnSearchPathStep.state(step, value.state());
            RgnSearchPathStep.hasAction(step, value.action().isPresent() ? 1 : 0);
            RgnSearchPathStep.action(step, value.action().orElse(0));
            RgnSearchPathStep.cost(step, value.cost());
            return true;
        }
    }
}
