// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.Objects;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSearchEvaluate;
import rgn.internal.ffm.RgnSearchEvaluation;
import rgn.internal.ffm.RgnSearchExhaustion;
import rgn.internal.ffm.RgnSearchExpand;
import rgn.internal.ffm.RgnSearchRevision;
import rgn.internal.ffm.RgnSearchSpace;
import rgn.internal.transport.NativeStatus;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.search.SearchSpace;

/** Source stubs share the query's lifetime arena. Only immutable values escape callback arenas. */
public final class SearchSourceWire extends SearchSourceCallbacks {
    private final SearchSpace source;
    private final long maximumCallbackBytes;
    public SearchSourceWire(SearchSpace source, Arena lifetime, SearchWire.Payload setup,
                            MemorySegment output, long maximumCallbackBytes) {
        super(source::revision, source::exhaustion, lifetime, setup);
        this.source = source;
        this.maximumCallbackBytes = maximumCallbackBytes;
        RgnSearchSpace.revision(output, RgnSearchRevision.allocate(user -> metadata(), lifetime));
        RgnSearchSpace.exhaustion(output, RgnSearchExhaustion.allocate(user -> exhaustion(), lifetime));
        RgnSearchSpace.evaluate(output, RgnSearchEvaluate.allocate((user, token, state, result) -> evaluate(token, state, result), lifetime));
        RgnSearchSpace.expand(output, RgnSearchExpand.allocate((user, token, state, result) -> expand(token, state, result), lifetime));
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
