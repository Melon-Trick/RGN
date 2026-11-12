// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.geometry;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.OptionalLong;
import rgn.geometry.ground.GroundMesh.ImportDetail;
import rgn.geometry.ground.GroundMesh.ImportIssue;
import rgn.geometry.ground.GroundMesh.ImportLimits;
import rgn.geometry.ground.GroundMesh.ImportReport;
import rgn.geometry.ground.GroundMesh.Topology;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnGroundMeshImportInput;
import rgn.internal.ffm.RgnGroundMeshImportReport;
import rgn.internal.ffm.RgnGroundPolygon;
import rgn.internal.ffm.RgnGroundCorner;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.support.Status;

/** Wire representation only. All topology, precision and edge validation stays in the kernel. */
public final class GroundImportWire {
    private GroundImportWire() {}
    private static ImportDetail detail(int value) {
        if (value == RgnNative.rgnMeshImportUnavailable())
            return ImportDetail.UNAVAILABLE;
        if (value == RgnNative.rgnMeshImportImported())
            return ImportDetail.IMPORTED;
        if (value == RgnNative.rgnMeshImportEmpty())
            return ImportDetail.EMPTY;
        if (value == RgnNative.rgnMeshImportInvalidInput())
            return ImportDetail.INVALID_INPUT;
        if (value == RgnNative.rgnMeshImportInvalidSettings())
            return ImportDetail.INVALID_SETTINGS;
        if (value == RgnNative.rgnMeshImportPrecisionLoss())
            return ImportDetail.PRECISION_LOSS;
        if (value == RgnNative.rgnMeshImportNumericRange())
            return ImportDetail.NUMERIC_RANGE;
        if (value == RgnNative.rgnMeshImportWorkLimit())
            return ImportDetail.WORK_LIMIT;
        if (value == RgnNative.rgnMeshImportVertexLimit())
            return ImportDetail.VERTEX_LIMIT;
        if (value == RgnNative.rgnMeshImportPolygonLimit())
            return ImportDetail.POLYGON_LIMIT;
        if (value == RgnNative.rgnMeshImportCornerLimit())
            return ImportDetail.CORNER_LIMIT;
        if (value == RgnNative.rgnMeshImportRetainedMemoryLimit())
            return ImportDetail.RETAINED_MEMORY_LIMIT;
        if (value == RgnNative.rgnMeshImportAllocationFailure())
            return ImportDetail.ALLOCATION_FAILURE;
        if (value == RgnNative.rgnMeshImportResourceFailure())
            return ImportDetail.RESOURCE_FAILURE;
        throw new LinkageError("Unknown import detail: " + value);
    }
    private static ImportIssue issue(int value) {
        if (value == RgnNative.rgnMeshImportIssueNone())
            return ImportIssue.NONE;
        if (value == RgnNative.rgnMeshImportIssueRevision())
            return ImportIssue.REVISION;
        if (value == RgnNative.rgnMeshImportIssueFrame())
            return ImportIssue.FRAME;
        if (value == RgnNative.rgnMeshImportIssueSettings())
            return ImportIssue.SETTINGS;
        if (value == RgnNative.rgnMeshImportIssueVertex())
            return ImportIssue.VERTEX;
        if (value == RgnNative.rgnMeshImportIssuePolygon())
            return ImportIssue.POLYGON;
        if (value == RgnNative.rgnMeshImportIssueCorner())
            return ImportIssue.CORNER;
        if (value == RgnNative.rgnMeshImportIssueEdge())
            return ImportIssue.EDGE;
        throw new LinkageError("Unknown import issue: " + value);
    }
    private static int uint32(long value) {
        if (value < 0 || value > 0xffffffffL)
            throw new IllegalArgumentException("Topology index is not uint32");
        return (int)value;
    }
    public static MemorySegment input(SegmentAllocator wire, Topology value, ImportLimits limits) {
        var out = RgnGroundMeshImportInput.allocate(wire);
        GeometryWire.write(RgnGroundMeshImportInput.revision(out), value.revision());
        GeometryWire.write(RgnGroundMeshImportInput.origin(out), value.origin());
        RgnGroundMeshImportInput.up(out, GroundWire.up(value.up()));
        RgnGroundMeshImportInput.settings(out, GroundMeshWire.settings(wire, value.settings()));
        int vertexCount = value.vertices().size(), polygonCount = value.polygons().size(),
            cornerCount = value.corners().size();
        // V+P+C rows: O(V+P+C) bounded wire/encoding; no retained Java topology
        // or math validation. Native conversion/storage and VM overhead are separate.
        var vertices = RgnVec3.allocateArray(vertexCount, wire);
        var polygons = RgnGroundPolygon.allocateArray(polygonCount, wire);
        var corners = RgnGroundCorner.allocateArray(cornerCount, wire);
        int index = 0;
        for (var row : value.vertices())
            GeometryWire.write(RgnVec3.asSlice(vertices, index++), row);
        if (index != vertexCount)
            throw new IllegalArgumentException("Vertex table changed");
        index = 0;
        for (var row : value.polygons()) {
            var item = RgnGroundPolygon.asSlice(polygons, index++);
            RgnGroundPolygon.firstCorner(item, row.firstCorner());
            RgnGroundPolygon.cornerCount(item, row.cornerCount());
            GeometryWire.write(RgnGroundPolygon.center(item), row.center());
        }
        if (index != polygonCount)
            throw new IllegalArgumentException("Polygon table changed");
        index = 0;
        for (var row : value.corners()) {
            var item = RgnGroundCorner.asSlice(corners, index++);
            RgnGroundCorner.vertex(item, uint32(row.vertex()));
            RgnGroundCorner.hasNeighbor(item, row.neighbor().isPresent() ? 1 : 0);
            RgnGroundCorner.neighbor(
                item, row.neighbor().isPresent() ? uint32(row.neighbor().getAsLong()) : 0);
        }
        if (index != cornerCount)
            throw new IllegalArgumentException("Corner table changed");
        RgnGroundMeshImportInput.vertices(out, vertices);
        RgnGroundMeshImportInput.vertexCount(out, vertexCount);
        RgnGroundMeshImportInput.polygons(out, polygons);
        RgnGroundMeshImportInput.polygonCount(out, polygonCount);
        RgnGroundMeshImportInput.corners(out, corners);
        RgnGroundMeshImportInput.cornerCount(out, cornerCount);
        RgnGroundMeshImportInput.work(out, limits.work());
        RgnGroundMeshImportInput.inputBytes(out, limits.inputBytes());
        RgnGroundMeshImportInput.retainedBytes(out, limits.retainedBytes());
        RgnGroundMeshImportInput.maximumVertices(out, limits.maximumVertices());
        RgnGroundMeshImportInput.maximumPolygons(out, limits.maximumPolygons());
        RgnGroundMeshImportInput.maximumCorners(out, limits.maximumCorners());
        return out;
    }
    public static ImportReport report(Status status, MemorySegment out, long wireBytes) {
        return new ImportReport(status, detail(RgnGroundMeshImportReport.detail(out)),
                                issue(RgnGroundMeshImportReport.issue(out)),
                                RgnGroundMeshImportReport.hasElement(out) == 0
                                    ? OptionalLong.empty()
                                    : OptionalLong.of(RgnGroundMeshImportReport.element(out)),
                                RgnGroundMeshImportReport.work(out),
                                RgnGroundMeshImportReport.retainedBytes(out),
                                RgnGroundMeshImportReport.peakRetainedBytes(out),
                                RgnGroundMeshImportReport.controlBytes(out),
                                RgnGroundMeshImportReport.conversionBytes(out),
                                RgnGroundMeshImportReport.transportControlBytes(out), wireBytes);
    }
}
