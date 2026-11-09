// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import rgn.internal.ffm.RgnMixedFrame;
import rgn.internal.ffm.RgnMixedProfilePort;
import rgn.internal.ffm.RgnMixedProfileRequest;
import rgn.internal.ffm.RgnMixedSessionPorts;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnSteeringKey;
import rgn.internal.ffm.RgnVolumeRegionInput;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.session.NativeMixedSession;
import rgn.internal.runtime.session.NativeNavigationSession;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.ground.GroundProfileWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.profile.NavigationProfileWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.mixed.MixedRequest.Attempt;
import rgn.navigation.mixed.MixedRequest.Frame;
import rgn.navigation.mixed.MixedRequest.ProfilePort;
import rgn.navigation.mixed.MixedRequest.VolumeGeometry;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.volume.VolumeHost.Classifier;

final class MixedProfileWire {
    private MixedProfileWire() {}

    static NavigationPlan open(MemorySegment profile, Attempt attempt, GroundHost host, Classifier classifier, Frame frame,
                     Binding following) {
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        var inputs = inputs(attempt, frame);
        var geometry = inputs.ground();
        var air = inputs.volume();
        try {
            return NativePlan.open(false, (call, lifetime, callbacks, result, report) -> {
                return RgnNative.rgnNavigationProfileOpenMixedWithOrientation(profile,
                    writeRequest(call, attempt, inputs.keyBytes()), MixedPlanner.writeFrame(call, frame),
                    geometry.triangles(call), geometry.triangleCount(), air.variants(call), air.variantCount(),
                    MixedPlanner.mixedHost(call, lifetime, callbacks, host, classifier),
                    OrientedFollowingWire.writeBinding(call, lifetime, callbacks, following), result, report);
            });
        } catch (SteeringWire.Failure error) {
            throw new PlanningException(new Report(error.status, 0, 0, 0, 0), null);
        }
    }

    static MixedSession openSession(MemorySegment profile, Attempt attempt, SessionRevisions revisions,
                                    GroundHost initial, Classifier classifier, MovementValidator live, Frame frame,
                                    SessionBinding following, long changedStates) {
        Objects.requireNonNull(initial);
        Objects.requireNonNull(classifier);
        Objects.requireNonNull(live);
        Objects.requireNonNull(revisions);
        var inputs = inputs(attempt, frame);
        var geometry = inputs.ground();
        var air = inputs.volume();
        try (var resultArena = Arena.ofConfined()) {
            var ports = RgnMixedSessionPorts.allocate(resultArena);
            return NativeNavigationSession.open(changedStates,
                (plan, snapshot, limit) -> new NativeMixedSession(plan, snapshot, limit, readPorts(ports)),
                (call, lifetime, snapshot, callbacks, handle, report) ->
                    RgnNative.rgnNavigationProfileOpenMixedSession(profile, writeRequest(call, attempt, inputs.keyBytes()),
                        NavigationProfileWire.session(call, revisions), MixedPlanner.writeFrame(call, frame),
                        geometry.triangles(call), geometry.triangleCount(), air.variants(call), air.variantCount(),
                        MixedPlanner.mixedHost(call, snapshot, callbacks, initial, classifier),
                        callbacks.validator(live, lifetime), MemorySegment.NULL,
                        OrientedFollowingWire.writeSessionBinding(call, lifetime, snapshot, callbacks, following),
                        handle, report, ports));
        } catch (SteeringWire.Failure error) {
            throw new PlanningException(new Report(error.status, 0, 0, 0, 0), null);
        }
    }

    private record Inputs(GroundWire.Geometry ground, VolumeWire.Inputs volume, long keyBytes) {}

    private static Inputs inputs(Attempt attempt, Frame frame) {
        var triangles = attempt.ground().mesh().triangles();
        var ground = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
        var volume = VolumeWire.inputs(attempt.volume().variants(), List.of());
        long bytes = ground.wireBytes() + volume.wireBytes() + 2 * RgnMixedProfilePort.sizeof()
            + (frame == null ? 0 : RgnMixedFrame.sizeof());
        if (bytes > attempt.limits().inputBytes()) {
            throw BindingFailures.inputLimit();
        }
        return new Inputs(ground, volume, attempt.limits().inputBytes() - bytes);
    }

    private static MemorySegment writeRequest(Arena call, Attempt attempt, long keyBytes) {
        var wire = new SteeringWire(call, keyBytes, Long.MAX_VALUE);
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
        return input;
    }

    private static MixedSession.Ports readPorts(MemorySegment input) {
        return new MixedSession.Ports(GeometryWire.revision(RgnMixedSessionPorts.source(input)),
            new MixedSession.Crossing(RgnMixedSessionPorts.departureFrom(input), RgnMixedSessionPorts.departureTarget(input)),
            new MixedSession.Crossing(RgnMixedSessionPorts.arrivalFrom(input), RgnMixedSessionPorts.arrivalTarget(input)));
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

    private static void writeVolume(MemorySegment output, VolumeGeometry volume) {
        GeometryWire.write(RgnVolumeRegionInput.origin(output), volume.domain().origin());
        GeometryWire.write(RgnVolumeRegionInput.localBounds(output), volume.domain().localBounds());
        RgnVolumeRegionInput.maximumDepth(output, volume.domain().maximumDepth());
        RgnVolumeRegionInput.temporaryBytes(output, volume.temporaryBytes());
        RgnVolumeRegionInput.retainedBytes(output, volume.retainedBytes());
        RgnVolumeRegionInput.cells(output, volume.cells());
        RgnVolumeRegionInput.sourceBytes(output, volume.sourceBytes());
        RgnVolumeRegionInput.sourceScratchBytes(output, volume.sourceScratchBytes());
        RgnVolumeRegionInput.proposalsPerState(output, volume.proposalsPerState());
    }
}
