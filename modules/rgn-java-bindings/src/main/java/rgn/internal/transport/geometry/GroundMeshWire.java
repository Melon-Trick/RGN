// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.geometry;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.OptionalLong;
import rgn.geometry.ground.GroundMesh.BuildReport;
import rgn.geometry.ground.GroundMesh.Corner;
import rgn.geometry.ground.GroundMesh.Detail;
import rgn.geometry.ground.GroundMesh.Info;
import rgn.geometry.ground.GroundMesh.Polygon;
import rgn.geometry.ground.GroundMesh.Settings;
import rgn.geometry.ground.GroundMesh.Statistics;
import rgn.internal.ffm.RgnGroundGeometryInput;
import rgn.internal.ffm.RgnGroundMeshBuildReport;
import rgn.internal.ffm.RgnGroundMeshInfo;
import rgn.internal.ffm.RgnGroundMeshSettings;
import rgn.internal.ffm.RgnGroundMeshStatistics;
import rgn.internal.ffm.RgnGroundPolygon;
import rgn.internal.ffm.RgnGroundCorner;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.support.Revision;
import rgn.support.Status;

/** Native mesh value codec. Shared by resource builds and historical context builds. */
public final class GroundMeshWire {
    private GroundMeshWire() {}
    public static Detail detail(int code) {
        if (code == RgnNative.rgnMeshUnavailable())
            return Detail.UNAVAILABLE;
        if (code == RgnNative.rgnMeshBuilt())
            return Detail.BUILT;
        if (code == RgnNative.rgnMeshEmpty())
            return Detail.EMPTY;
        if (code == RgnNative.rgnMeshInvalidInput())
            return Detail.INVALID_INPUT;
        if (code == RgnNative.rgnMeshInvalidSettings())
            return Detail.INVALID_SETTINGS;
        if (code == RgnNative.rgnMeshPrecisionLoss())
            return Detail.PRECISION_LOSS;
        if (code == RgnNative.rgnMeshNumericRange())
            return Detail.NUMERIC_RANGE;
        if (code == RgnNative.rgnMeshWorkLimit())
            return Detail.WORK_LIMIT;
        if (code == RgnNative.rgnMeshCellLimit())
            return Detail.CELL_LIMIT;
        if (code == RgnNative.rgnMeshTemporaryMemoryLimit())
            return Detail.TEMPORARY_MEMORY_LIMIT;
        if (code == RgnNative.rgnMeshRetainedMemoryLimit())
            return Detail.RETAINED_MEMORY_LIMIT;
        if (code == RgnNative.rgnMeshAllocationFailure())
            return Detail.ALLOCATION_FAILURE;
        if (code == RgnNative.rgnMeshResourceFailure())
            return Detail.RESOURCE_FAILURE;
        if (code == RgnNative.rgnMeshBackendFailure())
            return Detail.BACKEND_FAILURE;
        if (code == RgnNative.rgnMeshReentrant())
            return Detail.REENTRANT;
        throw new LinkageError("Unknown mesh detail: " + code);
    }
    private static Up up(int code) {
        if (code == RgnNative.rgnPositiveX())
            return Up.POSITIVE_X;
        if (code == RgnNative.rgnPositiveY())
            return Up.POSITIVE_Y;
        if (code == RgnNative.rgnPositiveZ())
            return Up.POSITIVE_Z;
        if (code == RgnNative.rgnNegativeX())
            return Up.NEGATIVE_X;
        if (code == RgnNative.rgnNegativeY())
            return Up.NEGATIVE_Y;
        if (code == RgnNative.rgnNegativeZ())
            return Up.NEGATIVE_Z;
        throw new LinkageError("Unknown mesh up axis: " + code);
    }
    public static Statistics statistics(MemorySegment s) {
        return new Statistics(
            RgnGroundMeshStatistics.work(s), RgnGroundMeshStatistics.peakTemporaryBytes(s),
            RgnGroundMeshStatistics.retainedBytes(s), RgnGroundMeshStatistics.peakRetainedBytes(s),
            RgnGroundMeshStatistics.controlBytes(s), RgnGroundMeshStatistics.cellsX(s),
            RgnGroundMeshStatistics.cellsZ(s), RgnGroundMeshStatistics.heightVoxels(s),
            RgnGroundMeshStatistics.radiusVoxels(s), RgnGroundMeshStatistics.climbVoxels(s),
            RgnGroundMeshStatistics.topologyReused(s) != 0);
    }
    private static Settings settings(MemorySegment s) {
        return new Settings(
            RgnGroundMeshSettings.cellSize(s), RgnGroundMeshSettings.cellHeight(s),
            RgnGroundMeshSettings.bodyHeight(s), RgnGroundMeshSettings.bodyRadius(s),
            RgnGroundMeshSettings.climb(s), RgnGroundMeshSettings.inputError(s),
            RgnGroundMeshSettings.slopeDegrees(s), RgnGroundMeshSettings.contourErrorCells(s),
            RgnGroundMeshSettings.edgeLengthCells(s), RgnGroundMeshSettings.minimumRegionCells(s),
            RgnGroundMeshSettings.mergeRegionCells(s), RgnGroundMeshSettings.verticesPerPolygon(s));
    }
    public static MemorySegment settings(SegmentAllocator wire, Settings value) {
        var out = RgnGroundMeshSettings.allocate(wire);
        RgnGroundMeshSettings.cellSize(out, value.cellSize());
        RgnGroundMeshSettings.cellHeight(out, value.cellHeight());
        RgnGroundMeshSettings.bodyHeight(out, value.bodyHeight());
        RgnGroundMeshSettings.bodyRadius(out, value.bodyRadius());
        RgnGroundMeshSettings.climb(out, value.climb());
        RgnGroundMeshSettings.inputError(out, value.inputError());
        RgnGroundMeshSettings.slopeDegrees(out, value.slopeDegrees());
        RgnGroundMeshSettings.contourErrorCells(out, value.contourErrorCells());
        RgnGroundMeshSettings.edgeLengthCells(out, value.edgeLengthCells());
        RgnGroundMeshSettings.minimumRegionCells(out, value.minimumRegionCells());
        RgnGroundMeshSettings.mergeRegionCells(out, value.mergeRegionCells());
        RgnGroundMeshSettings.verticesPerPolygon(out, value.verticesPerPolygon());
        return out;
    }
    public static Info info(MemorySegment out) {
        return new Info(GeometryWire.revision(RgnGroundMeshInfo.revision(out)),
                        GeometryWire.point(RgnGroundMeshInfo.origin(out)),
                        up(RgnGroundMeshInfo.up(out)), settings(RgnGroundMeshInfo.settings(out)),
                        statistics(RgnGroundMeshInfo.statistics(out)),
                        RgnGroundMeshInfo.vertices(out), RgnGroundMeshInfo.polygons(out),
                        RgnGroundMeshInfo.corners(out));
    }
    public static BuildReport report(Status status, MemorySegment out, long bytes) {
        return new BuildReport(status, detail(RgnGroundMeshBuildReport.detail(out)),
                               RgnGroundMeshBuildReport.work(out),
                               statistics(RgnGroundMeshBuildReport.statistics(out)),
                               RgnGroundMeshBuildReport.conversionBytes(out),
                               RgnGroundMeshBuildReport.transportControlBytes(out), bytes);
    }
    public static Polygon polygon(MemorySegment out) {
        return new Polygon(RgnGroundPolygon.firstCorner(out), RgnGroundPolygon.cornerCount(out),
                           GeometryWire.point(RgnGroundPolygon.center(out)));
    }
    public static Corner corner(MemorySegment out) {
        return new Corner(
            Integer.toUnsignedLong(RgnGroundCorner.vertex(out)),
            RgnGroundCorner.hasNeighbor(out) == 0
                ? OptionalLong.empty()
                : OptionalLong.of(Integer.toUnsignedLong(RgnGroundCorner.neighbor(out))));
    }
    public static MemorySegment geometry(SegmentAllocator wire, Revision revision, Mesh mesh,
                                         long temporaryBytes, long retainedBytes, long cells) {
        var out = RgnGroundGeometryInput.allocate(wire);
        GeometryWire.write(RgnGroundGeometryInput.revision(out), revision);
        GeometryWire.write(RgnGroundGeometryInput.origin(out), mesh.origin());
        GeometryWire.write(RgnGroundGeometryInput.localBounds(out), mesh.localBounds());
        RgnGroundGeometryInput.up(out, GroundWire.up(mesh.up()));
        RgnGroundGeometryInput.cellSize(out, mesh.cellSize());
        RgnGroundGeometryInput.cellHeight(out, mesh.cellHeight());
        RgnGroundGeometryInput.bodyHeight(out, mesh.bodyHeight());
        RgnGroundGeometryInput.bodyRadius(out, mesh.bodyRadius());
        RgnGroundGeometryInput.climb(out, mesh.climb());
        RgnGroundGeometryInput.inputError(out, mesh.inputError());
        RgnGroundGeometryInput.slopeDegrees(out, mesh.slopeDegrees());
        RgnGroundGeometryInput.contourErrorCells(out, mesh.contourErrorCells());
        RgnGroundGeometryInput.edgeLengthCells(out, mesh.edgeLengthCells());
        RgnGroundGeometryInput.minimumRegionCells(out, mesh.minimumRegionCells());
        RgnGroundGeometryInput.mergeRegionCells(out, mesh.mergeRegionCells());
        RgnGroundGeometryInput.verticesPerPolygon(out, mesh.verticesPerPolygon());
        RgnGroundGeometryInput.temporaryBytes(out, temporaryBytes);
        RgnGroundGeometryInput.retainedBytes(out, retainedBytes);
        RgnGroundGeometryInput.cells(out, cells);
        return out;
    }
    /** T triangles: O(T) time/temporary wire, bounded before allocation. No input retained.
     * Caller getters, Java objects and native conversion/backend costs are separate. */
    public static MemorySegment triangles(SegmentAllocator wire, Mesh mesh) {
        int count = mesh.triangles().size();
        var out = RgnTriangle.allocateArray(count, wire);
        int index = 0;
        for (var triangle : mesh.triangles())
            GeometryWire.write(RgnTriangle.asSlice(out, index++), triangle);
        if (index != count)
            throw new IllegalArgumentException("Triangle input changed during encoding");
        return out;
    }
}
