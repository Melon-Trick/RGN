// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.context;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.Set;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnNavigationGroundDomain;
import rgn.internal.ffm.RgnNavigationVolumeDomain;
import rgn.internal.ffm.RgnNavigationSourceComposition;
import rgn.internal.ffm.RgnNavigationSourceCompositionLimits;
import rgn.internal.ffm.RgnNavigationSourceCompositionReport;
import rgn.internal.ffm.RgnNavigationSourcePort;
import rgn.internal.ffm.RgnNavigationSourceTransfer;
import rgn.internal.ffm.RgnSessionSourcePortsReport;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnTriangle;
import rgn.internal.ffm.RgnVolumeVariant;
import rgn.internal.ffm.RgnGroundMeshSource;
import rgn.internal.ffm.RgnVolumeGeometryInput;
import rgn.internal.ffm.RgnVolumeGeometrySource;
import rgn.internal.runtime.geometry.GeometryHandle;
import rgn.internal.runtime.geometry.NativeGroundMesh;
import rgn.internal.runtime.geometry.NativeVolume;
import rgn.internal.transport.geometry.GroundMeshWire;
import rgn.internal.transport.geometry.RotationWire;
import rgn.navigation.context.NavigationSourceComposition.GroundBuild;
import rgn.navigation.context.NavigationSourceComposition.GroundResource;
import rgn.navigation.context.NavigationSourceComposition.VolumeBuild;
import rgn.navigation.context.NavigationSourceComposition.VolumeResource;
import rgn.internal.runtime.navigation.PlanAccess;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.ground.GroundSamplingWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.navigation.NavigationPlan;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.context.NavigationSourceComposition;
import rgn.navigation.context.NavigationSourceComposition.Domain;
import rgn.navigation.context.NavigationSourceComposition.PortCopy;
import rgn.navigation.context.NavigationSourceComposition.Statistics;
import rgn.support.Revision;
import rgn.support.Status;
import static java.lang.foreign.ValueLayout.JAVA_LONG;

