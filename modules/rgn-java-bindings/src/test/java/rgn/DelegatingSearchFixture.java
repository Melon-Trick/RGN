// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.util.function.BiConsumer;
import java.util.function.BiFunction;
import rgn.navigation.search.SearchAlgorithm;
import rgn.navigation.search.SearchQuery;
import rgn.support.Status;

/** Host strategy that delegates its queries to the selected native search. */
final class DelegatingSearchFixture implements SearchAlgorithm {
    String key = "rgn.astar";
    boolean late, eager;
    long maximum = -1;
    int created, advanced, copied, closed;
    Context initial, current;
    Delegate latest;
    RuntimeException advanceError, closeError;
    BiConsumer<Context, Delegate> onAdvance;
    BiFunction<Context, PathSink, Status> onCopy;
    public State create(Input input, Context context) {
        ++created;
        initial = context;
        var failure = advanceError;
        var retirement = closeError;
        var child = late ? null : context.delegate(key, input.limits());
        latest = child;
        if (eager && child != null) child.advance(context, 2);
        return new State() {
            private Delegate view = child;
            public Snapshot report() {
                return view == null ? new Snapshot(input.revision(), SearchQuery.Phase.IN_PROGRESS, 0, 0, 0, 0, 0)
                                    : view.snapshot();
            }
            public Snapshot advance(Context callback, long slice) {
                current = callback;
                ++advanced;
                if (view == null) latest = view = callback.delegate(key, input.limits());
                if (onAdvance != null) onAdvance.accept(callback, view);
                if (failure != null) throw failure;
                return view.advance(callback, maximum < 0 ? slice : maximum);
            }
            public Status copy(Context callback, PathSink output) {
                current = callback;
                ++copied;
                return onCopy == null ? view.copy(callback, output) : onCopy.apply(callback, output);
            }
            public Status cancel() { return Status.READY; }
            public void close() { ++closed; if (retirement != null) throw retirement; }
        };
    }
}
