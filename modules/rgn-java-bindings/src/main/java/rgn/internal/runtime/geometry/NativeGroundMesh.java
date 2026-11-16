// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.geometry;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.Function;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.internal.ffm.RgnGroundMeshBuildInput;
import rgn.internal.ffm.RgnGroundMeshBuildReport;
import rgn.internal.ffm.RgnGroundMeshInfo;
import rgn.internal.ffm.RgnGroundMeshImportReport;
import rgn.internal.ffm.RgnGroundPolygon;
import rgn.internal.ffm.RgnGroundCorner;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.ffm.RgnNative;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.PayloadAllocator;
import rgn.internal.transport.geometry.GroundMeshWire;
import rgn.internal.transport.geometry.GroundImportWire;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Confined handle only; the native context retains the geometry after this facade closes. */
public final class NativeGroundMesh implements GroundMesh {
    private final GeometryHandle resource;
    private NativeGroundMesh(MemorySegment value) {
        resource = new GeometryHandle(value, RgnNative::rgnGroundMeshDestroy);
    }
    public static GeometryHandle.Borrow borrow(GroundMesh mesh) {
        if (!(Objects.requireNonNull(mesh) instanceof NativeGroundMesh value))
            throw new IllegalArgumentException("RGN-created GroundMesh required");
        return value.resource.borrow();
    }
    public static Build buildReusing(Revision revision, Mesh input, GroundMesh resident,
                                     Limits limits) {
        return create(revision, input, limits, Objects.requireNonNull(resident), true);
    }
    private static Import refusedImport(Status status, long bytes) {
        return new Import(new ImportReport(status, ImportDetail.UNAVAILABLE, ImportIssue.NONE,
                                           OptionalLong.empty(), 0, 0, 0, 0, 0, 0, bytes),
                          Optional.empty());
    }
    public static Import importTopology(Topology input, ImportLimits limits) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        try (var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            var handle = MemorySegment.NULL;
            boolean transferred = false;
            try {
                var output = wire.allocate(ADDRESS);
                var report = RgnGroundMeshImportReport.allocate(wire);
                var encoded = GroundImportWire.input(wire, input, limits);
                int code;
                try {
                    code = RgnNative.rgnGroundMeshImport(encoded, output, report);
                } finally {
                    handle = output.get(ADDRESS, 0);
                }
                var status = NativeStatus.decode(code);
                if (status == Status.REENTRANT)
                    return refusedImport(status, wire.used());
                if (RgnGroundMeshImportReport.status(report) != code)
                    throw new LinkageError("Import report/status mismatch");
                var value = GroundImportWire.report(status, report, wire.used());
                if (status != Status.READY)
                    return new Import(value, Optional.empty());
                if (handle.address() == 0)
                    throw new LinkageError("No imported native mesh");
                var result = new Import(value, Optional.of(new NativeGroundMesh(handle)));
                transferred = true;
                return result;
            } catch (PlanningException failed) {
                return refusedImport(failed.report().status(), wire.used());
            } finally {
                if (!transferred && handle.address() != 0)
                    RgnNative.rgnGroundMeshDestroy(handle);
            }
        }
    }
    public static Build build(Revision revision, Mesh input, Limits limits) {
        return create(revision, input, limits, null, false);
    }
    public static Build buildReusable(Revision revision, Mesh input, Limits limits) {
        return create(revision, input, limits, null, true);
    }
    private static Build refused(Status status, long bytes) {
        return new Build(new BuildReport(status, Detail.UNAVAILABLE, 0,
                                         new Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, false), 0, 0,
                                         bytes),
                         Optional.empty());
    }
    private static Build create(Revision revision, Mesh input, Limits limits, GroundMesh resident,
                                boolean reuse) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        try (var previous = resident == null ? null : borrow(resident);
             var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            var handle = MemorySegment.NULL;
            boolean transferred = false;
            try {
                var output = wire.allocate(ADDRESS);
                var report = RgnGroundMeshBuildReport.allocate(wire);
                var encoded = RgnGroundMeshBuildInput.allocate(wire);
                RgnGroundMeshBuildInput.geometry(
                    encoded, GroundMeshWire.geometry(wire, revision, input, limits.temporaryBytes(),
                                                     limits.retainedBytes(), limits.cells()));
                var triangles = GroundMeshWire.triangles(wire, input);
                RgnGroundMeshBuildInput.triangles(encoded, triangles);
                RgnGroundMeshBuildInput.triangleCount(encoded,
                                                      triangles.byteSize() / RgnTriangle.sizeof());
                RgnGroundMeshBuildInput.work(encoded, limits.work());
                RgnGroundMeshBuildInput.inputBytes(encoded, limits.inputBytes());
                RgnGroundMeshBuildInput.topologyReuse(encoded, reuse ? 1 : 0);
                if (previous != null) {
                    RgnGroundMeshBuildInput.resident(encoded, previous.handle());
                }
                int code;
                try {
                    code = RgnNative.rgnGroundMeshBuild(encoded, output, report);
                } finally {
                    handle = output.get(ADDRESS, 0);
                }
                var status = NativeStatus.decode(code);
                if (status == Status.REENTRANT)
                    return refused(status, wire.used());
                if (RgnGroundMeshBuildReport.status(report) != code)
                    throw new LinkageError("Mesh build report/status mismatch");
                var value = GroundMeshWire.report(status, report, wire.used());
                if (status != Status.READY)
                    return new Build(value, Optional.empty());
                if (handle.address() == 0)
                    throw new LinkageError("No native mesh");
                var result = new Build(value, Optional.of(new NativeGroundMesh(handle)));
                transferred = true;
                return result;
            } catch (PlanningException failure) {
                return refused(failure.report().status(), wire.used());
            } finally {
                if (!transferred && handle.address() != 0)
                    RgnNative.rgnGroundMeshDestroy(handle);
            }
        }
    }
    @Override
    public Info inspect(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative wire limit");
        try (var access = borrow(this); var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, maximumWireBytes);
            try {
                var out = RgnGroundMeshInfo.allocate(wire);
                var status =
                    NativeStatus.decode(RgnNative.rgnGroundMeshInspect(access.handle(), out));
                if (status != Status.READY)
                    throw new GeometryException(status);
                return GroundMeshWire.info(out);
            } catch (PlanningException failure) {
                throw new GeometryException(failure.report().status());
            }
        }
    }
    @FunctionalInterface
    private interface ReadPage {
        int read(MemorySegment handle, long first, MemorySegment output, long capacity, long work,
                 MemorySegment count);
    }
    private <T> Page<T> page(long first, PageLimits limits, long stride, long alignment,
                             ReadPage read, Function<MemorySegment, T> decode) {
        Objects.requireNonNull(limits);
        if (first < 0)
            throw new IllegalArgumentException("Negative mesh offset");
        try (var access = borrow(this); var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            try {
                var count = wire.allocate(JAVA_LONG);
                // N requested elements: O(N) bounded wire and at most N Java records.
                // Allocator/VM overhead, caller retention and backend storage are separate.
                var out = wire.allocate((long)limits.capacity() * stride, alignment);
                var status = NativeStatus.decode(read.read(
                    access.handle(), first, out, limits.capacity(), limits.work(), count));
                if (status != Status.READY)
                    return new Page<>(status, List.of(), wire.used());
                long written = count.get(JAVA_LONG, 0);
                if (written < 0 || written > limits.capacity())
                    throw new LinkageError("Invalid mesh page count");
                var values = new ArrayList<T>((int)written);
                for (long i = 0; i < written; ++i)
                    values.add(decode.apply(out.asSlice(i * stride, stride)));
                return new Page<>(status, values, wire.used());
            } catch (PlanningException failure) {
                return new Page<>(failure.report().status(), List.of(), wire.used());
            }
        }
    }
    @Override
    public Page<Vec3> vertices(long first, PageLimits limits) {
        return page(first, limits, RgnVec3.sizeof(), RgnVec3.layout().byteAlignment(),
                    RgnNative::rgnGroundMeshVertices, GeometryWire::point);
    }
    @Override
    public Page<Polygon> polygons(long first, PageLimits limits) {
        return page(first, limits, RgnGroundPolygon.sizeof(),
                    RgnGroundPolygon.layout().byteAlignment(), RgnNative::rgnGroundMeshPolygons,
                    GroundMeshWire::polygon);
    }
    @Override
    public Page<Corner> corners(long first, PageLimits limits) {
        return page(first, limits, RgnGroundCorner.sizeof(),
                    RgnGroundCorner.layout().byteAlignment(), RgnNative::rgnGroundMeshCorners,
                    GroundMeshWire::corner);
    }
    @Override
    public void close() {
        resource.close();
    }
}
