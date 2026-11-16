// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.search;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import rgn.internal.jni.navigation.search.BoundIncrementalQuery;
import rgn.support.Revision;
import rgn.support.Status;

/** Owned native incremental session, not an execution/admission authority. All
 * methods are owner-thread. Retains graph callbacks until replacement/destruction.
 * No hidden retry, restart, grant renewal or physical-world validity promise. */
public interface IncrementalQuery extends AutoCloseable {
    record Limits(long maximumStates, long maximumQueuedEntries, long maximumRetainedBytes,
                  long maximumScratchBytes, long maximumChangedStates) {
        public Limits {
            if (maximumStates < 0 || maximumQueuedEntries < 0 || maximumRetainedBytes < 0 ||
                maximumScratchBytes < 0 || maximumChangedStates < 0)
                throw new IllegalArgumentException("Negative incremental limits");
        }
    }
    record Request(long initial, long terminal, Revision revision) {
        public Request { Objects.requireNonNull(revision); }
    }
    record Open(String strategy, Request request, Limits limits, long work, long maximumKeyBytes,
                long maximumOutputBytes, SearchQuery.TransportLimits transport) {
        public Open {
            Objects.requireNonNull(strategy);
            Objects.requireNonNull(request);
            Objects.requireNonNull(limits);
            Objects.requireNonNull(transport);
            if (work < 0 || maximumKeyBytes < 0 || maximumOutputBytes < 0)
                throw new IllegalArgumentException("Negative incremental grant");
        }
    }
    /** Search snapshot and graph revision are distinct. Search statistics refer to
     * this accepted episode; retained state/peak cover the session. grantWork also
     * includes transport's native key/conversion costs; no total VM/RSS claim. */
    record Report(SearchQuery.Report search, Revision graph, long episode, long totalWork,
                  long peakScratchBytes, long pendingChangedStates, long grantWork) {}
    enum Disposition { ACCEPTED, BUSY, TERMINAL, INVALID_UPDATE, REQUIRES_RESTART, REFUSED }
    /** Operation status, mutation disposition/problem and current snapshot are
     * separate. A pre-entry Java refusal spends no new native episode grant. */
    record Mutation(Status status, Disposition disposition, SearchQuery.Phase problem, long work,
                    Report current) {}
    record Build(Report report, Optional<IncrementalQuery> query) {}
    record Copy(Report report, long requiredSteps, List<SearchQuery.Step> path) {}
    static Build open(RevisableSearchGraph graph, Open input) {
        return BoundIncrementalQuery.open(Objects.requireNonNull(graph),
                                          Objects.requireNonNull(input));
    }
    Report read();
    /** Slice counts dirty states and queue pops, not callback wall time. */
    Report advance(long maximumSteps);
    Mutation update(RevisableSearchGraph graph, SearchChanges changes, Request request, long work);
    /** Native LPA* requires restart for moving-start; D* Lite/D* support it. */
    Mutation reanchor(Request request, long work);
    Mutation refresh(Request request, long work);
    Report cancel();
    Copy copyPath();
    Optional<Throwable> callbackFailure();
    @Override void close();
}
