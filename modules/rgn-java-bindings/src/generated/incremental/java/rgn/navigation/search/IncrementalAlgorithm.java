// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.Objects;
import rgn.support.Revision;
import rgn.support.Status;

/** Extension of the native incremental registry, not a second solver runtime.
 * Native accounting owns work/bytes/source calls. Snapshot ownSteps,
 * ownExpansions and ownPendingChangedStates exclude delegated descendants. */
@FunctionalInterface
public interface IncrementalAlgorithm {
    public record Capabilities(boolean movingStart, boolean refresh) {
        public Capabilities {}
    }
    public record
        Input(Revision graph, IncrementalQuery.Request request, IncrementalQuery.Limits limits) {
        public Input {
            Objects.requireNonNull(graph);
            Objects.requireNonNull(request);
            Objects.requireNonNull(limits);
        }
    }
    public record Snapshot(SearchAlgorithm.Snapshot search, long ownSteps, long ownExpansions,
                           long ownPendingChangedStates) {
        public Snapshot { Objects.requireNonNull(search); }
    }
    public record Change(Operation operation, Revision graph, IncrementalQuery.Request request,
                         long changedStates) {
        public Change {
            Objects.requireNonNull(operation);
            Objects.requireNonNull(graph);
            Objects.requireNonNull(request);
        }
    }
    public record Mutation(IncrementalQuery.Disposition disposition, SearchQuery.Phase problem,
                           Snapshot snapshot) {
        public Mutation {
            Objects.requireNonNull(disposition);
            Objects.requireNonNull(problem);
            Objects.requireNonNull(snapshot);
        }
    }
    public enum Operation { UPDATE, REANCHOR, REFRESH }
    interface Context extends SearchAlgorithm.Workspace {
        RevisableSearchGraph.Presence presence(long state);
        RevisableSearchGraph.Bound estimate(long from, long to);
        SearchSpace.Availability arcs(long state, RevisableSearchGraph.Adjacency direction,
                                      Consumer consumer);
        /** Only within mutate, bounded by Change.changedStates. No batch copy. */
        long changedState(long index);
        long remainingSteps();
        Delegate delegate(String strategy, IncrementalQuery.Limits limits);
    }
    @FunctionalInterface
    interface Consumer {
        boolean offer(RevisableSearchGraph.Arc arc, SearchAlgorithm.Workspace context);
    }
    /** Borrowed child alias, valid only with a live context of its creating parent. */
    interface Delegate {
        IncrementalQuery.Report snapshot();
        IncrementalQuery.Report read(Context context);
        IncrementalQuery.Report advance(Context context, long maximumSteps);
        IncrementalQuery.Mutation mutate(Context context);
        IncrementalQuery.Report cancel(Context context);
        Status copy(Context context, SearchAlgorithm.PathSink sink);
        /** Explicit release during an allowed callback; no independent close/free. */
        Status release(Context context);
    }
    interface State extends AutoCloseable {
        Snapshot report();
        Snapshot advance(Context context, long maximumSteps);
        Mutation mutate(Context context, Change change);
        Status copy(Context context, SearchAlgorithm.PathSink sink);
        Status cancel();
        @Override void close();
    }
    /** Return a distinct state per session and honor the declared algorithm/source
     * guarantees. The native bridge validates protocol/resources, not optimality
     * of arbitrary host code. Context is borrowed until this call returns. */
    State create(Input input, Context context);
}
