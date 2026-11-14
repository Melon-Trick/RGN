// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.internal.jni.navigation.search.BoundSearchQuery;
import rgn.support.Revision;
import rgn.support.Status;

/** Owned native static search. No navigation admission/authority or implicit retries.
 * Load the existing RGN product library before open. All methods are owner-thread.
 * Source and callbacks remain reachable until native destruction succeeds. */
public interface SearchQuery extends AutoCloseable {
    enum Phase {
        IN_PROGRESS,
        FOUND,
        NO_PATH,
        WORK_LIMIT,
        MEMORY_LIMIT,
        STATE_LIMIT,
        FRONTIER_LIMIT,
        MISSING_DATA,
        STALE,
        UNSUPPORTED,
        INVALID_SOURCE,
        CANCELLED,
        ALLOCATION_FAILURE,
        CALLBACK_FAILURE,
        NUMERIC_RANGE
    }
    record Limits(long maximumStates, long maximumQueuedEntries, long maximumBytes) {
        public Limits {
            if (maximumStates < 0 || maximumQueuedEntries < 0 || maximumBytes < 0)
                throw new IllegalArgumentException("Negative search limits");
        }
    }
    /** Logical binding records/key/output payload and callback visited bytes, excluding VM objects,
     * stubs, allocator metadata, host work and native search/staging. No RSS claim.
     * JNI record sizes belong to the native projection, not a former C ABI layout.
     * Fixed native controls are reported separately; callback scratch is also capped.
     * maximumPathSteps bounds Java list elements, separately from native states. */
    record TransportLimits(long maximumWireBytes, long maximumCallbackBytes, int maximumPathSteps) {
        public TransportLimits {
            if (maximumWireBytes < 0 || maximumCallbackBytes < 0 || maximumPathSteps < 0)
                throw new IllegalArgumentException("Negative search transport limits");
        }
    }
    record Request(String strategy, long initial, long work, Limits limits, long maximumKeyBytes,
                   long maximumOutputBytes, TransportLimits transport) {
        public Request {
            Objects.requireNonNull(strategy);
            Objects.requireNonNull(limits);
            Objects.requireNonNull(transport);
            if (work < 0 || maximumKeyBytes < 0 || maximumOutputBytes < 0)
                throw new IllegalArgumentException("Negative search grant");
        }
    }
    record Statistics(long work, long sourceCalls, long expansions, long generated,
                      long staleEntries, long states, long queued, long residentBytes,
                      long peakBytes, long controlBytes) {}
    /** status describes this operation; phase is the native query snapshot.
     * A Java refusal before entry preserves the previous native phase and counters. */
    record Report(Status status, Revision revision, Phase phase, long pathSize, double cost,
                  Statistics statistics, long outputPeakBytes, long transportControlBytes,
                  long wireBytes, Optional<Throwable> callbackFailure) {}
    record Build(Report report, Optional<SearchQuery> query) {}
    /** action enters this state and is absent at root; cost is a rounded prefix summary.
     * Do not sum displayed prefixes or use them as exact objective labels. */
    record Step(long state, OptionalLong action, double cost) {}
    record Copy(Report report, long requiredSteps, List<Step> path) {}
    final class SearchException extends RuntimeException {
        private final Status status;
        public SearchException(Status status) {
            super("Search: " + status);
            this.status = Objects.requireNonNull(status);
        }
        public Status status() { return status; }
    }
    /** Selects the existing integrated registry. Unknown keys refuse without fallback. */
    static Build open(SearchSpace source, Request request) {
        return BoundSearchQuery.open(Objects.requireNonNull(source),
                                     Objects.requireNonNull(request));
    }
    Report read();
    /** Slices expansions, not callback wall time. Uses the original cumulative grant. */
    Report advance(long maximumExpansions);
    Report cancel();
    /** Publishes a complete owned path or an empty result. Never renews output credits. */
    Copy copyPath();
    /** The first host/VM cause remains inspectable even after close. */
    Optional<Throwable> callbackFailure();
    @Override void close();
}
