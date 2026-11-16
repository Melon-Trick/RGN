// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.avoidance;

import java.util.Objects;
import rgn.support.Revision;

/** Complete spatial index supplied by the host for one immutable set of actor observations. */
@FunctionalInterface
public interface NeighborIndex {
    enum Outcome { READY, OUTPUT_LIMIT, STALE, MISSING_COVERAGE, WORK_LIMIT, MEMORY_LIMIT }

    /**
     * READY supplies all matching indices in strictly increasing order. OUTPUT_LIMIT supplies
     * only the exact count, greater than the requested capacity. Other outcomes supply an empty
     * array and a zero count. The revision identifies the index that actually answered.
     * Do not mutate the result array during the enclosing RGN call.
     */
    record Reply(Revision revision, Outcome outcome, int requiredCount, int[] indices, long work) {
        public Reply {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(outcome);
            Objects.requireNonNull(indices);
        }
    }

    /**
     * Return closed-envelope overlaps in the captured actor order, excluding the requested body.
     * The query time checks freshness. Positions and envelopes remain those at sampledAt.
     * The callback runs synchronously on the snapshot owner thread with the supplied capacity
     * and remaining work. The host accounts for its search, including unsuccessful visits.
     * It guarantees coverage and completeness and keeps the indexed data immutable by revision.
     */
    Reply query(NeighborSnapshot.Query query, int capacity, long availableWork);
}
