// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.geometry.volume;

import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry;
import rgn.geometry.volume.VolumeProvider;
import rgn.internal.jni.navigation.search.NativeRawQuery;
import rgn.internal.jni.support.NativeOwner;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.Revision;
import rgn.support.Status;

/** Public Volume contract over the actual JNI owner. No SVO or host partition copy. */
public final class BoundVolume extends NativeOwner.View implements VolumeGeometry {
    private final NativeVolume peer;
    private final boolean external;
    // F fixed fields: one immutable O(F) JVM value per facade, shared with the
    // provider adapter. Q calls keep O(Q) constant-time preflights but avoid Q
    // JNI control-record constructions. O(1) extra per call, excluding native
    // queries, results, host/VM allocations. Assumes the canonical library is
    // immutable for this class loader; these are sizes, not world observations.
    private final VolumeControls controls;
    private boolean retired;
    private BoundVolume(NativeVolume peer, boolean external, VolumeControls controls) {
        super(peer);
        this.peer = peer;
        this.external = external;
        this.controls = controls;
    }
    private static boolean reentrant() { return NativeRawQuery.ownerCallActive(); }
    private void checkBoundOwner() {
        try {
            enter();
            leave();
        } catch (WrongThreadException failure) {
            throw new GeometryException(Status.WRONG_THREAD, failure);
        } catch (IllegalStateException failure) {
            if (!retired && reentrant())
                throw new GeometryException(Status.REENTRANT, failure);
            throw failure;
        }
    }
    public NativeVolume nativeValue() {
        checkBoundOwner();
        if (reentrant())
            throw new GeometryException(Status.REENTRANT);
        return peer;
    }
    private static Statistics emptyStatistics() {
        return new Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    }
    private static Build refused(Status status, long required) {
        return new Build(new BuildReport(status, Detail.UNAVAILABLE, 0, emptyStatistics(), 0, 0,
                                         required, Optional.empty()),
                         Optional.empty());
    }
    private static Build publish(NativeVolume.Build built, long footprint, long required,
                                 boolean external, VolumeControls controls) {
        boolean published = false;
        try {
            var facts = built.report();
            var report =
                new BuildReport(facts.status(), facts.detail(), facts.work(), facts.statistics(),
                                built.volume().isPresent() ? facts.handleBytes() : 0, footprint,
                                required, facts.failure());
            var result = new Build(
                report,
                built.volume().map(v -> (VolumeGeometry) new BoundVolume(v, external, controls)));
            published = true;
            return result;
        } finally {
            if (!published)
                built.volume().ifPresent(NativeVolume::close);
        }
    }
    public static Build build(Revision revision, Domain domain, Classifier classifier,
                              Limits limits) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(domain);
        Objects.requireNonNull(classifier);
        Objects.requireNonNull(limits);
        if (reentrant())
            return refused(Status.REENTRANT, 0);
        var controls = NativeVolume.controls();
        if (limits.maximumWireBytes() < controls.buildBytes())
            return refused(Status.MEMORY_LIMIT, 0);
        return publish(
            NativeVolume.build(revision, domain, classifier,
                               new NativeVolume.Limits(limits.work(), limits.temporaryBytes(),
                                                       limits.retainedBytes(), limits.cells(),
                                                       controls.peerBytes())),
            controls.buildBytes(), 0, false, controls);
    }
    public static Build attach(Info metadata, VolumeProvider provider, ProviderLimits limits) {
        Objects.requireNonNull(metadata);
        Objects.requireNonNull(provider);
        Objects.requireNonNull(limits);
        if (reentrant())
            return refused(Status.REENTRANT, 0);
        var controls = NativeVolume.controls();
        long required = Math.addExact(controls.peerBytes(), controls.externalBytes());
        if (limits.maximumControlBytes() < required ||
            limits.maximumWireBytes() < controls.attachBytes())
            return refused(Status.MEMORY_LIMIT, required);
        var bounded = new BoundProvider(provider, controls, limits.maximumCallbackBytes());
        return publish(NativeVolume.attach(metadata, bounded,
                                           new NativeVolume.ExternalLimits(
                                               controls.externalBytes(),
                                               limits.maximumScratchBytes(), controls.peerBytes())),
                       controls.attachBytes(), required, true, controls);
    }
    @Override
    public Info inspect(long maximumWireBytes) {
        var owner = nativeValue();
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative inspection quota");
        if (maximumWireBytes < controls.infoBytes())
            throw new GeometryException(Status.MEMORY_LIMIT);
        return owner.inspect();
    }
    private static QueryReport refusedQuery(Status status) {
        return new QueryReport(status, Detail.UNAVAILABLE, new Revision(0, 0), 0, 0, 0, 0,
                               Status.READY, 0, Optional.empty());
    }
    private static QueryReport report(NativeVolume.QueryReport value, long footprint) {
        return new QueryReport(value.status(), value.detail(), value.revision(), value.work(),
                               value.peakTemporaryBytes(), value.visitedCells(),
                               value.offeredCells(), value.callbackStatus(), footprint,
                               value.failure());
    }
    private static NativeVolume.QueryLimits limits(QueryLimits value) {
        return new NativeVolume.QueryLimits(value.work(), value.scratchBytes());
    }
    private Status preflight(QueryLimits limits, long footprint) {
        Objects.requireNonNull(limits);
        checkBoundOwner();
        return reentrant()                      ? Status.REENTRANT
        : footprint > limits.maximumWireBytes() ? Status.MEMORY_LIMIT
                                                : Status.READY;
    }
    @Override
    public CellResult locate(Vec3 local, QueryLimits limits) {
        Objects.requireNonNull(local);
        checkBoundOwner();
        if (reentrant())
            return new CellResult(refusedQuery(Status.REENTRANT), Optional.empty());
        long footprint = controls.locateBytes();
        var status = preflight(limits, footprint);
        if (status != Status.READY)
            return new CellResult(refusedQuery(status), Optional.empty());
        var result = peer.locate(local, limits(limits));
        return new CellResult(report(result.report(), footprint), result.cell());
    }
    @Override
    public CellResult cell(CellRef reference, QueryLimits limits) {
        Objects.requireNonNull(reference);
        checkBoundOwner();
        if (reentrant())
            return new CellResult(refusedQuery(Status.REENTRANT), Optional.empty());
        long footprint = controls.cellQueryBytes();
        var status = preflight(limits, footprint);
        if (status != Status.READY)
            return new CellResult(refusedQuery(status), Optional.empty());
        var result = peer.cell(reference, limits(limits));
        return new CellResult(report(result.report(), footprint), result.cell());
    }
    @Override
    public RegionResult classify(Bounds local, QueryLimits limits) {
        Objects.requireNonNull(local);
        checkBoundOwner();
        if (reentrant())
            return new RegionResult(refusedQuery(Status.REENTRANT), Optional.empty());
        long footprint = controls.classifyBytes();
        var status = preflight(limits, footprint);
        if (status != Status.READY)
            return new RegionResult(refusedQuery(status), Optional.empty());
        var result = peer.classify(local, limits(limits));
        return new RegionResult(report(result.report(), footprint), result.region());
    }
    @Override
    public QueryReport visit(Bounds local, Visitor visitor, QueryLimits limits) {
        Objects.requireNonNull(local);
        Objects.requireNonNull(visitor);
        checkBoundOwner();
        if (reentrant())
            return refusedQuery(Status.REENTRANT);
        long footprint = controls.visitBytes();
        var status = preflight(limits, footprint);
        if (status != Status.READY)
            return refusedQuery(status);
        return report(peer.visit(local, visitor, limits(limits)), footprint);
    }
    @Override
    public void close() {
        try {
            if (retired) {
                peer.close();
                return;
            }
            var owner = nativeValue();
            if (external && owner.captured())
                throw new GeometryException(Status.AUTHORITY_UNRESOLVED);
            owner.close();
            retired = true;
        } catch (WrongThreadException failure) {
            throw new GeometryException(Status.WRONG_THREAD, failure);
        } catch (IllegalStateException failure) {
            if (reentrant() && !(failure instanceof GeometryException))
                throw new GeometryException(Status.REENTRANT, failure);
            throw failure;
        }
    }
}
