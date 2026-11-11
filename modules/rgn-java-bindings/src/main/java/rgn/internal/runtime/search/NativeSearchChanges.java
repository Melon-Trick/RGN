// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Optional;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchChangesInput;
import rgn.internal.ffm.RgnSearchChangesReport;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.search.SearchWire;
import rgn.internal.transport.search.IncrementalWire;
import rgn.navigation.search.SearchChanges;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Revision;
import rgn.support.Status;

/** Owns the native immutable batch handle; only synchronous operation arenas. */
public final class NativeSearchChanges implements SearchChanges {
    private final Thread owner = Thread.currentThread();
    private final Limits limits;
    private MemorySegment handle;
    private boolean busy;
    private NativeSearchChanges(MemorySegment handle, Limits limits) {
        this.handle = handle; this.limits = limits;
    }
    private static Build refused(Status status, Phase phase, long states, long bytes) {
        return new Build(new Report(status, phase, 0, states, 0, 0, 0, 0, 0, 0, bytes), Optional.empty());
    }
    public static Build create(Revision from, Revision to, long[] states, Limits limits) {
        if (states.length > limits.maximumInputStates()) return refused(Status.REFUSED, Phase.STATE_LIMIT, states.length, 0);
        if (states.length > limits.maximumInputBytes() / Long.BYTES)
            return refused(Status.MEMORY_LIMIT, Phase.MEMORY_LIMIT, states.length, 0);
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, limits.maximumWireBytes());
            MemorySegment nativeHandle = MemorySegment.NULL;
            boolean transferred = false;
            try {
                var input = RgnSearchChangesInput.allocate(wire);
                var out = RgnSearchChangesReport.allocate(wire);
                var address = wire.allocate(ValueLayout.ADDRESS);
                GeometryWire.write(RgnSearchChangesInput.from(input), from);
                GeometryWire.write(RgnSearchChangesInput.to(input), to);
                // N IDs: O(N) synchronous wire copy, O(N) temporary bytes under
                // the wire/input caps. Native sort/dedup/payload costs excluded.
                var ids = wire.allocate((long)states.length * Long.BYTES, Long.BYTES);
                for (int i = 0; i < states.length; ++i) ids.setAtIndex(ValueLayout.JAVA_LONG, i, states[i]);
                RgnSearchChangesInput.states(input, ids); RgnSearchChangesInput.count(input, states.length);
                RgnSearchChangesInput.maximumInputStates(input, limits.maximumInputStates());
                RgnSearchChangesInput.maximumInputBytes(input, limits.maximumInputBytes());
                RgnSearchChangesInput.maximumBytes(input, limits.maximumBytes());
                RgnSearchChangesInput.work(input, limits.work());
                Status status;
                try { status = NativeStatus.decode(RgnNative.rgnSearchChangesCreate(input, address, out)); }
                finally { nativeHandle = address.get(ValueLayout.ADDRESS, 0); }
                if (status == Status.REENTRANT) return refused(status, Phase.NOT_STARTED, states.length, wire.used());
                var report = IncrementalWire.changes(status, out, wire.used());
                if (status != Status.READY) return new Build(report, Optional.empty());
                if (nativeHandle.address() == 0) throw new LinkageError("RGN returned no change owner");
                var result = new Build(report, Optional.of(new NativeSearchChanges(nativeHandle, limits)));
                transferred = true;
                return result;
            } catch (SearchException refusal) {
                return refused(refusal.status(), Phase.MEMORY_LIMIT, states.length, wire.used());
            } finally {
                if (!transferred && nativeHandle.address() != 0) RgnNative.rgnSearchChangesDestroy(nativeHandle);
            }
        }
    }
    private void checkOwner() {
        if (Thread.currentThread() != owner) throw new WrongThreadException("Changes belong to another thread");
    }
    private void enter() {
        checkOwner();
        if (handle.address() == 0) throw new IllegalStateException("Changes are closed");
        if (busy) throw new SearchException(Status.REENTRANT);
        busy = true;
    }
    public static final class Borrow implements AutoCloseable {
        private final NativeSearchChanges root;
        private Borrow(NativeSearchChanges root) { this.root = root; }
        public MemorySegment handle() { return root.handle; }
        @Override public void close() { root.busy = false; }
    }
    public static Borrow borrow(SearchChanges changes) {
        if (!(changes instanceof NativeSearchChanges root)) throw new IllegalArgumentException("Foreign change owner");
        root.enter();
        try { return new Borrow(root); }
        catch (Throwable error) { root.busy = false; throw error; }
    }
    @Override public Report inspect() {
        enter();
        try (var arena = Arena.ofConfined()) {
            var wire = new SearchWire.Payload(arena, limits.maximumWireBytes());
            var out = RgnSearchChangesReport.allocate(wire);
            var status = NativeStatus.decode(RgnNative.rgnSearchChangesInspect(handle, out));
            if (status != Status.READY) throw new SearchException(status);
            return IncrementalWire.changes(status, out, wire.used());
        } finally { busy = false; }
    }
    @Override public void close() {
        checkOwner();
        if (handle.address() == 0) return;
        if (busy) throw new SearchException(Status.REENTRANT);
        var status = NativeStatus.decode(RgnNative.rgnSearchChangesDestroy(handle));
        if (status != Status.READY) throw new SearchException(status);
        handle = MemorySegment.NULL;
    }
}
