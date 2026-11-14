// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry.ground;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh.Corner;
import rgn.geometry.ground.GroundMesh.Detail;
import rgn.geometry.ground.GroundMesh.ImportDetail;
import rgn.geometry.ground.GroundMesh.ImportIssue;
import rgn.geometry.ground.GroundMesh.Polygon;
import rgn.geometry.ground.GroundMesh.Statistics;
import rgn.geometry.ground.GroundMesh.Topology;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.navigation.ground.GroundSampling;
import rgn.support.Revision;
import rgn.support.Status;

/** Real shared C++ GroundMesh; no public-factory cutover or physical certificate.
 * Import and rasterization are explicit native operations. Fixed results have no wire.
 * JVM/shared_ptr/allocator metadata are outside native requested-byte counters. */
public final class NativeGroundMesh extends NativeOwner {
    public record Limits(long work, long inputBytes, long temporaryBytes, long retainedBytes,
                         long cells, long maximumTriangles, long maximumHandleBytes) {
        public Limits {
            nonnegative(work, inputBytes, temporaryBytes, retainedBytes, cells, maximumTriangles,
                        maximumHandleBytes);
        }
    }
    public record ImportLimits(long work, long inputBytes, long retainedBytes, long maximumVertices,
                               long maximumPolygons, long maximumCorners, long maximumHandleBytes) {
        public ImportLimits {
            nonnegative(work, inputBytes, retainedBytes, maximumVertices, maximumPolygons,
                        maximumCorners, maximumHandleBytes);
        }
    }
    public record Raster(Detail detail, Statistics statistics) {}
    public record
        ImportStatistics(long work, long retainedBytes, long peakRetainedBytes, long controlBytes) {
    }
    public record Imported(ImportDetail detail, ImportIssue issue, OptionalLong element,
                           ImportStatistics statistics) {}
    /** Phase metadata is absent when that native phase did not run. share inherits source facts. */
    public record Report(Status status, long work, long conversionPeakBytes, long handleBytes,
                         Optional<Raster> raster, Optional<Imported> imported) {}
    public record Build(Report report, Optional<NativeGroundMesh> mesh) {}
    public record
        Info(GroundSampling.Mesh geometry, Optional<Raster> raster, Optional<Imported> imported) {}
    public record PageLimits(int capacity, long work) {
        public PageLimits { nonnegative(capacity, work); }
    }
    public record Page<T>(Status status, List<T> values, long work) {
        public Page { values = List.copyOf(values); }
    }
    public static GroundControls controls() { return controlsValue(); }
    private NativeGroundMesh(long handle) { super(handle); }
    public static Build build(Revision revision, Mesh input, Limits limits,
                              boolean retainReuseWitness, Optional<NativeGroundMesh> resident) {
        Objects.requireNonNull(resident);
        if (!retainReuseWitness && resident.isPresent())
            throw new IllegalArgumentException("A resident requires explicit topology reuse");
        return buildValue(Objects.requireNonNull(revision), Objects.requireNonNull(input),
                          Objects.requireNonNull(limits), retainReuseWitness, resident);
    }
    public static Build importTopology(Topology input, ImportLimits limits) {
        return importValue(Objects.requireNonNull(input), Objects.requireNonNull(limits));
    }
    public Build share(long maximumHandleBytes) {
        nonnegative(maximumHandleBytes);
        long handle = enter();
        try {
            return shareValue(handle, maximumHandleBytes);
        } finally {
            leave();
        }
    }
    public Info inspect() {
        long handle = enter();
        try {
            return inspectValue(handle);
        } finally {
            leave();
        }
    }
    public Page<Vec3> vertices(long first, PageLimits limits) {
        nonnegative(first);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return verticesValue(handle, first, limits);
        } finally {
            leave();
        }
    }
    public Page<Polygon> polygons(long first, PageLimits limits) {
        nonnegative(first);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return polygonsValue(handle, first, limits);
        } finally {
            leave();
        }
    }
    public Page<Corner> corners(long first, PageLimits limits) {
        nonnegative(first);
        Objects.requireNonNull(limits);
        long handle = enter();
        try {
            return cornersValue(handle, first, limits);
        } finally {
            leave();
        }
    }
    @Override
    protected void destroy(long handle) {
        destroyValue(handle);
    }
    private static void nonnegative(long... values) {
        for (long value : values)
            if (value < 0)
                throw new IllegalArgumentException("Negative mesh limit/index");
    }
    private static native GroundControls controlsValue();
    private static native Build buildValue(Revision revision, Mesh input, Limits limits,
                                           boolean retainReuseWitness,
                                           Optional<NativeGroundMesh> resident);
    private static native Build importValue(Topology input, ImportLimits limits);
    private static native Build shareValue(long handle, long maximumHandleBytes);
    private static native Info inspectValue(long handle);
    private static native Page<Vec3> verticesValue(long handle, long first, PageLimits limits);
    private static native Page<Polygon> polygonsValue(long handle, long first, PageLimits limits);
    private static native Page<Corner> cornersValue(long handle, long first, PageLimits limits);
    private static native void destroyValue(long handle);
}
