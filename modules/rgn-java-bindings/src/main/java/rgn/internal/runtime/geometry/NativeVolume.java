// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.geometry;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import java.util.Optional;
import rgn.geometry.Bounds;
import rgn.geometry.GeometryException;
import rgn.geometry.Vec3;
import rgn.geometry.volume.VolumeGeometry;
import rgn.geometry.volume.VolumeProvider;
import rgn.internal.ffm.RgnBounds;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnVec3;
import rgn.internal.ffm.RgnVolumeBuildReport;
import rgn.internal.ffm.RgnVolumeCellResult;
import rgn.internal.ffm.RgnVolumeInfo;
import rgn.internal.ffm.RgnVolumeHostDefinition;
import rgn.internal.ffm.RgnVolumeQueryReport;
import rgn.internal.ffm.RgnVolumeRegionResult;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.PayloadAllocator;
import rgn.internal.transport.geometry.VolumeResourceWire;
import rgn.internal.transport.geometry.VolumeProviderWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.search.SearchQuery.SearchException;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeHost.Region;
import rgn.navigation.volume.VolumeRequest.Domain;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.ADDRESS;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** Built classifiers expire on return. Attached providers retain stubs until native destruction. */
public final class NativeVolume implements VolumeGeometry {
    private final GeometryHandle resource;
    private Arena providerLifetime;
    private VolumeProviderWire provider;
    private final HostCallbacks providerDiagnostic;
    private NativeVolume(MemorySegment value) { this(value, null, null); }
    private NativeVolume(MemorySegment value, Arena lifetime, VolumeProviderWire provider) {
        resource = new GeometryHandle(value, RgnNative::rgnVolumeDestroy);
        providerLifetime = lifetime;
        this.provider = provider;
        providerDiagnostic = provider == null ? null : provider.diagnostic();
    }
    public static GeometryHandle.Borrow borrow(VolumeGeometry volume) {
        if (!(Objects.requireNonNull(volume) instanceof NativeVolume value))
            throw new IllegalArgumentException("RGN-created Volume required");
        return value.resource.borrow();
    }
    /** Only the external callback owner needs a strong Java capture. No geometry table copied. */
    public static NativeVolume retained(VolumeGeometry volume) {
        if (!(Objects.requireNonNull(volume) instanceof NativeVolume value))
            throw new IllegalArgumentException("RGN-created Volume required");
        return value.provider == null ? null : value;
    }
    /** The root retains only a diagnostic, never this resource/arena/provider. */
    public HostCallbacks diagnosticsRoot() {
        var diagnostic = Objects.requireNonNull(providerDiagnostic);
        return new HostCallbacks(null, diagnostic::failure, diagnostic::clearFailure);
    }
    private HostCallbacks queryCallbacks() {
        var callbacks = new HostCallbacks(providerDiagnostic);
        try {
            callbacks.clearFailure();
        } catch (SearchException refusal) {
            throw new GeometryException(refusal.status(), refusal);
        }
        return callbacks;
    }
    private static Build refusedProvider(Status status, long bytes, long requiredControlBytes,
                                         VolumeProviderWire provider) {
        var empty = refused(status, bytes).report();
        return new Build(
            new BuildReport(
                status, empty.detail(), empty.work(), empty.statistics(),
                empty.transportControlBytes(), bytes, requiredControlBytes,
                Optional.ofNullable(provider == null ? null : provider.diagnostic().failure())),
            Optional.empty());
    }
    public static Build attach(Info metadata, VolumeProvider source, ProviderLimits limits) {
        Objects.requireNonNull(metadata);
        Objects.requireNonNull(source);
        Objects.requireNonNull(limits);
        var lifetime = Arena.ofConfined();
        var handle = MemorySegment.NULL;
        VolumeProviderWire provider = null;
        boolean published = false;
        try (var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            long requiredControlBytes = 0;
            try {
                var output = wire.allocate(ADDRESS);
                var control = wire.allocate(JAVA_LONG);
                var info = RgnVolumeInfo.allocate(wire);
                var definition = RgnVolumeHostDefinition.allocate(wire);
                VolumeResourceWire.info(RgnVolumeHostDefinition.metadata(definition), metadata);
                RgnVolumeHostDefinition.maximumScratchBytes(definition,
                                                            limits.maximumScratchBytes());
                provider =
                    new VolumeProviderWire(source, limits.maximumCallbackBytes(), wire, lifetime);
                provider.bind(definition, lifetime);
                int code;
                try {
                    code = RgnNative.rgnVolumeHostCreate(definition, limits.maximumControlBytes(),
                                                         output, control);
                } finally {
                    handle = output.get(ADDRESS, 0);
                }
                var status = NativeStatus.decode(code);
                requiredControlBytes = control.get(JAVA_LONG, 0);
                if (status != Status.READY)
                    return refusedProvider(status, wire.used(), requiredControlBytes, provider);
                if (handle.address() == 0)
                    throw new LinkageError("No attached native volume");
                status = NativeStatus.decode(RgnNative.rgnVolumeInspect(handle, info));
                if (status != Status.READY)
                    return refusedProvider(status, wire.used(), requiredControlBytes, provider);
                var observed = VolumeResourceWire.info(info);
                var result =
                    new Build(new BuildReport(Status.READY, Detail.READY, 0, observed.statistics(),
                                              control.get(JAVA_LONG, 0) -
                                                  observed.statistics().controlBytes(),
                                              wire.used(), requiredControlBytes, Optional.empty()),
                              Optional.of(new NativeVolume(handle, lifetime, provider)));
                published = true;
                return result;
            } catch (PlanningException failure) {
                return refusedProvider(failure.report().status(), wire.used(), requiredControlBytes,
                                       provider);
            }
        } finally {
            if (!published) {
                if (handle.address() != 0)
                    RgnNative.rgnVolumeDestroy(handle);
                if (provider != null)
                    provider.retired();
                lifetime.close();
            }
        }
    }
    private static Build refused(Status status, long bytes) {
        return new Build(
            new BuildReport(status, Detail.UNAVAILABLE, 0,
                            new Statistics(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0), 0, bytes,
                            Optional.empty()),
            Optional.empty());
    }
    private static QueryReport refusedQuery(Status status, long bytes) {
        return new QueryReport(status, Detail.UNAVAILABLE, new Revision(0, 0), 0, 0, 0, 0,
                               Status.READY, bytes, Optional.empty());
    }
    private static QueryReport report(Status status, MemorySegment out, long bytes,
                                      HostCallbacks callbacks) {
        if (status == Status.REENTRANT)
            return refusedQuery(status, bytes);
        if (NativeStatus.decode(RgnVolumeQueryReport.status(out)) != status)
            throw new LinkageError("Volume query report/status mismatch");
        return VolumeResourceWire.query(status, out, bytes, callbacks);
    }
    public static Build build(Revision revision, Domain domain, Classifier classifier,
                              Limits limits) {
        Objects.requireNonNull(revision);
        Objects.requireNonNull(domain);
        Objects.requireNonNull(classifier);
        Objects.requireNonNull(limits);
        try (var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            var callbacks = new HostCallbacks();
            var handle = MemorySegment.NULL;
            boolean transferred = false;
            try {
                var out = wire.allocate(ADDRESS);
                var report = RgnVolumeBuildReport.allocate(wire);
                var input = VolumeResourceWire.input(wire, revision, domain, limits);
                var classify = VolumeHostWire.classifier(call, callbacks, classifier);
                int code;
                try {
                    code =
                        RgnNative.rgnVolumeBuild(input, classify, MemorySegment.NULL, out, report);
                } finally {
                    handle = out.get(ADDRESS, 0);
                }
                var status = NativeStatus.decode(code);
                if (status == Status.REENTRANT)
                    return refused(status, wire.used());
                if (RgnVolumeBuildReport.status(report) != code)
                    throw new LinkageError("Volume build report/status mismatch");
                var value = VolumeResourceWire.report(status, report, wire.used(), callbacks);
                if (status != Status.READY)
                    return new Build(value, Optional.empty());
                if (handle.address() == 0)
                    throw new LinkageError("No native volume");
                var result = new Build(value, Optional.of(new NativeVolume(handle)));
                transferred = true;
                return result;
            } catch (PlanningException failure) {
                return refused(failure.report().status(), wire.used());
            } finally {
                if (!transferred && handle.address() != 0)
                    RgnNative.rgnVolumeDestroy(handle);
            }
        }
    }
    @Override
    public Info inspect(long maximumWireBytes) {
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative wire limit");
        try (var access = borrow(this); var call = Arena.ofConfined()) {
            var callbacks = queryCallbacks();
            var wire = new PayloadAllocator(call, maximumWireBytes);
            try {
                var out = RgnVolumeInfo.allocate(wire);
                var status = NativeStatus.decode(RgnNative.rgnVolumeInspect(access.handle(), out));
                if (status != Status.READY)
                    throw new GeometryException(status, callbacks.failure());
                return VolumeResourceWire.info(out);
            } catch (PlanningException failure) {
                throw new GeometryException(failure.report().status());
            }
        }
    }
    private CellResult cellQuery(Vec3 point, CellRef reference, QueryLimits limits) {
        Objects.requireNonNull(limits);
        try (var access = borrow(this); var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            var callbacks = queryCallbacks();
            try {
                var out = RgnVolumeCellResult.allocate(wire);
                var caps = VolumeResourceWire.limits(wire, limits);
                int code;
                if (point != null) {
                    var local = RgnVec3.allocate(wire);
                    GeometryWire.write(local, point);
                    code = RgnNative.rgnVolumeLocate(access.handle(), local, caps, out);
                } else
                    code = RgnNative.rgnVolumeCellRead(
                        access.handle(), VolumeResourceWire.reference(wire, reference), caps, out);
                var status = NativeStatus.decode(code);
                var result =
                    report(status, RgnVolumeCellResult.report(out), wire.used(), callbacks);
                var cell = status == Status.READY && RgnVolumeCellResult.hasCell(out) != 0
                               ? Optional.of(VolumeResourceWire.cell(RgnVolumeCellResult.cell(out)))
                               : Optional.<Cell>empty();
                if (status == Status.READY && cell.isEmpty())
                    throw new LinkageError("Missing volume cell");
                return new CellResult(result, cell);
            } catch (PlanningException failure) {
                return new CellResult(refusedQuery(failure.report().status(), wire.used()),
                                      Optional.empty());
            }
        }
    }
    @Override
    public CellResult locate(Vec3 local, QueryLimits limits) {
        return cellQuery(Objects.requireNonNull(local), null, limits);
    }
    @Override
    public CellResult cell(CellRef reference, QueryLimits limits) {
        return cellQuery(null, Objects.requireNonNull(reference), limits);
    }
    @Override
    public RegionResult classify(Bounds local, QueryLimits limits) {
        Objects.requireNonNull(local);
        Objects.requireNonNull(limits);
        try (var access = borrow(this); var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            var callbacks = queryCallbacks();
            try {
                var out = RgnVolumeRegionResult.allocate(wire);
                var bounds = RgnBounds.allocate(wire);
                GeometryWire.write(bounds, local);
                var status = NativeStatus.decode(RgnNative.rgnVolumeClassifyRegion(
                    access.handle(), bounds, VolumeResourceWire.limits(wire, limits), out));
                var result =
                    report(status, RgnVolumeRegionResult.report(out), wire.used(), callbacks);
                var region =
                    status == Status.READY && RgnVolumeRegionResult.hasRegion(out) != 0
                        ? Optional.of(VolumeResourceWire.region(RgnVolumeRegionResult.region(out)))
                        : Optional.<Region>empty();
                if (status == Status.READY && region.isEmpty())
                    throw new LinkageError("Missing volume region");
                return new RegionResult(result, region);
            } catch (PlanningException failure) {
                return new RegionResult(refusedQuery(failure.report().status(), wire.used()),
                                        Optional.empty());
            }
        }
    }
    @Override
    public QueryReport visit(Bounds local, Visitor visitor, QueryLimits limits) {
        Objects.requireNonNull(local);
        Objects.requireNonNull(visitor);
        Objects.requireNonNull(limits);
        try (var access = borrow(this); var call = Arena.ofConfined()) {
            var wire = new PayloadAllocator(call, limits.maximumWireBytes());
            var callbacks = queryCallbacks();
            try {
                var out = RgnVolumeQueryReport.allocate(wire);
                var bounds = RgnBounds.allocate(wire);
                GeometryWire.write(bounds, local);
                var status = NativeStatus.decode(RgnNative.rgnVolumeVisit(
                    access.handle(), bounds, VolumeResourceWire.limits(wire, limits),
                    VolumeResourceWire.visitor(call, visitor, callbacks), MemorySegment.NULL, out));
                return report(status, out, wire.used(), callbacks);
            } catch (PlanningException failure) {
                return refusedQuery(failure.report().status(), wire.used());
            }
        }
    }
    @Override
    public void close() {
        resource.close();
        if (providerLifetime != null) {
            providerLifetime.close();
            providerLifetime = null;
            provider.retired();
            provider = null;
        }
    }
}
