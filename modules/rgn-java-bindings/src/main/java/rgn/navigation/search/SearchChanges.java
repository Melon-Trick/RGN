// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.BoundSearchChanges;
import rgn.support.Revision;
import rgn.support.Status;

/** Owned immutable native change batch, shared by native updates, not copied per
 * session. Owner-thread access/close; no omissions detection or ID remapping. */
public interface SearchChanges extends AutoCloseable {
    /** NOT_STARTED means native preflight did not enter the batch builder. */
    enum Phase {
        NOT_STARTED,
        READY,
        INVALID_REVISION,
        STATE_LIMIT,
        WORK_LIMIT,
        MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        RESOURCE_FAILURE
    }
    record Limits(long maximumInputStates, long maximumInputBytes, long maximumBytes, long work,
                  long maximumWireBytes) {
        public Limits {
            if (maximumInputStates < 0 || maximumInputBytes < 0 || maximumBytes < 0 || work < 0 ||
                maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative change limits");
        }
    }
    record Report(Status status, Phase phase, long work, long inputStates, long changedStates,
                  long residentBytes, long peakBytes, long quotaControlBytes, long inputBytes,
                  long transportControlBytes, long wireBytes) {}
    record Build(Report report, Optional<SearchChanges> changes) {}
    /** Synchronously consumes IDs under explicit caps; native code sorts/deduplicates.
     * The caller may modify its array after return. Load the product library first. */
    static Build create(Revision from, Revision to, long[] states, Limits limits) {
        return BoundSearchChanges.create(Objects.requireNonNull(from), Objects.requireNonNull(to),
                                         Objects.requireNonNull(states),
                                         Objects.requireNonNull(limits));
    }
    Report inspect();
    /** Refusal preserves the native owner; no callbacks or output files. */
    @Override void close();
}
