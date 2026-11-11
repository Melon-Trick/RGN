// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.field;

import java.util.Objects;
import java.util.Optional;
import rgn.internal.runtime.field.NativeDestinationTable;
import rgn.navigation.search.RevisableSearchGraph;
import rgn.navigation.search.SearchQuery;
import rgn.support.Revision;
import rgn.support.Status;

/** Immutable shared native reverse-search result. It retains no graph or physical authority. */
public interface DestinationTable extends AutoCloseable {
    record Memory(long residentBytes, long peakBytes, long controlBytes) {}
    record ReadLimits(long maximumWireBytes, long scratchBytes, long work) {
        public ReadLimits {
            if (maximumWireBytes < 0 || scratchBytes < 0 || work < 0)
                throw new IllegalArgumentException("Table read limits must be nonnegative");
        }
    }
    record Step(long target, long action) {}
    /** READY with no step identifies the root; NO_PATH is absent coverage. */
    record Lookup(Status status, Optional<Step> step, long work, long wireBytes) {}
    /** Build-attempt payload and traversal counters, not heap/RSS or aggregate live versions. */
    record Statistics(Revision graph, long destination, long work, long states,
                      SearchQuery.Statistics traversal, Memory table, long ownerBytes,
                      SearchQuery.Phase problem) {}
    record Inspection(Status status, Optional<Statistics> statistics, long wireBytes) {}
    /** Wire and callback limits exclude VM/allocator metadata and host allocations. */
    record Input(long destination, SearchQuery.Limits limits, long work, long maximumWireBytes,
                 long maximumCallbackBytes) {
        public Input {
            Objects.requireNonNull(limits);
            if (work < 0 || maximumWireBytes < 0 || maximumCallbackBytes < 0)
                throw new IllegalArgumentException("Negative table grant");
        }
    }
    record Build(Status status, Optional<DestinationTable> table, Optional<Statistics> statistics,
                 long wireBytes, Optional<Throwable> callbackFailure) {}
    /** Graph and its metadata must be coherent/immutable through this synchronous build only. */
    static Build build(RevisableSearchGraph graph, Input input) {
        return NativeDestinationTable.build(Objects.requireNonNull(graph),
                                            Objects.requireNonNull(input));
    }
    DestinationTable share();
    Lookup lookup(long state, Revision expectedGraph, ReadLimits limits);
    Inspection statistics(long maximumWireBytes);
    @Override void close();
}
