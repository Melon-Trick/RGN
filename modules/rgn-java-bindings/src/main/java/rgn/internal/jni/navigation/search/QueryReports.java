// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.navigation.search;

import java.util.Optional;
import rgn.navigation.search.SearchQuery;
import rgn.support.Revision;
import rgn.support.Status;

/** Public report policy shared by static and incremental JNI facades. */
public final class QueryReports {
    private QueryReports() {}

    static RawValues.Limits limits(long work, long key, long output,
                                   SearchQuery.TransportLimits transport, boolean incremental) {
        var controls = NativeRawQuery.controls();
        long source = incremental ? controls.graphBytes() : controls.staticSourceBytes();
        long fixed =
            Math.addExact(controls.peerBytes(), Math.addExact(source, controls.grantBytes()));
        // An incremental update may hold the old and candidate graph/grant at once.
        // These are structural controls only; all variable caps remain caller-owned.
        if (incremental)
            fixed = Math.addExact(fixed, Math.addExact(source, controls.grantBytes()));
        return new RawValues.Limits(work, key, output, transport.maximumCallbackBytes(),
                                    transport.maximumWireBytes(), fixed,
                                    transport.maximumPathSteps());
    }

    static SearchQuery.Report refusal(Status status) {
        return new SearchQuery.Report(
            status, new Revision(0, 0), SearchQuery.Phase.INVALID_SOURCE, 0, 0,
            new SearchQuery.Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0, 0), 0, 0, 0, Optional.empty());
    }

    static SearchQuery.Report report(RawValues.Search search, RawValues.Metrics memory,
                                     Optional<Throwable> failure, Status status) {
        return new SearchQuery.Report(status, search.revision(), search.status(), search.pathSize(),
                                      search.cost(), search.statistics(), memory.outputPeakBytes(),
                                      memory.controlBytes(), memory.wireBytes(), failure);
    }

    public static Status phase(SearchQuery.Phase phase) {
        return switch (phase) {
            case IN_PROGRESS -> Status.PLANNING;
            case FOUND -> Status.READY;
            case NO_PATH -> Status.NO_PATH;
            case WORK_LIMIT -> Status.WORK_LIMIT;
            case MEMORY_LIMIT, STATE_LIMIT, FRONTIER_LIMIT -> Status.MEMORY_LIMIT;
            case MISSING_DATA -> Status.MISSING_DATA;
            case STALE -> Status.STALE;
            case UNSUPPORTED -> Status.UNSUPPORTED;
            case INVALID_SOURCE -> Status.INVALID;
            case CANCELLED -> Status.CANCELLED;
            case ALLOCATION_FAILURE -> Status.ALLOCATION_FAILURE;
            case CALLBACK_FAILURE -> Status.CALLBACK_FAILURE;
            case NUMERIC_RANGE -> Status.NUMERIC_RANGE;
        };
    }
}
