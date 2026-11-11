// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnGraphPresence;
import rgn.internal.ffm.RgnGraphEstimate;
import rgn.internal.ffm.RgnGraphArcs;
import rgn.internal.ffm.RgnRevisableGraph;
import rgn.internal.ffm.RgnSearchRevision;
import rgn.internal.ffm.RgnSearchExhaustion;
import rgn.internal.ffm.RgnSearchPresence;
import rgn.internal.ffm.RgnSearchBound;
import rgn.internal.ffm.RgnSearchArc;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.support.Status;

/** Snapshot stubs owned by the session. Generic work/scratch/view protocol stays shared. */
public final class IncrementalGraphWire extends SearchSourceCallbacks implements AutoCloseable {
    private final RevisableSearchGraph source;
    private final Arena lifetime;
    private final long maximumCallbackBytes;
    private final MemorySegment graph;
    public IncrementalGraphWire(RevisableSearchGraph source, Arena lifetime, SearchWire.Payload setup,
                                long maximumCallbackBytes) {
        super(source::revision, source::exhaustion, lifetime, setup);
        this.source = source; this.lifetime = lifetime; this.maximumCallbackBytes = maximumCallbackBytes;
        setup.charge(RgnRevisableGraph.sizeof());
        graph = RgnRevisableGraph.allocate(lifetime);
        RgnRevisableGraph.revision(graph, RgnSearchRevision.allocate(user -> metadata(), lifetime));
        RgnRevisableGraph.exhaustion(graph, RgnSearchExhaustion.allocate(user -> exhaustion(), lifetime));
        RgnRevisableGraph.presence(graph, RgnGraphPresence.allocate((user, token, state, out) -> presence(token, state, out), lifetime));
        RgnRevisableGraph.estimate(graph, RgnGraphEstimate.allocate((user, token, from, to, out) -> estimate(token, from, to, out), lifetime));
        RgnRevisableGraph.arcs(graph, RgnGraphArcs.allocate((user, token, state, direction, out) -> arcs(token, state, direction, out), lifetime));
    }
    public MemorySegment graph() { return graph; }
    private int presence(long token, long state, MemorySegment pointer) {
        try (var context = new SearchCallback(token, maximumCallbackBytes)) {
            checkThread();
            var out = context.view(pointer, RgnSearchPresence.sizeof());
            var result = Objects.requireNonNull(source.presence(state, context));
            RgnSearchPresence.status(out, SearchWire.availability(result.status()));
            RgnSearchPresence.present(out, result.present() ? 1 : 0);
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refused) { return NativeStatus.encode(refused.status()); }
        catch (Throwable error) { failed(error); return RgnNative.rgnCallbackFailure(); }
    }
    private int estimate(long token, long from, long to, MemorySegment pointer) {
        try (var context = new SearchCallback(token, maximumCallbackBytes)) {
            checkThread();
            var out = context.view(pointer, RgnSearchBound.sizeof());
            var result = Objects.requireNonNull(source.estimate(from, to, context));
            RgnSearchBound.status(out, SearchWire.availability(result.status()));
            RgnSearchBound.value(out, result.value());
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refused) { return NativeStatus.encode(refused.status()); }
        catch (Throwable error) { failed(error); return RgnNative.rgnCallbackFailure(); }
    }
    private static final class ArcCallback extends SearchCallback implements RevisableSearchGraph.Sink {
        private MemorySegment arc;
        ArcCallback(long token, long maximum) { super(token, maximum); }
        public boolean offer(RevisableSearchGraph.Arc value) {
            active(); Objects.requireNonNull(value);
            // A offers: O(A) encode/visited bytes, O(1) retained reusable slot.
            // Native graph/search work and host allocations remain separate.
            if (arc == null) arc = RgnSearchArc.allocate(payload());
            else payload().charge(RgnSearchArc.sizeof());
            RgnSearchArc.from(arc, value.from()); RgnSearchArc.target(arc, value.target());
            RgnSearchArc.action(arc, value.action()); RgnSearchArc.cost(arc, value.cost());
            RgnSearchArc.priority(arc, value.priority());
            var code = NativeStatus.decode(RgnNative.rgnSearchArcEmit(token(), arc));
            if (code == Status.REFUSED || code == Status.WORK_LIMIT) return false;
            if (code != Status.READY) throw new SearchException(code);
            return true;
        }
    }
    private int arcs(long token, long state, int direction, MemorySegment pointer) {
        try (var context = new ArcCallback(token, maximumCallbackBytes)) {
            checkThread();
            var out = context.view(pointer, ValueLayout.JAVA_INT.byteSize());
            if (direction != RgnNative.rgnSearchOutgoing() && direction != RgnNative.rgnSearchIncoming())
                return RgnNative.rgnInvalid();
            var result = Objects.requireNonNull(source.arcs(state, direction == RgnNative.rgnSearchOutgoing()
                ? RevisableSearchGraph.Adjacency.OUTGOING : RevisableSearchGraph.Adjacency.INCOMING, context, context));
            out.set(ValueLayout.JAVA_INT, 0, SearchWire.availability(result));
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refused) { return NativeStatus.encode(refused.status()); }
        catch (Throwable error) { failed(error); return RgnNative.rgnCallbackFailure(); }
    }
    @Override public void close() { lifetime.close(); }
}
