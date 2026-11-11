// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.transport.mixed;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import rgn.internal.ffm.RgnPlacementRotation;
import rgn.internal.ffm.RgnMixedProfilePort;
import rgn.internal.ffm.RgnMixedProfileRequest;
import rgn.internal.ffm.RgnMixedSessionPorts;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.ground.GroundProfileWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.navigation.mixed.MixedRequest.Attempt;
import rgn.geometry.PlacementRotation;
import rgn.navigation.mixed.MixedRequest.ProfilePort;
import rgn.navigation.mixed.MixedSession;

public final class MixedProfileWire {
    private MixedProfileWire() {}

    public record Inputs(GroundWire.Geometry ground, VolumeWire.Inputs volume, long keyBytes) {}

    public static Inputs inputs(Attempt attempt, PlacementRotation frame) {
        var triangles = attempt.ground().mesh().triangles();
        var ground = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
        var volume = VolumeWire.inputs(attempt.volume().variants(), List.of());
        long bytes = ground.wireBytes() + volume.wireBytes() + 2 * RgnMixedProfilePort.sizeof() +
                     (frame == null ? 0 : RgnPlacementRotation.sizeof());
        if (bytes > attempt.limits().inputBytes()) {
            throw BindingFailures.inputLimit();
        }
        return new Inputs(ground, volume, attempt.limits().inputBytes() - bytes);
    }

    public static MemorySegment writeRequest(Arena call, Attempt attempt, long keyBytes) {
        var wire = new SteeringWire(call, keyBytes, Long.MAX_VALUE);
        var input = RgnMixedProfileRequest.allocate(call);
        GroundProfileWire.writeRequest(RgnMixedProfileRequest.ground(input), attempt.ground(),
                                       attempt.limits());
        GroundProfileWire.writeSource(RgnMixedProfileRequest.groundSource(input),
                                      attempt.groundSource());
        var volume = attempt.volume();
        MixedWire.writeVolume(RgnMixedProfileRequest.volume(input), volume.domain(),
                              volume.temporaryBytes(), volume.retainedBytes(), volume.cells(),
                              volume.sourceBytes(), volume.sourceScratchBytes(),
                              volume.proposalsPerState());
        writePort(wire, RgnMixedProfileRequest.departure(input), attempt.departure());
        writePort(wire, RgnMixedProfileRequest.arrival(input), attempt.arrival());
        RgnMixedProfileRequest.groundMovements(input, writeKeys(wire, attempt.groundMovements()));
        RgnMixedProfileRequest.groundMovementCount(input, attempt.groundMovements().size());
        RgnMixedProfileRequest.volumeMovements(input, writeKeys(wire, attempt.volumeMovements()));
        RgnMixedProfileRequest.volumeMovementCount(input, attempt.volumeMovements().size());
        return input;
    }

    public static MixedSession.Ports readPorts(MemorySegment input) {
        return new MixedSession.Ports(
            GeometryWire.revision(RgnMixedSessionPorts.source(input)),
            new MixedSession.Crossing(RgnMixedSessionPorts.departureFrom(input),
                                      RgnMixedSessionPorts.departureTarget(input)),
            new MixedSession.Crossing(RgnMixedSessionPorts.arrivalFrom(input),
                                      RgnMixedSessionPorts.arrivalTarget(input)));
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
        GeometryWire.write(RgnMixedProfilePort.ground(output), port.ground());
        GeometryWire.write(RgnMixedProfilePort.volume(output), port.volume());
        wire.writeProfileKey(RgnMixedProfilePort.movement(output), port.movement());
        RgnMixedProfilePort.duration(output, port.duration());
    }
}
