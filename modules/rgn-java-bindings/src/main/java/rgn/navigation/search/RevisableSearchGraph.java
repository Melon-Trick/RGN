// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.Objects;
import rgn.support.Revision;

/** Immutable graph snapshot with stable revision-scoped IDs. A remesh without an
 * identity mapping requires explicit restart. Calls are serialized, non-reentrant.
 * Costs/bounds must be finite/nonnegative and estimates admissible/consistent for
 * the selected native strategy. The host reports every changed incident state. */
public interface RevisableSearchGraph {
    enum Adjacency { OUTGOING, INCOMING }
    record Presence(SearchSpace.Availability status, boolean present) {
        public Presence { Objects.requireNonNull(status); }
    }
    record Bound(SearchSpace.Availability status, double value) {
        public Bound { Objects.requireNonNull(status); }
    }
    /** Original directed orientation, including when enumerating incoming arcs.
     * IDs/actions preserve all uint64 bits; priority only orders equal candidates. */
    record Arc(long from, long target, long action, double cost, int priority) {}
    @FunctionalInterface interface Sink {
        /** Stop immediately on false. Native work is charged per accepted offer. */
        boolean offer(Arc arc);
    }
    /** Constant-time, nonthrowing metadata, stable throughout snapshot usage. */
    Revision revision();
    SearchSpace.Availability exhaustion();
    Presence presence(long state, SearchSpace.Context context);
    Bound estimate(long from, long to, SearchSpace.Context context);
    /** READY promises complete enumeration in the requested direction. */
    SearchSpace.Availability arcs(long state, Adjacency adjacency, Sink sink, SearchSpace.Context context);
}