/** DTO conversion over the existing capture/plan/session owners. No source construction here. */
public final class SourceCompositionWire {
    private SourceCompositionWire() {}
    /** Temporary borrows only. Native capture shares values; no facade/arena is retained. */
    public static final class Resources implements AutoCloseable {
        private GeometryHandle.Borrow ground, volume;
        public Resources(NavigationSourceComposition input) {
            try {
                if (input.ground().isPresent() && input.ground().get().geometry() instanceof
                                                      GroundResource resource)
                    ground = NativeGroundMesh.borrow(resource.mesh());
                if (input.volume().isPresent() && input.volume().get().geometry() instanceof
                                                      VolumeResource resource)
                    volume = NativeVolume.borrow(resource.volume());
            } catch (RuntimeException | Error failure) {
                close();
                throw failure;
            }
        }
        @Override
        public void close() {
            try {
                if (volume != null) {
                    volume.close();
                    volume = null;
                }
            } finally {
                if (ground != null) {
                    ground.close();
                    ground = null;
                }
            }
        }
    }
    public static int domain(Domain value) {
        return switch (value) {
            case GROUND -> RgnNative.rgnSourceGround();
            case VOLUME -> RgnNative.rgnSourceVolume();
        };
    }
    public static int routingDomains(Domain[] values) {
        Objects.requireNonNull(values);
        if (values.length == 0 || values.length > 2)
            throw new IllegalArgumentException("Select one or two routing domains");
        int selected = 0;
        for (var value : values) {
            int flag = switch (value) {
                case GROUND -> RgnNative.rgnRoutingGround();
                case VOLUME -> RgnNative.rgnRoutingVolume();
            };
            if ((selected & flag) != 0)
                throw new IllegalArgumentException("Duplicate routing domain");
            selected |= flag;
        }
        return selected;
    }
    public static Set<Domain> routingDomains(int value) {
        if (value == RgnNative.rgnRoutingGround())
            return Set.of(Domain.GROUND);
        if (value == RgnNative.rgnRoutingVolume())
            return Set.of(Domain.VOLUME);
        if (value == RgnNative.rgnRoutingBoth())
            return Set.of(Domain.GROUND, Domain.VOLUME);
        throw new LinkageError("Invalid native routing domains");
    }
    private static MemorySegment keys(SteeringWire wire, List<String> keys) {
        var output = RgnSteeringKey.allocateArray(keys.size(), wire);
        int index = 0;
        for (var key : keys) {
            if (index >= keys.size())
                throw new IllegalArgumentException("Movement list changed");
            wire.writeKey(RgnSteeringKey.asSlice(output, index++), key, true);
        }
        if (index != keys.size())
            throw new IllegalArgumentException("Movement list changed");
        return output;
    }
    public static MemorySegment write(ContextWire.Payload payload, Arena lifetime, Arena call,
                                      HostCallbacks callbacks, NavigationSourceComposition input,
                                      Resources resources, long maximumWireBytes) {
        var wire = new SteeringWire(payload, maximumWireBytes, maximumWireBytes);
        try {
            var out = RgnNavigationSourceComposition.allocate(wire);
            RgnNavigationSourceComposition.initialDomain(out, domain(input.initialDomain()));
            RgnNavigationSourceComposition.terminalDomain(out, domain(input.terminalDomain()));
            var caps = RgnNavigationSourceComposition.limits(out);
            var limit = input.limits();
            RgnNavigationSourceCompositionLimits.maximumPorts(caps, limit.maximumPorts());
            RgnNavigationSourceCompositionLimits.maximumTransfers(caps, limit.maximumTransfers());
            RgnNavigationSourceCompositionLimits.maximumMovementKeys(caps,
                                                                     limit.maximumMovementKeys());
            RgnNavigationSourceCompositionLimits.maximumKeyBytes(caps, limit.maximumKeyBytes());
            RgnNavigationSourceCompositionLimits.maximumRetainedBytes(caps,
                                                                      limit.maximumRetainedBytes());
            RgnNavigationSourceCompositionLimits.maximumScratchBytes(caps,
                                                                     limit.maximumScratchBytes());
            if (input.ground().isPresent()) {
                var g = input.ground().get();
                var ground = RgnNavigationGroundDomain.allocate(wire);
                var geometry = RgnGroundMeshSource.allocate(wire);
                switch (g.geometry()) {
                case GroundBuild build -> {
                    RgnGroundMeshSource.kind(geometry, RgnNative.rgnGeometryConstruct());
                    RgnGroundMeshSource.build(
                        geometry, GroundMeshWire.geometry(wire, build.revision(), build.mesh(),
                                                          build.limits().temporaryBytes(),
                                                          build.limits().retainedBytes(),
                                                          build.limits().cells()));
                    var triangles = GroundMeshWire.triangles(wire, build.mesh());
                    RgnGroundMeshSource.triangles(geometry, triangles);
                    RgnGroundMeshSource.triangleCount(geometry,
                                                      triangles.byteSize() / RgnTriangle.sizeof());
                }
                case GroundResource resource -> {
                    RgnGroundMeshSource.kind(geometry, RgnNative.rgnGeometryResident());
                    RgnGroundMeshSource.resident(geometry, resources.ground.handle());
                }
                }
                RgnNavigationGroundDomain.geometry(ground, geometry);
                RgnNavigationGroundDomain.source(ground,
                                                 ContextWire.groundSource(wire, g.source()));
                RgnNavigationGroundDomain.sampling(
                    ground, GroundSamplingWire.write(wire, lifetime, callbacks, g.sampling(),
                                                     g.samplingLimits()));
                var movements = keys(wire, g.movements());
                RgnNavigationGroundDomain.movements(ground, movements);
                RgnNavigationGroundDomain.movementCount(ground, movements.byteSize() /
                                                                    RgnSteeringKey.sizeof());
                RgnNavigationSourceComposition.ground(out, ground);
            }
            if (input.volume().isPresent()) {
                var v = input.volume().get();
                var volume = RgnNavigationVolumeDomain.allocate(wire);
                var geometry = RgnVolumeGeometrySource.allocate(wire);
                switch (v.geometry()) {
                case VolumeBuild build -> {
                    var data = RgnVolumeGeometryInput.allocate(wire);
                    GeometryWire.write(RgnVolumeGeometryInput.revision(data), build.revision());
                    GeometryWire.write(RgnVolumeGeometryInput.origin(data),
                                       build.domain().origin());
                    GeometryWire.write(RgnVolumeGeometryInput.localBounds(data),
                                       build.domain().localBounds());
                    RgnVolumeGeometryInput.maximumDepth(data, build.domain().maximumDepth());
                    RgnVolumeGeometryInput.temporaryBytes(data, build.limits().temporaryBytes());
                    RgnVolumeGeometryInput.retainedBytes(data, build.limits().retainedBytes());
                    RgnVolumeGeometryInput.cells(data, build.limits().cells());
                    RgnVolumeGeometrySource.kind(geometry, RgnNative.rgnGeometryConstruct());
                    RgnVolumeGeometrySource.build(geometry, data);
                    RgnVolumeGeometrySource.classify(
                        geometry, VolumeHostWire.classifier(call, callbacks, build.classifier()));
                }
                case VolumeResource resource -> {
                    RgnVolumeGeometrySource.kind(geometry, RgnNative.rgnGeometryResident());
                    RgnVolumeGeometrySource.resident(geometry, resources.volume.handle());
                }
                }
                RgnNavigationVolumeDomain.geometry(volume, geometry);
                RgnNavigationVolumeDomain.source(volume,
                                                 ContextWire.volumeSource(wire, v.source()));
                GeometryWire.write(RgnNavigationVolumeDomain.translation(volume), v.translation());
                var variants = ContextWire.variants(wire, v.variants());
                RgnNavigationVolumeDomain.variants(volume, variants);
                RgnNavigationVolumeDomain.variantCount(volume, variants.byteSize() /
                                                                   RgnVolumeVariant.sizeof());
                var movements = keys(wire, v.movements());
                RgnNavigationVolumeDomain.movements(volume, movements);
                RgnNavigationVolumeDomain.movementCount(volume, movements.byteSize() /
                                                                    RgnSteeringKey.sizeof());
                // Classifier and frame are consumed synchronously. Sampler upcalls
                // alone use lifetime; a context never pins a classify-only host.
                var frame = v.frame().orElse(null);
                RgnNavigationVolumeDomain.frame(volume, frame == null
                                                            ? MemorySegment.NULL
                                                            : RotationWire.placement(wire, frame));
                RgnNavigationSourceComposition.volume(out, volume);
            }
            // P ports, T transfers, K key bytes: O(P+T+K) encoding, O(P+T+K)
            // temporary payload under maximumWireBytes. C conversion/capture and
            // retained geometry/host controls have separate native limits.
            var ports = RgnNavigationSourcePort.allocateArray(input.ports().size(), wire);
            int portIndex = 0;
            for (var p : input.ports()) {
                if (portIndex >= input.ports().size())
                    throw new IllegalArgumentException("Port list changed");
                var port = RgnNavigationSourcePort.asSlice(ports, portIndex++);
                RgnNavigationSourcePort.domain(port, domain(p.domain()));
                GeometryWire.write(RgnNavigationSourcePort.state(port), p.state());
            }
            if (portIndex != input.ports().size())
                throw new IllegalArgumentException("Port list changed");
            RgnNavigationSourceComposition.ports(out, ports);
            RgnNavigationSourceComposition.portCount(out, portIndex);
            var transfers =
                RgnNavigationSourceTransfer.allocateArray(input.transfers().size(), wire);
            int transferIndex = 0;
            for (var t : input.transfers()) {
                if (transferIndex >= input.transfers().size())
                    throw new IllegalArgumentException("Transfer list changed");
                var link = RgnNavigationSourceTransfer.asSlice(transfers, transferIndex++);
                RgnNavigationSourceTransfer.from(link, t.from());
                RgnNavigationSourceTransfer.target(link, t.target());
                RgnNavigationSourceTransfer.duration(link, t.duration());
                wire.writeKey(RgnNavigationSourceTransfer.movement(link), t.movement(), true);
            }
            if (transferIndex != input.transfers().size())
                throw new IllegalArgumentException("Transfer list changed");
            RgnNavigationSourceComposition.transfers(out, transfers);
            RgnNavigationSourceComposition.transferCount(out, transferIndex);
            return out;
        } catch (SteeringWire.Failure error) {
            throw new PlanningException(new NavigationPlan.Report(error.status, 0, 0, 0, 0), error);
        }
    }
    public static Optional<Statistics> statistics(NavigationPlan plan) {
        try (var access = PlanAccess.read(plan); var call = Arena.ofConfined()) {
            var out = RgnNavigationSourceCompositionReport.allocate(call);
            var status =
                NativeStatus.decode(RgnNative.rgnPlanSourceComposition(access.handle(), out));
            if (status == Status.UNSUPPORTED)
                return Optional.empty();
            if (status != Status.READY)
                throw new PlanningException(new NavigationPlan.Report(status, 0, 0, 0, 0), null);
            return Optional.of(
                new Statistics(RgnNavigationSourceCompositionReport.work(out),
                               RgnNavigationSourceCompositionReport.ports(out),
                               RgnNavigationSourceCompositionReport.transfers(out),
                               RgnNavigationSourceCompositionReport.retainedBytes(out),
                               RgnNavigationSourceCompositionReport.peakRetainedBytes(out),
                               RgnNavigationSourceCompositionReport.peakScratchBytes(out)));
        }
    }
    public static PortCopy ports(NavigationPlan plan, long[] ids, long maximumWireBytes) {
        Objects.requireNonNull(ids);
        if (maximumWireBytes < 0)
            throw new IllegalArgumentException("Negative port-copy limit");
        try (var access = PlanAccess.read(plan); var call = Arena.ofConfined()) {
            long fixed = RgnSessionSourcePortsReport.sizeof();
            if (fixed > maximumWireBytes ||
                ids.length > (maximumWireBytes - fixed) / JAVA_LONG.byteSize())
                return new PortCopy(Status.MEMORY_LIMIT, new Revision(0, 0), 0);
            var wire = new ContextWire.Payload(call, maximumWireBytes);
            var out = RgnSessionSourcePortsReport.allocate(wire);
            var buffer = wire.allocate(JAVA_LONG, ids.length);
            var status = NativeStatus.decode(
                RgnNative.rgnSessionSourcePorts(access.handle(), buffer, ids.length, out));
            long count = RgnSessionSourcePortsReport.ports(out);
            if (status == Status.READY) {
                if (count < 0 || count > ids.length)
                    throw new LinkageError("Invalid native port count");
                // P IDs: O(P) copy and O(P) bounded temporary wire, no retained
                // table, graph query, grant renewal or partial output on refusal.
                for (int i = 0; i < count; ++i)
                    ids[i] = buffer.getAtIndex(JAVA_LONG, i);
            }
            return new PortCopy(
                status, GeometryWire.revision(RgnSessionSourcePortsReport.source(out)), count);
        }
    }
}
