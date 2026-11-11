// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.HashMap;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchPathStep;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Status;

/** Shared technical lifetime/accounting for search factories, without algorithm state casts. */
public final class SearchCallbackState {
    private SearchCallbackState() {}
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
        private void reserve() { if (live == maximum) throw new SearchException(Status.MEMORY_LIMIT); ++live; }
        private void retired(Throwable error) {
            if (retirements != Long.MAX_VALUE) ++retirements;
            if (retirementFailure == null) retirementFailure = error;
        }
    }
    static final class Entry<S extends AutoCloseable> {
        final Thread owner = Thread.currentThread();
        final Arena lease = Arena.ofConfined();
        final Diagnostic diagnostic;
        S state;
        private Address key;
        Entry(Diagnostic diagnostic) { this.diagnostic = diagnostic; }
    }
    private static final class Address {
        long value;
        Address(long value) { this.value = value; }
        public int hashCode() { return Long.hashCode(value); }
        public boolean equals(Object other) { return other instanceof Address key && key.value == value; }
    }
    static final class Table<S extends AutoCloseable> {
        private final Slots slots;
        private HashMap<Address, Entry<S>> entries;
        private final Address lookup = new Address(0);
        Table(Slots slots) { this.slots = slots; }
        Entry<S> reserve(Diagnostic diagnostic) {
            slots.reserve();
            try { return new Entry<>(diagnostic); }
            catch (Throwable error) { --slots.live; throw error; }
        }
        void publish(Entry<S> entry, MemorySegment cell) {
            if (entries == null) entries = new HashMap<>();
            entry.key = new Address(cell.address());
            entries.put(entry.key, entry);
        }
        // Q live slots: O(Q) retained keys, average O(1)/worst O(Q) lookup.
        // Serialized callbacks share a mutable probe, never a stored key; no
        // per-call address boxing. VM/host/allocator costs remain separate.
        Entry<S> find(MemorySegment pointer) {
            lookup.value = pointer.address();
            return entries == null ? null : entries.get(lookup);
        }
        int retire(Entry<S> entry) {
            if (entry == null) return RgnNative.rgnInvalid();
            Throwable failure = null;
            try { if (entry.state != null) entry.state.close(); }
            catch (Throwable error) { failure = error; }
            finally {
                entry.state = null;
                try { entry.lease.close(); }
                catch (Throwable error) { if (failure == null) failure = error; }
                --slots.live;
                try {
                    if (entry.key != null && entries != null) {
                        entries.remove(entry.key);
                        if (entries.isEmpty()) entries = null;
                    }
                } catch (Throwable error) { if (failure == null) failure = error; }
            }
            if (failure == null) return RgnNative.rgnReady();
            entry.diagnostic.failed(failure); slots.retired(failure);
            return RgnNative.rgnCallbackFailure();
        }
        int destroy(MemorySegment pointer) {
            try { return retire(find(pointer)); }
            catch (Throwable error) { slots.retired(error); return RgnNative.rgnCallbackFailure(); }
        }
    }
    static class Workspace<S extends AutoCloseable> extends SearchCallback implements SearchAlgorithm.Workspace {
        final Entry<S> entry;
        Workspace(Entry<S> entry, long token, long maximumBytes) { super(token, maximumBytes); this.entry = entry; }
        Workspace(Workspace<S> parent, long token) { super(parent, token); entry = parent.entry; }
        public MemorySegment workspace(long bytes, long alignment) {
            active();
            if (bytes <= 0 || alignment <= 0 || (alignment & (alignment - 1)) != 0)
                throw new IllegalArgumentException("Invalid workspace size/alignment");
            var status = NativeStatus.decode(RgnNative.rgnSearchWorkspaceAllocate(token(), bytes, alignment, allocationSlot()));
            if (status != Status.READY) throw new SearchException(status);
            return allocationSlot().get(ValueLayout.ADDRESS, 0).reinterpret(bytes, entry.lease, null);
        }
    }
    static final class Output implements SearchAlgorithm.PathSink {
        private final SearchCallback context;
        private final MemorySegment output;
        private final long count;
        long written;
        Output(SearchCallback context, MemorySegment output, long count) {
            this.context = context; this.output = output; this.count = count;
        }
        public long expectedSize() { context.active(); return count; }
        public boolean offer(SearchQuery.Step value) {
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
