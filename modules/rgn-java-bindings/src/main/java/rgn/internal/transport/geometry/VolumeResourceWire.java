// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.geometry;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.Optional;
import rgn.geometry.volume.VolumeGeometry.BuildReport;
import rgn.geometry.volume.VolumeGeometry.Cell;
import rgn.geometry.volume.VolumeGeometry.CellRef;
import rgn.geometry.volume.VolumeGeometry.Detail;
import rgn.geometry.volume.VolumeGeometry.Info;
import rgn.geometry.volume.VolumeGeometry.Limits;
import rgn.geometry.volume.VolumeGeometry.QueryLimits;
import rgn.geometry.volume.VolumeGeometry.QueryReport;
import rgn.geometry.volume.VolumeGeometry.Statistics;
import rgn.geometry.volume.VolumeGeometry.StorageKind;
import rgn.geometry.volume.VolumeGeometry.Visitor;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnVolumeBuildInput;
import rgn.internal.ffm.RgnVolumeBuildReport;
import rgn.internal.ffm.RgnVolumeCell;
import rgn.internal.ffm.RgnVolumeCellRef;
import rgn.internal.ffm.RgnVolumeCellVisitor;
import rgn.internal.ffm.RgnVolumeInfo;
import rgn.internal.ffm.RgnVolumeQueryLimits;
import rgn.internal.ffm.RgnVolumeQueryReport;
import rgn.internal.ffm.RgnVolumeStatistics;
import rgn.internal.transport.CallbackStatus;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.Revision;
import rgn.support.Status;

