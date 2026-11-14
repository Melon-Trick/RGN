// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.support.Revision;
import rgn.support.Status;

/** Host extension of the native static registry. It must honor the source, exact
 * objective, quotas and advertised algorithm guarantees; FOUND is never admission.
 * Native accounting replaces work/source/expansions/generated/bytes. Snapshot states
 * and queued include delegated state; staleEntries is a cumulative host counter. */
@FunctionalInterface
public interface SearchAlgorithm {
    public record Input(Revision revision, long initial, SearchQuery.Limits limits) {
        public Input {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(limits);
        }
    }
    public record Snapshot(Revision revision, SearchQuery.Phase phase, long pathSize, double cost,
                           long states, long queued, long staleEntries) {
        public Snapshot {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(phase);
        }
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
    /** Borrowed native query; its native parent owns it until retirement. No close/free.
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
        Snapshot report();
        Snapshot advance(Context context, long maxExpansions);
        Status copy(Context context, PathSink output);
        Status cancel();
        @Override void close();
    }
    /** Return a distinct state per query. Refuse with SearchException; every returned
     * state is closed exactly once, even if report subsequently throws. Context is borrowed. */
    State create(Input input, Context context);
}
