// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import rgn.GroundPlanner.Plan;
import rgn.GroundPlanner.PlanningException;
import rgn.GroundPlanner.Report;
import rgn.MixedRequest.Attempt;
import rgn.MixedRequest.Frame;
import rgn.MixedRequest.ProfilePort;
import rgn.MixedRequest.VolumeGeometry;
import rgn.OrientedFollowing.Binding;
import rgn.VolumeHost.Classifier;
import rgn.internal.ffm.RgnMixedFrame;
import rgn.internal.ffm.RgnMixedProfilePort;
import rgn.internal.ffm.RgnMixedProfileRequest;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnVolumeRegionInput;

final class MixedProfileWire {
    private MixedProfileWire() {}

    static Plan open(MemorySegment profile, Attempt attempt, GroundHost host, Classifier classifier, Frame frame,
                     Binding following) {
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        var triangles = attempt.ground().mesh().triangles();
        var geometry = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
        var air = VolumeWire.inputs(attempt.volume().variants(), List.of());
        long wireBytes = geometry.wireBytes() + air.wireBytes() + 2 * RgnMixedProfilePort.sizeof()
            + (frame == null ? 0 : RgnMixedFrame.sizeof());
        if (wireBytes > attempt.limits().inputBytes()) {
            throw GroundPlanner.inputLimit();
        }
        try {
            return GroundPlanner.openNative(false, (call, lifetime, callbacks, result, report) -> {
                var wire = new SteeringWire(call, attempt.limits().inputBytes() - wireBytes, Long.MAX_VALUE);
                var input = RgnMixedProfileRequest.allocate(call);
                GroundProfileWire.writeRequest(RgnMixedProfileRequest.ground(input), attempt.ground(), attempt.limits());
                GroundProfileWire.writeSource(RgnMixedProfileRequest.groundSource(input), attempt.groundSource());
                writeVolume(RgnMixedProfileRequest.volume(input), attempt.volume());
                writePort(wire, RgnMixedProfileRequest.departure(input), attempt.departure());
                writePort(wire, RgnMixedProfileRequest.arrival(input), attempt.arrival());
                RgnMixedProfileRequest.groundMovements(input, writeKeys(wire, attempt.groundMovements()));
                RgnMixedProfileRequest.groundMovementCount(input, attempt.groundMovements().size());
                RgnMixedProfileRequest.volumeMovements(input, writeKeys(wire, attempt.volumeMovements()));
                RgnMixedProfileRequest.volumeMovementCount(input, attempt.volumeMovements().size());
                return RgnNative.rgnNavigationProfileOpenMixedWithOrientation(profile, input, MixedPlanner.writeFrame(call, frame),
                    geometry.triangles(call), geometry.triangleCount(), air.variants(call), air.variantCount(),
                    MixedPlanner.mixedHost(call, lifetime, callbacks, host, classifier),
                    OrientedFollowing.writeBinding(call, lifetime, callbacks, following), result, report);
            });
        } catch (SteeringWire.Failure error) {
            throw new PlanningException(new Report(error.status, 0, 0, 0, 0), null);
        }
    }

    private static MemorySegment writeKeys(SteeringWire wire, List<String> keys) {
        if (keys.isEmpty()) {
            return MemorySegment.NULL;
        }
        var output = RgnSteeringKey.allocateArray(keys.size(), wire);
        for (int index = 0; index < keys.size(); ++index) {
            wire.writeProfileKey(RgnSteeringKey.asSlice(output, index), keys.get(index));
        }
        return output;
    }

    private static void writePort(SteeringWire wire, MemorySegment output, ProfilePort port) {
        GroundWire.write(RgnMixedProfilePort.ground(output), port.ground());
        GroundWire.write(RgnMixedProfilePort.volume(output), port.volume());
        wire.writeProfileKey(RgnMixedProfilePort.movement(output), port.movement());
        RgnMixedProfilePort.duration(output, port.duration());
    }

    private static void writeVolume(MemorySegment output, VolumeGeometry volume) {
        GroundWire.write(RgnVolumeRegionInput.origin(output), volume.domain().origin());
        GroundWire.write(RgnVolumeRegionInput.localBounds(output), volume.domain().localBounds());
        RgnVolumeRegionInput.maximumDepth(output, volume.domain().maximumDepth());
        RgnVolumeRegionInput.temporaryBytes(output, volume.temporaryBytes());
        RgnVolumeRegionInput.retainedBytes(output, volume.retainedBytes());
        RgnVolumeRegionInput.cells(output, volume.cells());
        RgnVolumeRegionInput.sourceBytes(output, volume.sourceBytes());
        RgnVolumeRegionInput.sourceScratchBytes(output, volume.sourceScratchBytes());
        RgnVolumeRegionInput.proposalsPerState(output, volume.proposalsPerState());
    }
}
