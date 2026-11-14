// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry.volume;

import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeProvider;
import rgn.support.QueryContext;
import rgn.support.Revision;

/** JVM projection quotas only; validation/traversal and the query scope stay native. */
final class BoundProvider implements VolumeProvider {
    private final VolumeProvider host;
    private final VolumeControls controls;
    private final long maximumBytes;
    BoundProvider(VolumeProvider host, VolumeControls controls, long maximumBytes) {
        this.host = host;
        this.controls = controls;
        this.maximumBytes = maximumBytes;
    }
    @Override
    public Revision revision() {
        return host.revision();
    }
    @Override
    public CellResult locate(Vec3 point, QueryContext context) {
        if (maximumBytes < controls.callbackLocateBytes())
            return new CellResult(Detail.TEMPORARY_MEMORY_LIMIT, Optional.empty(), 0);
        return host.locate(point, context);
    }
    @Override
    public CellResult cell(long id, QueryContext context) {
        if (maximumBytes < controls.callbackCellBytes())
            return new CellResult(Detail.TEMPORARY_MEMORY_LIMIT, Optional.empty(), 0);
        return host.cell(id, context);
    }
    @Override
    public RegionResult classify(Bounds bounds, QueryContext context) {
        if (maximumBytes < controls.callbackClassifyBytes())
            return new RegionResult(Detail.TEMPORARY_MEMORY_LIMIT, Optional.empty(), 0);
        return host.classify(bounds, context);
    }
    private static final class BudgetSink implements Sink {
        private final Sink target;
        private final long cellBytes;
        private final QueryContext context;
        private long remaining;
        private boolean failed, stopped;
        BudgetSink(Sink target, long cellBytes, long remaining, QueryContext context) {
            this.target = target;
            this.cellBytes = cellBytes;
            this.remaining = remaining;
            this.context = context;
        }
        @Override
        public boolean offer(Cell cell) {
            // Reuse the real native borrow for thread/expiry checks, including
            // after exhaustion. A quota stop must not hide an expired sink.
            context.remainingWork();
            // K offers: O(K) debit, O(1) auxiliary state; no retained cells.
            // Fixed-size projection only, not a traversal or validation algorithm.
            // A host ignoring false cannot obtain another conversion/renew the cap.
            if (stopped)
                return false;
            if (remaining < cellBytes) {
                failed = true;
                stopped = true;
                return false;
            }
            remaining -= cellBytes;
            if (!target.offer(cell)) {
                stopped = true;
                return false;
            }
            return true;
        }
    }
    @Override
    public VisitResult visit(Bounds bounds, Sink sink, QueryContext context) {
        if (maximumBytes < controls.callbackVisitBytes())
            return new VisitResult(Detail.TEMPORARY_MEMORY_LIMIT, 0);
        var bounded = new BudgetSink(sink, controls.cellBytes(),
                                     maximumBytes - controls.callbackVisitBytes(), context);
        var result = host.visit(bounds, bounded, context);
        return bounded.failed
            ? new VisitResult(Detail.TEMPORARY_MEMORY_LIMIT, result.visitedCells())
            : result;
    }
}
