// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.WrongThreadException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnRevision;
import rgn.internal.ffm.RgnSearchEvaluate;
import rgn.internal.ffm.RgnSearchEvaluation;
import rgn.internal.ffm.RgnSearchExhaustion;
import rgn.internal.ffm.RgnSearchExpand;
import rgn.internal.ffm.RgnSearchRevision;
import rgn.internal.ffm.RgnSearchSpace;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;

/** Source stubs share the query's lifetime arena. Only immutable values escape callback arenas. */
public final class SearchSourceWire {
    private final Thread owner = Thread.currentThread();
    private final SearchSpace source;
    private final MemorySegment epoch;
    private final long maximumCallbackBytes;
    private Throwable failure;
    public SearchSourceWire(SearchSpace source, Arena lifetime, SearchWire.Payload setup,
                            MemorySegment output, long maximumCallbackBytes) {
        this.source = source;
        this.maximumCallbackBytes = maximumCallbackBytes;
        // Constant metadata storage belongs to setup; evaluation/expansion use
        // their per-callback visited-layout cap. Stub/VM metadata is separate.
        setup.charge(RgnRevision.sizeof());
        epoch = RgnRevision.allocate(lifetime);
        RgnSearchSpace.revision(output, RgnSearchRevision.allocate(user -> metadata(), lifetime));
        RgnSearchSpace.exhaustion(output, RgnSearchExhaustion.allocate(user -> exhaustion(), lifetime));
        RgnSearchSpace.evaluate(output, RgnSearchEvaluate.allocate((user, token, state, result) -> evaluate(token, state, result), lifetime));
        RgnSearchSpace.expand(output, RgnSearchExpand.allocate((user, token, state, result) -> expand(token, state, result), lifetime));
    }
    public Throwable failure() { return failure; }
    private void checkThread() {
        if (Thread.currentThread() != owner) throw new WrongThreadException("Search source belongs to another thread");
    }
    private void failed(Throwable error) { if (failure == null) failure = error; }
    private MemorySegment metadata() {
        try {
            checkThread();
            GeometryWire.write(epoch, Objects.requireNonNull(source.revision()));
        } catch (Throwable error) {
            failed(error);
            epoch.fill((byte)0);
        }
        return epoch;
    }
    private int exhaustion() {
        try {
            checkThread();
            return SearchWire.availability(Objects.requireNonNull(source.exhaustion()));
        } catch (Throwable error) {
            failed(error);
            return RgnNative.rgnSearchSourceCallbackFailure();
        }
    }
    private int evaluate(long token, long state, MemorySegment pointer) {
        try (var context = new SearchCallback(token, maximumCallbackBytes)) {
            checkThread();
            var output = context.view(pointer, RgnSearchEvaluation.sizeof());
            var value = Objects.requireNonNull(source.evaluate(state, context));
            RgnSearchEvaluation.status(output, SearchWire.availability(value.status()));
            RgnSearchEvaluation.goal(output, value.goal() ? 1 : 0);
            RgnSearchEvaluation.heuristic(output, value.heuristic());
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refusal) {
            return NativeStatus.encode(refusal.status());
        } catch (Throwable error) {
            failed(error);
            return RgnNative.rgnCallbackFailure();
        }
    }
    private int expand(long token, long state, MemorySegment pointer) {
        try (var context = new SearchCallback(token, maximumCallbackBytes)) {
            checkThread();
            var output = context.view(pointer, ValueLayout.JAVA_INT.byteSize());
            var status = Objects.requireNonNull(source.expand(state, context, context));
            output.set(ValueLayout.JAVA_INT, 0, SearchWire.availability(status));
            return context.finish(RgnNative.rgnReady());
        } catch (SearchException refusal) {
            return NativeStatus.encode(refusal.status());
        } catch (Throwable error) {
            failed(error);
            return RgnNative.rgnCallbackFailure();
        }
    }
}
