// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.support.Revision;
import rgn.support.Status;

/** Host extension of the native static registry. It must honor the source, exact
 * objective, quotas and advertised algorithm guarantees; FOUND is never admission. */
@FunctionalInterface
public interface SearchAlgorithm {
    record Input(Revision revision, long initial, SearchQuery.Limits limits) {}
    /** Native accounting replaces work/source/expansions/generated/bytes.
     * staleEntries is an explicit cumulative host counter. */
    record Snapshot(Revision revision, SearchQuery.Phase phase, long pathSize, double cost,
                    long states, long queued, long staleEntries) {
        public Snapshot { Objects.requireNonNull(revision); Objects.requireNonNull(phase); }
    }
    interface Workspace extends SearchSpace.Context {
        /** Monotone native storage, valid until State.close returns. No individual free.
         * Returned segments expire on retirement, not on this callback's return. */
        MemorySegment workspace(long bytes, long alignment);
    }
    interface Context extends Workspace {
        /** Child shares this query's source, initial state, work and bytes.
         * Requires explicit registry delegation limits. Forbidden during copy. */
        Delegate delegate(String strategy, SearchQuery.Limits limits);
        SearchSpace.Evaluation evaluate(long state);
        /** Calls the consumer synchronously; its context expires at consumer return.
         * Workspace allocations keep their query lease, while scratch expires immediately. */
        SearchSpace.Availability expand(long state, Consumer consumer);
        SearchSpace.Availability exhaustion();
    }
    /** Borrowed native query; C owns it until the parent retires. No close/free.
     * Every operation requires a live callback Context of the creating parent.
     * State.cancel/close have no such context: parent cancellation prevents
     * further work and parent retirement releases its children automatically. */
    interface Delegate {
        /** Last obtained immutable value, safe to retain after parent retirement. */
        Snapshot snapshot();
        Snapshot read(Context context);
        Snapshot advance(Context context, long maximumExpansions);
        Snapshot cancel(Context context);
        /** Complete native staging before emission. Refused sinks must stop;
         * this does not admit movement or publish the parent's final path. */
        Status copy(Context context, PathSink output);
    }
    @FunctionalInterface
    interface Consumer {
        /** False stops enumeration immediately. Cannot recursively query the source. */
        boolean offer(SearchSpace.Transition transition, Workspace context);
    }
    interface PathSink {
        long expectedSize();
        /** Append exactly expectedSize steps, root first. Refusal means stop. */
        boolean offer(SearchQuery.Step step);
    }
    interface State extends AutoCloseable {
        /** Initial snapshot only, consumed within create's callback, never from query.read. */
        Snapshot report();
        Snapshot advance(Context context, long maximumExpansions);
        Status copy(Context context, PathSink output);
        Status cancel();
        /** Must release host state once. Throwing is recorded, contained, never retried. */
        @Override void close();
    }
    /** Return a distinct state per query. Refuse with SearchException; every returned
     * state is closed exactly once, even if report subsequently throws. Context is borrowed. */
    State create(Input input, Context context);
}
