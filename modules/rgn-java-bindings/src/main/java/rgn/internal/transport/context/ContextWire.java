// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.context;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import java.util.List;
import rgn.internal.ffm.RgnAgentWorldInput;
import rgn.internal.ffm.RgnGroundProfileSource;
import rgn.internal.ffm.RgnNavigationContextLimits;
import rgn.internal.ffm.RgnNavigationContextReport;
import rgn.internal.ffm.RgnVolumeRegionInput;
import rgn.internal.ffm.RgnVolumeSourceLimits;
import rgn.internal.ffm.RgnVolumeVariant;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.NativeStatus;
import rgn.internal.transport.geometry.GroundMeshWire;
import rgn.navigation.context.AgentPlanRequest.World;
import rgn.navigation.context.NavigationContext.Ground;
import rgn.navigation.context.NavigationContext.Limits;
import rgn.navigation.context.NavigationContext.Report;
import rgn.navigation.context.NavigationContext.Volume;
import rgn.navigation.context.NavigationContext.VolumeSource;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.volume.VolumeRequest.Variant;

/** Value encoding only. Kernel setup, search and physics have their own owners/quotas. */
public final class ContextWire {
    private ContextWire() {}
    /** Logical payload cap, excluding allocator padding/metadata and fixed JDK upcall controls. */
    public static final class Payload implements SegmentAllocator {
        private final SegmentAllocator allocator;
        private final long maximum;
        private long used;
        public Payload(SegmentAllocator allocator, long maximum) {
            this.allocator = allocator;
            this.maximum = maximum;
        }
        public long used() { return used; }
        private void require(long bytes) {
            if (bytes < 0 || bytes > maximum - used)
                throw BindingFailures.inputLimit();
        }
        /** Account descriptors retained in the context arena rather than this temporary arena. */
        public void charge(long bytes) {
            require(bytes);
            used += bytes;
        }
        @Override
        public MemorySegment allocate(long bytes, long alignment) {
            require(bytes);
            var value = allocator.allocate(bytes, alignment);
            used += bytes;
            return value;
        }
    }
    public static MemorySegment limits(SegmentAllocator wire, Limits input) {
        var out = RgnNavigationContextLimits.allocate(wire);
        RgnNavigationContextLimits.maximumChoices(out, input.maximumChoices());
        RgnNavigationContextLimits.maximumDurations(out, input.maximumDurations());
        RgnNavigationContextLimits.maximumVariants(out, input.maximumVariants());
        RgnNavigationContextLimits.maximumBytes(out, input.maximumBytes());
        RgnNavigationContextLimits.work(out, input.work());
        RgnNavigationContextLimits.inputBytes(out, input.inputBytes());
        return out;
    }
    public static MemorySegment ground(SegmentAllocator wire, Ground setup) {
        return GroundMeshWire.geometry(wire, setup.revision(), setup.mesh(),
                                       setup.limits().temporaryBytes(),
                                       setup.limits().retainedBytes(), setup.limits().cells());
    }
    public static MemorySegment groundSource(SegmentAllocator wire, Ground setup) {
        return groundSource(wire, setup.source());
    }
    public static MemorySegment groundSource(SegmentAllocator wire, GroundSource source) {
        var out = RgnGroundProfileSource.allocate(wire);
        RgnGroundProfileSource.edgeSpacing(out, source.edgeSpacing());
        RgnGroundProfileSource.projectionDistance(out, source.projectionDistance());
        RgnGroundProfileSource.sourceStates(out, source.states());
        RgnGroundProfileSource.sourceBytes(out, source.bytes());
        return out;
    }
    // T triangles: O(T) encoding and O(T) temporary payload under the allocator cap.
    // Native geometry work/storage and caller lists are separate; no table retained here.
    public static MemorySegment triangles(SegmentAllocator wire, Ground setup) {
        return GroundMeshWire.triangles(wire, setup.mesh());
    }
    public static MemorySegment volume(SegmentAllocator wire, Volume setup) {
        var out = RgnVolumeRegionInput.allocate(wire);
        GeometryWire.write(RgnVolumeRegionInput.origin(out), setup.domain().origin());
        GeometryWire.write(RgnVolumeRegionInput.localBounds(out), setup.domain().localBounds());
        RgnVolumeRegionInput.maximumDepth(out, setup.domain().maximumDepth());
        RgnVolumeRegionInput.temporaryBytes(out, setup.limits().temporaryBytes());
        RgnVolumeRegionInput.retainedBytes(out, setup.limits().retainedBytes());
        RgnVolumeRegionInput.cells(out, setup.limits().cells());
        RgnVolumeRegionInput.sourceBytes(out, setup.source().bytes());
        RgnVolumeRegionInput.sourceScratchBytes(out, setup.source().scratchBytes());
        RgnVolumeRegionInput.proposalsPerState(out, setup.source().proposalsPerState());
        return out;
    }
    // V variants: O(V) encoding/temporary wire, consumed by the one native capture.
    // No per-query Java copy, and native source/host costs retain their own quotas.
    public static MemorySegment variants(SegmentAllocator wire, Volume setup) {
        return variants(wire, setup.variants());
    }
    public static MemorySegment variants(SegmentAllocator wire, List<Variant> variants) {
        int count = variants.size();
        var out = RgnVolumeVariant.allocateArray(count, wire);
        int index = 0;
        for (var value : variants) {
            var item = RgnVolumeVariant.asSlice(out, index++);
            GeometryWire.write(RgnVolumeVariant.velocity(item), value.velocity());
            RgnVolumeVariant.hostState(item, value.hostState());
        }
        if (index != count)
            throw new IllegalArgumentException("Variant input changed during encoding");
        return out;
    }
    public static MemorySegment volumeSource(SegmentAllocator wire, VolumeSource input) {
        var out = RgnVolumeSourceLimits.allocate(wire);
        RgnVolumeSourceLimits.bytes(out, input.bytes());
        RgnVolumeSourceLimits.scratchBytes(out, input.scratchBytes());
        RgnVolumeSourceLimits.proposalsPerState(out, input.proposalsPerState());
        return out;
    }
    public static void world(MemorySegment out, World input, MemorySegment validator) {
        GeometryWire.write(RgnAgentWorldInput.revision(out), input.revision());
        GeometryWire.write(RgnAgentWorldInput.gravity(out), input.gravity());
        RgnAgentWorldInput.validate(out, validator);
    }
    public static Report report(MemorySegment value, long wireBytes) {
        return new Report(NativeStatus.decode(RgnNavigationContextReport.status(value)),
                          RgnNavigationContextReport.work(value),
                          RgnNavigationContextReport.captureWork(value), wireBytes,
                          RgnNavigationContextReport.residentBytes(value),
                          RgnNavigationContextReport.peakBytes(value),
                          RgnNavigationContextReport.quotaControlBytes(value),
                          RgnNavigationContextReport.geometryRetainedBytes(value),
                          RgnNavigationContextReport.geometryControlBytes(value),
                          RgnNavigationContextReport.transportControlBytes(value));
    }
}
