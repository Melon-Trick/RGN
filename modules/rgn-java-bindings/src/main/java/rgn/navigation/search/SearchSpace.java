// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.support.Revision;

/** Host-owned discrete problem. Revision includes geometry, goal, profile and cost semantics.
 * Shared sources keep no per-query progression. Calls are serialized, owner-thread and
 * non-reentrant. A* requires an admissible heuristic; ready costs/h are finite/nonnegative,
 * with h=0 at a goal. Dijkstra still validates this metadata. */
public interface SearchSpace {
    enum Availability {
        READY, MISSING_DATA, UNSUPPORTED, INVALID, WORK_LIMIT, MEMORY_LIMIT,
        STATE_LIMIT, STALE, ALLOCATION_FAILURE, CALLBACK_FAILURE, NUMERIC_RANGE
    }
    record Evaluation(Availability status, boolean goal, double heuristic) {
        public Evaluation { Objects.requireNonNull(status); }
    }
    /** priority orders equal-f frontier entries, not the path-wide objective.
     * IDs/actions preserve uint64 bits in Java longs, including zero. */
    record Transition(long target, long action, double cost, int priority) {}
    interface Context {
        long remainingWork();
        boolean consume(long credits);
        /** Native scratch quota, expiring at callback return. Do not forge an unscoped alias. */
        MemorySegment allocate(long bytes, long alignment);
    }
    @FunctionalInterface
    interface Sink {
        /** False means stop immediately. Accepted offers consume native work credits. */
        boolean offer(Transition transition);
    }
    /** Constant-time, nonthrowing metadata. Must remain valid throughout the query. */
    Revision revision();
    Evaluation evaluate(long state, Context context);
    /** READY promises complete enumeration of this discrete state's successors. */
    Availability expand(long state, Sink sink, Context context);
    /** Constant-time, nonthrowing completeness metadata, covered by revision.
     * Only READY permits NoPath on exhaustion; a known solution needs no global completeness. */
    Availability exhaustion();
}
