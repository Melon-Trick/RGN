// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.mixed;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SegmentAllocator;
import rgn.internal.ffm.RgnMixedFrame;
import rgn.internal.ffm.RgnMixedHost;
import rgn.internal.ffm.RgnMixedInput;
import rgn.internal.ffm.RgnMixedPort;
import rgn.internal.ffm.RgnVolumeRegionInput;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.mixed.MixedRequest.Frame;
import rgn.navigation.mixed.MixedRequest.Port;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.volume.VolumeHost.Classifier;
import rgn.navigation.volume.VolumeRequest.Domain;

/** Internal Mixed request/frame/host transport; retains no native resource owner. */
public final class MixedWire {
    private MixedWire() {}

    public static MemorySegment input(Arena call, MixedRequest request) {
        var input = RgnMixedInput.allocate(call);
        GroundWire.writeInput(RgnMixedInput.ground(input), request.ground());
        var volume = request.volume();
        writeVolume(RgnMixedInput.volume(input), volume.domain(), volume.temporaryBytes(),
            volume.retainedBytes(), volume.cells(), volume.sourceBytes(),
            volume.sourceScratchBytes(), volume.proposalsPerState());
        writePort(RgnMixedInput.departure(input), request.departure());
        writePort(RgnMixedInput.arrival(input), request.arrival());
        return input;
    }

    public static MemorySegment mixedHost(Arena call, Arena lifetime, HostCallbacks callback,
        GroundHost host, Classifier classifier) {
        var output = RgnMixedHost.allocate(call);
        RgnMixedHost.sample(output, GroundHostWire.sampler(host::sample, call, callback));
        RgnMixedHost.classify(output, VolumeHostWire.classifier(call, callback, classifier));
        RgnMixedHost.validate(output, callback.validator(host::validate, lifetime));
        return output;
    }

    public static MemorySegment writeFrame(SegmentAllocator call, Frame frame) {
        if (frame == null) {
            return MemorySegment.NULL;
        }
        var output = RgnMixedFrame.allocate(call);
        RgnMixedFrame.scalar(output, frame.scalar());
        GeometryWire.write(RgnMixedFrame.vector(output), frame.vector());
        RgnMixedFrame.maximumPositionError(output, frame.maximumPositionError());
        RgnMixedFrame.maximumVelocityError(output, frame.maximumVelocityError());
        return output;
    }

    private static void writePort(MemorySegment output, Port port) {
        GeometryWire.write(RgnMixedPort.ground(output), port.ground());
        GeometryWire.write(RgnMixedPort.volume(output), port.volume());
        MovementWire.write(RgnMixedPort.transfer(output), port.transfer());
    }

    public static void writeVolume(MemorySegment output, Domain domain, long temporaryBytes,
        long retainedBytes, long cells, long sourceBytes, long sourceScratchBytes,
        long proposalsPerState) {
        GeometryWire.write(RgnVolumeRegionInput.origin(output), domain.origin());
        GeometryWire.write(RgnVolumeRegionInput.localBounds(output), domain.localBounds());
        RgnVolumeRegionInput.maximumDepth(output, domain.maximumDepth());
        RgnVolumeRegionInput.temporaryBytes(output, temporaryBytes);
        RgnVolumeRegionInput.retainedBytes(output, retainedBytes);
        RgnVolumeRegionInput.cells(output, cells);
        RgnVolumeRegionInput.sourceBytes(output, sourceBytes);
        RgnVolumeRegionInput.sourceScratchBytes(output, sourceScratchBytes);
        RgnVolumeRegionInput.proposalsPerState(output, proposalsPerState);
    }
}