/** Fixed value/callback conversion only. Traversal and classification stay in C++. */
public final class VolumeResourceWire {
    private VolumeResourceWire() {}
    public static Detail detail(int code) {
        if (code == RgnNative.rgnVolumeUnavailable())
            return Detail.UNAVAILABLE;
        if (code == RgnNative.rgnVolumeReady())
            return Detail.READY;
        if (code == RgnNative.rgnVolumeOutside())
            return Detail.OUTSIDE;
        if (code == RgnNative.rgnVolumeInvalidInput())
            return Detail.INVALID_INPUT;
        if (code == RgnNative.rgnVolumeInvalidSettings())
            return Detail.INVALID_SETTINGS;
        if (code == RgnNative.rgnVolumeNumericRange())
            return Detail.NUMERIC_RANGE;
        if (code == RgnNative.rgnVolumeWorkLimit())
            return Detail.WORK_LIMIT;
        if (code == RgnNative.rgnVolumeCellLimit())
            return Detail.CELL_LIMIT;
        if (code == RgnNative.rgnVolumeTemporaryMemoryLimit())
            return Detail.TEMPORARY_MEMORY_LIMIT;
        if (code == RgnNative.rgnVolumeRetainedMemoryLimit())
            return Detail.RETAINED_MEMORY_LIMIT;
        if (code == RgnNative.rgnVolumeAllocationFailure())
            return Detail.ALLOCATION_FAILURE;
        if (code == RgnNative.rgnVolumeResourceFailure())
            return Detail.RESOURCE_FAILURE;
        if (code == RgnNative.rgnVolumeCallbackFailure())
            return Detail.CALLBACK_FAILURE;
        if (code == RgnNative.rgnVolumeStale())
            return Detail.STALE;
        if (code == RgnNative.rgnVolumeStopped())
            return Detail.STOPPED;
        if (code == RgnNative.rgnVolumeMissingData())
            return Detail.MISSING_DATA;
        if (code == RgnNative.rgnVolumeUnsupported())
            return Detail.UNSUPPORTED;
        throw new LinkageError("Unknown volume detail: " + code);
    }
    public static Region region(int code) {
        if (code == RgnNative.rgnGeometryFree())
            return Region.FREE;
        if (code == RgnNative.rgnGeometryBlocked())
            return Region.BLOCKED;
        if (code == RgnNative.rgnGeometryMixed())
            return Region.MIXED;
        if (code == RgnNative.rgnGeometryUnknown())
            return Region.UNKNOWN;
        if (code == RgnNative.rgnGeometryMixedUnknown())
            return Region.MIXED_UNKNOWN;
        throw new LinkageError("Unknown geometry region: " + code);
    }
    public static Statistics statistics(MemorySegment s) {
        return new Statistics(
            RgnVolumeStatistics.work(s), RgnVolumeStatistics.classifications(s),
            RgnVolumeStatistics.cells(s), RgnVolumeStatistics.branches(s),
            RgnVolumeStatistics.leaves(s), RgnVolumeStatistics.freeLeaves(s),
            RgnVolumeStatistics.blockedLeaves(s), RgnVolumeStatistics.mixedLeaves(s),
            RgnVolumeStatistics.unknownLeaves(s), RgnVolumeStatistics.peakTemporaryBytes(s),
            RgnVolumeStatistics.retainedBytes(s), RgnVolumeStatistics.peakRetainedBytes(s),
            RgnVolumeStatistics.controlBytes(s), RgnVolumeStatistics.descriptorBytes(s),
            RgnVolumeStatistics.deepestLeaf(s));
    }
    public static BuildReport report(Status status, MemorySegment out, long bytes,
                                     HostCallbacks callbacks) {
        return new BuildReport(status, detail(RgnVolumeBuildReport.detail(out)),
                               RgnVolumeBuildReport.work(out),
                               statistics(RgnVolumeBuildReport.statistics(out)),
                               RgnVolumeBuildReport.transportControlBytes(out), bytes,
                               Optional.ofNullable(callbacks.takeFailure()));
    }
    public static Info info(MemorySegment out) {
        var kind = RgnVolumeInfo.storageKind(out);
        StorageKind storage;
        if (kind == RgnNative.rgnVolumeStorageNative())
            storage = StorageKind.NATIVE;
        else if (kind == RgnNative.rgnVolumeStorageExternal())
            storage = StorageKind.EXTERNAL;
        else
            throw new LinkageError("Unknown volume storage kind");
        return new Info(GeometryWire.revision(RgnVolumeInfo.revision(out)),
                        GeometryWire.point(RgnVolumeInfo.origin(out)),
                        GeometryWire.bounds(RgnVolumeInfo.localBounds(out)),
                        RgnVolumeInfo.maximumDepth(out), RgnVolumeInfo.fullyKnown(out) != 0,
                        statistics(RgnVolumeInfo.statistics(out)), storage,
                        RgnVolumeInfo.declaredExternalBytes(out));
    }
    public static MemorySegment input(SegmentAllocator wire, Revision revision, Domain domain,
                                      Limits limits) {
        var out = RgnVolumeBuildInput.allocate(wire);
        GeometryWire.write(RgnVolumeBuildInput.revision(out), revision);
        GeometryWire.write(RgnVolumeBuildInput.origin(out), domain.origin());
        GeometryWire.write(RgnVolumeBuildInput.localBounds(out), domain.localBounds());
        RgnVolumeBuildInput.maximumDepth(out, domain.maximumDepth());
        RgnVolumeBuildInput.temporaryBytes(out, limits.temporaryBytes());
        RgnVolumeBuildInput.retainedBytes(out, limits.retainedBytes());
        RgnVolumeBuildInput.cells(out, limits.cells());
        RgnVolumeBuildInput.work(out, limits.work());
        return out;
    }
    public static MemorySegment limits(SegmentAllocator wire, QueryLimits limits) {
        var out = RgnVolumeQueryLimits.allocate(wire);
        RgnVolumeQueryLimits.work(out, limits.work());
        RgnVolumeQueryLimits.scratchBytes(out, limits.scratchBytes());
        return out;
    }
    public static QueryReport query(Status status, MemorySegment out, long bytes,
                                    HostCallbacks callbacks) {
        return new QueryReport(
            status, detail(RgnVolumeQueryReport.detail(out)),
            GeometryWire.revision(RgnVolumeQueryReport.revision(out)),
            RgnVolumeQueryReport.work(out), RgnVolumeQueryReport.peakTemporaryBytes(out),
            RgnVolumeQueryReport.visitedCells(out), RgnVolumeQueryReport.offeredCells(out),
            NativeStatus.decode(RgnVolumeQueryReport.callbackStatus(out)), bytes,
            Optional.ofNullable(callbacks.takeFailure()));
    }
    public static Cell cell(MemorySegment out) {
        var ref = RgnVolumeCell.reference(out);
        return new Cell(new CellRef(GeometryWire.revision(RgnVolumeCellRef.revision(ref)),
                                    Integer.toUnsignedLong(RgnVolumeCellRef.value(ref))),
                        GeometryWire.bounds(RgnVolumeCell.bounds(out)),
                        region(RgnVolumeCell.region(out)), RgnVolumeCell.depth(out),
                        RgnVolumeCell.leaf(out) != 0);
    }
    public static MemorySegment reference(SegmentAllocator wire, CellRef reference) {
        if (reference.value() < 0 || reference.value() > 0xffffffffL)
            throw new IllegalArgumentException("Cell ID is not uint32");
        var out = RgnVolumeCellRef.allocate(wire);
        GeometryWire.write(RgnVolumeCellRef.revision(out), reference.revision());
        RgnVolumeCellRef.value(out, (int)reference.value());
        return out;
    }
    /** One fixed copied cell per offer: O(1) wire conversion, no retained native view.
     * Host/VM allocations and native traversal/scratch have separate costs. */
    public static MemorySegment visitor(Arena lifetime, Visitor visitor, HostCallbacks callbacks) {
        return RgnVolumeCellVisitor.allocate((user, input, available, work) -> {
            try {
                var value =
                    visitor.offer(cell(input.reinterpret(RgnVolumeCell.sizeof())), available);
                return CallbackStatus.outcome(value.status(), value.work(), available, work);
            } catch (Throwable failure) {
                return callbacks.failed(failure);
            }
        }, lifetime);
    }
}
