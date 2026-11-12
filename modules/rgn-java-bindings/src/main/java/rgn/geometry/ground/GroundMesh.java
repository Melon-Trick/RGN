// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry.ground;

import java.util.List;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.Objects;
import rgn.geometry.Vec3;
import rgn.internal.runtime.geometry.NativeGroundMesh;
import rgn.internal.transport.geometry.GeometryOperations;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundRequest.Up;
import rgn.support.Revision;
import rgn.support.Status;

/** Immutable native mesh. Reads are local doubles; topology is not a physical certificate.
 * Close on the owner thread. Contexts retain the native value independently of this handle. */
public interface GroundMesh extends AutoCloseable {
    enum Detail {
        UNAVAILABLE,
        BUILT,
        EMPTY,
        INVALID_INPUT,
        INVALID_SETTINGS,
        PRECISION_LOSS,
        NUMERIC_RANGE,
        WORK_LIMIT,
        CELL_LIMIT,
        TEMPORARY_MEMORY_LIMIT,
        RETAINED_MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        RESOURCE_FAILURE,
        BACKEND_FAILURE,
        REENTRANT
    }
    record Limits(long work, long inputBytes, long temporaryBytes, long retainedBytes, long cells,
                  long maximumWireBytes) {
        public Limits {
            if (work < 0 || inputBytes < 0 || temporaryBytes < 0 || retainedBytes < 0 ||
                cells < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative mesh limit");
        }
    }
    record Statistics(long work, long peakTemporaryBytes, long retainedBytes,
                      long peakRetainedBytes, long controlBytes, int cellsX, int cellsZ,
                      int heightVoxels, int radiusVoxels, int climbVoxels, boolean topologyReused) {
    }
    record Settings(double cellSize, double cellHeight, double bodyHeight, double bodyRadius,
                    double climb, double inputError, float slopeDegrees, float contourErrorCells,
                    int edgeLengthCells, int minimumRegionCells, int mergeRegionCells,
                    int verticesPerPolygon) {
        public boolean valid() { return GeometryOperations.valid(this); }
    }
    record Info(Revision revision, Vec3 origin, Up up, Settings settings, Statistics statistics,
                long vertices, long polygons, long corners) {}
    record BuildReport(Status status, Detail detail, long work, Statistics statistics,
                       long conversionBytes, long transportControlBytes, long wireBytes) {}
    record Build(BuildReport report, Optional<GroundMesh> mesh) {}
    /** Capacity bounds the page, not the whole topology. VM object overhead is outside wire. */
    record PageLimits(int capacity, long work, long maximumWireBytes) {
        public PageLimits {
            if (capacity < 0 || work < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative mesh page limit");
        }
    }
    record Page<T>(Status status, List<T> values, long wireBytes) {
        public Page { values = List.copyOf(values); }
    }
    record Polygon(long firstCorner, long cornerCount, Vec3 center) {}
    record Corner(long vertex, OptionalLong neighbor) {}
    enum ImportDetail {
        UNAVAILABLE,
        IMPORTED,
        EMPTY,
        INVALID_INPUT,
        INVALID_SETTINGS,
        PRECISION_LOSS,
        NUMERIC_RANGE,
        WORK_LIMIT,
        VERTEX_LIMIT,
        POLYGON_LIMIT,
        CORNER_LIMIT,
        RETAINED_MEMORY_LIMIT,
        ALLOCATION_FAILURE,
        RESOURCE_FAILURE
    }
    enum ImportIssue { NONE, REVISION, FRAME, SETTINGS, VERTEX, POLYGON, CORNER, EDGE }
    /** Borrowed stable through import only. Data stay in the declared LOCAL double frame. */
    record Topology(Revision revision, Vec3 origin, Up up, Settings settings, List<Vec3> vertices,
                    List<Polygon> polygons, List<Corner> corners) {
        public Topology {
            Objects.requireNonNull(revision);
            Objects.requireNonNull(origin);
            Objects.requireNonNull(up);
            Objects.requireNonNull(settings);
            Objects.requireNonNull(vertices);
            Objects.requireNonNull(polygons);
            Objects.requireNonNull(corners);
        }
    }
    record ImportLimits(long work, long inputBytes, long retainedBytes, long maximumVertices,
                        long maximumPolygons, long maximumCorners, long maximumWireBytes) {
        public ImportLimits {
            if (work < 0 || inputBytes < 0 || retainedBytes < 0 || maximumVertices < 0 ||
                maximumPolygons < 0 || maximumCorners < 0 || maximumWireBytes < 0)
                throw new IllegalArgumentException("Negative import limit");
        }
    }
    record ImportReport(Status status, ImportDetail detail, ImportIssue issue, OptionalLong element,
                        long work, long retainedBytes, long peakRetainedBytes, long controlBytes,
                        long conversionBytes, long transportControlBytes, long wireBytes) {}
    record Import(ImportReport report, Optional<GroundMesh> mesh) {}
    /** Structural validation and one owned native snapshot. No rasterization, renumbering,
     * convexity/manifold or physical-clearance certificate. No host table retained. */
    static Import importTopology(Topology topology, ImportLimits limits) {
        return NativeGroundMesh.importTopology(topology, limits);
    }
    /** Inputs stay stable for the synchronous build; they are not retained. */
    static Build build(Revision revision, Mesh input, Limits limits) {
        return NativeGroundMesh.build(revision, input, limits);
    }
    /** Opt in to retaining a native reuse witness within the same limits. A tight grant may
     * still produce an ordinary mesh; a later reuse result reports whether sharing occurred. */
    static Build buildReusable(Revision revision, Mesh input, Limits limits) {
        return NativeGroundMesh.buildReusable(revision, input, limits);
    }
    /** The resident is a hint checked by the native builder, never an identity mapping promise. */
    static Build buildReusing(Revision revision, Mesh input, GroundMesh resident, Limits limits) {
        return NativeGroundMesh.buildReusing(revision, input, resident, limits);
    }
    Info inspect(long maximumWireBytes);
    Page<Vec3> vertices(long first, PageLimits limits);
    Page<Polygon> polygons(long first, PageLimits limits);
    Page<Corner> corners(long first, PageLimits limits);
    void close();
}
