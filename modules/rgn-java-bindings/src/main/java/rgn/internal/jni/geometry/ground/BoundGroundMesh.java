// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry.ground;

import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalLong;
import java.util.function.ToLongFunction;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.ground.GroundMesh;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.ground.GroundRequest.Mesh;
import rgn.support.Revision;
import rgn.support.Status;

/** Public Ground contract over the sole JNI owner; no C25 handle or geometry copy.
 * Legacy wire caps count logical native argument/result footprints, not JVM bytes. */
public final class BoundGroundMesh extends NativeOwner.View implements GroundMesh {
    private final NativeGroundMesh peer;
    private BoundGroundMesh(NativeGroundMesh peer) {
        super(peer);
        this.peer = peer;
    }
    /** Actual typed owner for connected consumers; the inherited checks own its lifetime. */
    public NativeGroundMesh nativeValue() {
        checkBoundOwner();
        if (NativeRawQuery.ownerCallActive())
            throw new GeometryException(Status.REENTRANT);
        return peer;
    }
    private void checkBoundOwner() {
        try {
            enter();
            leave();
        } catch (WrongThreadException wrongThread) {
            throw new GeometryException(Status.WRONG_THREAD, wrongThread);
        }
    }
    private static long total(long base, long count, long item) {
        return Math.addExact(base, Math.multiplyExact(count, item));
    }
    private static boolean reentrant() { return NativeRawQuery.ownerCallActive(); }
    private static Statistics emptyStatistics() {
        return new Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, false);
    }
    private static Build refused(Status status) {
        return new Build(new BuildReport(status, Detail.UNAVAILABLE, 0, emptyStatistics(), 0, 0, 0),
                         Optional.empty());
    }
    private static Import refusedImport(Status status) {
        return new Import(new ImportReport(status, ImportDetail.UNAVAILABLE, ImportIssue.NONE,
                                           OptionalLong.empty(), 0, 0, 0, 0, 0, 0, 0),
                          Optional.empty());
    }
    public static Build build(Revision revision, Mesh input, Limits limits) {
        return build(revision, input, limits, false, Optional.empty());
    }
    public static Build buildReusable(Revision revision, Mesh input, Limits limits) {
        return build(revision, input, limits, true, Optional.empty());
    }
    public static Build buildReusing(Revision revision, Mesh input, GroundMesh resident,
                                     Limits limits) {
        Objects.requireNonNull(resident);
        if (!(resident instanceof BoundGroundMesh bound))
            throw new IllegalArgumentException("JNI Ground owner required");
        bound.checkBoundOwner();
        if (reentrant())
            return refused(Status.REENTRANT);
        return build(revision, input, limits, true, Optional.of(bound.nativeValue()));
    }
    private static Build build(Revision revision, Mesh input, Limits limits, boolean reusable,
                               Optional<NativeGroundMesh> resident) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        if (reentrant())
            return refused(Status.REENTRANT);
        var controls = NativeGroundMesh.controls();
        long footprint;
        try {
            footprint =
                total(controls.buildBytes(), input.triangles().size(), controls.triangleBytes());
        } catch (ArithmeticException overflow) {
            return refused(Status.MEMORY_LIMIT);
        }
        if (footprint > limits.maximumWireBytes())
            return refused(Status.MEMORY_LIMIT);
        var result = NativeGroundMesh.build(
            revision, input,
            new NativeGroundMesh.Limits(limits.work(), limits.inputBytes(), limits.temporaryBytes(),
                                        limits.retainedBytes(), limits.cells(),
                                        input.triangles().size(), controls.peerBytes()),
            reusable, resident);
        boolean published = false;
        try {
            var facts = result.report();
            var raster = facts.raster();
            var report = new BuildReport(
                facts.status(),
                raster.map(NativeGroundMesh.Raster::detail).orElse(Detail.UNAVAILABLE),
                facts.work(),
                raster.map(NativeGroundMesh.Raster::statistics)
                    .orElseGet(BoundGroundMesh::emptyStatistics),
                facts.conversionPeakBytes(), facts.handleBytes(), footprint);
            var value = new Build(
                report, result.mesh().map(owner -> (GroundMesh) new BoundGroundMesh(owner)));
            published = true;
            return value;
        } finally {
            if (!published)
                result.mesh().ifPresent(NativeGroundMesh::close);
        }
    }
    public static Import importTopology(Topology input, ImportLimits limits) {
        Objects.requireNonNull(input);
        Objects.requireNonNull(limits);
        if (reentrant())
            return refusedImport(Status.REENTRANT);
        var controls = NativeGroundMesh.controls();
        long footprint;
        try {
            footprint =
                total(controls.importBytes(), input.vertices().size(), controls.vertexBytes());
            footprint = total(footprint, input.polygons().size(), controls.polygonBytes());
            footprint = total(footprint, input.corners().size(), controls.cornerBytes());
        } catch (ArithmeticException overflow) {
            return refusedImport(Status.MEMORY_LIMIT);
        }
        if (footprint > limits.maximumWireBytes())
            return refusedImport(Status.MEMORY_LIMIT);
        var result = NativeGroundMesh.importTopology(
            input, new NativeGroundMesh.ImportLimits(
                       limits.work(), limits.inputBytes(), limits.retainedBytes(),
                       limits.maximumVertices(), limits.maximumPolygons(), limits.maximumCorners(),
                       controls.peerBytes()));
        boolean published = false;
        try {
            var facts = result.report();
            var imported = facts.imported();
            var stats = imported.map(NativeGroundMesh.Imported::statistics);
            var report = new ImportReport(
                facts.status(),
                imported.map(NativeGroundMesh.Imported::detail).orElse(ImportDetail.UNAVAILABLE),
                imported.map(NativeGroundMesh.Imported::issue).orElse(ImportIssue.NONE),
                imported.map(NativeGroundMesh.Imported::element).orElse(OptionalLong.empty()),
                facts.work(),
                stats.map(NativeGroundMesh.ImportStatistics::retainedBytes).orElse(0L),
                stats.map(NativeGroundMesh.ImportStatistics::peakRetainedBytes).orElse(0L),
                stats.map(NativeGroundMesh.ImportStatistics::controlBytes).orElse(0L),
                facts.conversionPeakBytes(), facts.handleBytes(), footprint);
            var value = new Import(
                report, result.mesh().map(owner -> (GroundMesh) new BoundGroundMesh(owner)));
            published = true;
            return value;
        } finally {
            if (!published)
                result.mesh().ifPresent(NativeGroundMesh::close);
        }
    }
    @Override
    public Info inspect(long maximumWireBytes) {
        var value = nativeValue();
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative inspection quota");
        if (NativeGroundMesh.controls().infoBytes() > maximumWireBytes)
            throw new GeometryException(Status.MEMORY_LIMIT);
        var facts = value.inspect();
        var geometry = facts.geometry();
        var stats =
            facts.raster()
                .map(NativeGroundMesh.Raster::statistics)
                .orElseGet(()
                               -> facts.imported()
                                      .map(v
                                           -> new Statistics(v.statistics().work(), 0,
                                                             v.statistics().retainedBytes(),
                                                             v.statistics().peakRetainedBytes(),
                                                             v.statistics().controlBytes(), 0, 0, 0,
                                                             0, 0, false))
                                      .orElseGet(BoundGroundMesh::emptyStatistics));
        return new Info(geometry.revision(), geometry.frame().origin(), geometry.frame().up(),
                        geometry.settings(), stats, geometry.vertices(), geometry.polygons(),
                        geometry.corners());
    }
    @FunctionalInterface
    private interface ReadPage<T> {
        NativeGroundMesh.Page<T> read(NativeGroundMesh owner, long first,
                                      NativeGroundMesh.PageLimits limits);
    }
    private <T> Page<T> page(long first, PageLimits limits,
                             ToLongFunction<GroundControls> itemBytes, ReadPage<T> read) {
        Objects.requireNonNull(limits);
        checkBoundOwner();
        if (reentrant())
            return new Page<>(Status.REENTRANT, List.of(), 0);
        var owner = peer;
        if (first < 0)
            throw new IllegalArgumentException("Negative page offset");
        long footprint;
        try {
            var controls = NativeGroundMesh.controls();
            footprint =
                total(controls.pageBytes(), limits.capacity(), itemBytes.applyAsLong(controls));
        } catch (ArithmeticException overflow) {
            return new Page<>(Status.MEMORY_LIMIT, List.of(), 0);
        }
        if (footprint > limits.maximumWireBytes())
            return new Page<>(Status.MEMORY_LIMIT, List.of(), 0);
        // C requested items: O(1) footprint preflight, then O(K) native conversion,
        // K <= C. No element conversion on cap refusal. The native reader owns
        // work/range validation; VM/allocator overhead is outside this logical cap.
        var value = read.read(owner, first,
                              new NativeGroundMesh.PageLimits(limits.capacity(), limits.work()));
        return new Page<>(value.status(), value.values(), footprint);
    }
    @Override
    public Page<Vec3> vertices(long first, PageLimits limits) {
        return page(first, limits, GroundControls::vertexBytes, NativeGroundMesh::vertices);
    }
    @Override
    public Page<Polygon> polygons(long first, PageLimits limits) {
        return page(first, limits, GroundControls::polygonBytes, NativeGroundMesh::polygons);
    }
    @Override
    public Page<Corner> corners(long first, PageLimits limits) {
        return page(first, limits, GroundControls::cornerBytes, NativeGroundMesh::corners);
    }
    @Override
    public void close() {
        try {
            peer.close();
        } catch (WrongThreadException wrongThread) {
            throw new GeometryException(Status.WRONG_THREAD, wrongThread);
        } catch (IllegalStateException refusal) {
            if (reentrant())
                throw new GeometryException(Status.REENTRANT, refusal);
            throw refusal;
        }
    }
}
