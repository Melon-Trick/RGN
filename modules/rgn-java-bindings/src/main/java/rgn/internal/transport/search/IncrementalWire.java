// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.search;

import java.lang.foreign.MemorySegment;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnIncrementalRequest;
import rgn.internal.ffm.RgnIncrementalLimits;
import rgn.internal.ffm.RgnIncrementalReport;
import rgn.internal.ffm.RgnSearchChangesReport;
import rgn.internal.transport.GeometryWire;
import rgn.navigation.search.IncrementalQuery;
import rgn.navigation.search.SearchChanges;
import rgn.support.Revision;
import rgn.support.Status;

/** Incremental-only value conversion; shared search snapshots remain in SearchWire. */
public final class IncrementalWire {
    private IncrementalWire() {}
    public static IncrementalQuery.Request request(MemorySegment value) {
        return new IncrementalQuery.Request(RgnIncrementalRequest.initial(value), RgnIncrementalRequest.terminal(value),
            GeometryWire.revision(RgnIncrementalRequest.revision(value)));
    }
    public static IncrementalQuery.Limits limits(MemorySegment value) {
        return new IncrementalQuery.Limits(RgnIncrementalLimits.maximumStates(value), RgnIncrementalLimits.maximumQueuedEntries(value),
            RgnIncrementalLimits.maximumRetainedBytes(value), RgnIncrementalLimits.maximumScratchBytes(value),
            RgnIncrementalLimits.maximumChangedStates(value));
    }
    public static int disposition(IncrementalQuery.Disposition value) {
        return switch (value) {
            case ACCEPTED -> RgnNative.rgnIncrementalAccepted(); case BUSY -> RgnNative.rgnIncrementalBusy();
            case TERMINAL -> RgnNative.rgnIncrementalTerminal(); case INVALID_UPDATE -> RgnNative.rgnIncrementalInvalidUpdate();
            case REQUIRES_RESTART -> RgnNative.rgnIncrementalRequiresRestart(); case REFUSED -> RgnNative.rgnIncrementalRefused();
        };
    }
    public static void request(MemorySegment out, IncrementalQuery.Request value) {
        RgnIncrementalRequest.initial(out, value.initial()); RgnIncrementalRequest.terminal(out, value.terminal());
        GeometryWire.write(RgnIncrementalRequest.revision(out), value.revision());
    }
    public static void limits(MemorySegment out, IncrementalQuery.Limits value) {
        RgnIncrementalLimits.maximumStates(out, value.maximumStates());
        RgnIncrementalLimits.maximumQueuedEntries(out, value.maximumQueuedEntries());
        RgnIncrementalLimits.maximumRetainedBytes(out, value.maximumRetainedBytes());
        RgnIncrementalLimits.maximumScratchBytes(out, value.maximumScratchBytes());
        RgnIncrementalLimits.maximumChangedStates(out, value.maximumChangedStates());
    }
    public static IncrementalQuery.Report report(Status status, MemorySegment out, long bytes, Throwable failure) {
        return new IncrementalQuery.Report(SearchWire.report(status, RgnIncrementalReport.search(out), bytes, failure),
            GeometryWire.revision(RgnIncrementalReport.graph(out)), RgnIncrementalReport.episode(out),
            RgnIncrementalReport.totalWork(out), RgnIncrementalReport.peakScratchBytes(out),
            RgnIncrementalReport.pendingChangedStates(out), RgnIncrementalReport.grantWork(out));
    }
    public static IncrementalQuery.Report refusal(Status status, IncrementalQuery.Report old, long bytes, Throwable failure) {
        return new IncrementalQuery.Report(SearchWire.refusal(status, old == null ? null : old.search(), bytes, failure),
            old == null ? new Revision(0, 0) : old.graph(), old == null ? 0 : old.episode(), old == null ? 0 : old.totalWork(),
            old == null ? 0 : old.peakScratchBytes(), old == null ? 0 : old.pendingChangedStates(), old == null ? 0 : old.grantWork());
    }
    public static IncrementalQuery.Disposition disposition(int code) {
        if (code == RgnNative.rgnIncrementalAccepted()) return IncrementalQuery.Disposition.ACCEPTED;
        if (code == RgnNative.rgnIncrementalBusy()) return IncrementalQuery.Disposition.BUSY;
        if (code == RgnNative.rgnIncrementalTerminal()) return IncrementalQuery.Disposition.TERMINAL;
        if (code == RgnNative.rgnIncrementalInvalidUpdate()) return IncrementalQuery.Disposition.INVALID_UPDATE;
        if (code == RgnNative.rgnIncrementalRequiresRestart()) return IncrementalQuery.Disposition.REQUIRES_RESTART;
        if (code == RgnNative.rgnIncrementalRefused()) return IncrementalQuery.Disposition.REFUSED;
        throw new LinkageError("Unknown incremental disposition: " + code);
    }
    private static SearchChanges.Phase changesPhase(int code) {
        if (code == RgnNative.rgnSearchChangesReady()) return SearchChanges.Phase.READY;
        if (code == RgnNative.rgnSearchChangesInvalidRevision()) return SearchChanges.Phase.INVALID_REVISION;
        if (code == RgnNative.rgnSearchChangesStateLimit()) return SearchChanges.Phase.STATE_LIMIT;
        if (code == RgnNative.rgnSearchChangesWorkLimit()) return SearchChanges.Phase.WORK_LIMIT;
        if (code == RgnNative.rgnSearchChangesMemoryLimit()) return SearchChanges.Phase.MEMORY_LIMIT;
        if (code == RgnNative.rgnSearchChangesAllocationFailure()) return SearchChanges.Phase.ALLOCATION_FAILURE;
        if (code == RgnNative.rgnSearchChangesResourceFailure()) return SearchChanges.Phase.RESOURCE_FAILURE;
        throw new LinkageError("Unknown change phase: " + code);
    }
    public static SearchChanges.Report changes(Status status, MemorySegment out, long bytes) {
        return new SearchChanges.Report(status, changesPhase(RgnSearchChangesReport.status(out)), RgnSearchChangesReport.work(out),
            RgnSearchChangesReport.inputStates(out), RgnSearchChangesReport.changedStates(out), RgnSearchChangesReport.residentBytes(out),
            RgnSearchChangesReport.peakBytes(out), RgnSearchChangesReport.quotaControlBytes(out), RgnSearchChangesReport.inputBytes(out),
            RgnSearchChangesReport.transportControlBytes(out), bytes);
    }
}
