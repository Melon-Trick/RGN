// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.nio.file.Path;
import java.util.Objects;
import rgn.internal.ffm.RgnMixedFrame;
import rgn.internal.ffm.RgnMixedHost;
import rgn.internal.ffm.RgnMixedInput;
import rgn.internal.ffm.RgnMixedPort;
import rgn.internal.ffm.RgnNative;
import rgn.internal.ffm.RgnVolumeRegionInput;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.GeometryWire;
import rgn.internal.transport.MovementWire;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.HostCallbacks;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.mixed.MixedRequest.Frame;
import rgn.navigation.mixed.MixedRequest.Port;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumeHost.Classifier;

/** Ground and Volume planning with one native plan and one execution owner. */
public final class MixedPlanner {
    private static final int PORT_COUNT = 2;

    private MixedPlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */
    public static MixedPlanner load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new MixedPlanner();
    }

    /** The host validates every phase in world coordinates. Only classification is Volume-local. */
    public NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier) {
        return openMixed(request, host, classifier, null, null);
    }

    /** Rotate Volume-local axes into the world frame while preserving the region's origin. */
    public NavigationPlan open(
        MixedRequest request, GroundHost host, Classifier classifier, Frame frame) {
        return openMixed(request, host, classifier, Objects.requireNonNull(frame), null);
    }

    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
        Classifier classifier, PlanSmoothing.Settings smoothing) {
        return openMixed(request, host, classifier, null, Objects.requireNonNull(smoothing));
    }

    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
        Classifier classifier, Frame frame, PlanSmoothing.Settings smoothing) {
        return openMixed(request, host, classifier, Objects.requireNonNull(frame),
            Objects.requireNonNull(smoothing));
    }

    private NavigationPlan openMixed(MixedRequest request, GroundHost host, Classifier classifier,
        Frame frame, PlanSmoothing.Settings smoothing) {
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        var ground = GroundWire.geometry(request.ground());
        var volume = request.volume();
        var air = VolumeWire.inputs(volume.variants(), volume.moves());
        var limits = request.ground().limits();
        long frameBytes = frame == null ? 0 : RgnMixedFrame.sizeof();
        if (ground.wireBytes() + air.wireBytes() + PORT_COUNT * RgnMixedPort.sizeof() + frameBytes
                > limits.inputBytes()
            || (long) ground.moveCount() + air.moveCount() + PORT_COUNT
                > limits.movementChoices()) {
            throw BindingFailures.inputLimit();
        }
        return NativePlan.open(false, (call, lifetime, callback, handle, report) -> {
            var input = RgnMixedInput.allocate(call);
            GroundWire.writeInput(RgnMixedInput.ground(input), request.ground());
            var region = RgnMixedInput.volume(input);
            GeometryWire.write(RgnVolumeRegionInput.origin(region), volume.domain().origin());
            GeometryWire.write(
                RgnVolumeRegionInput.localBounds(region), volume.domain().localBounds());
            RgnVolumeRegionInput.maximumDepth(region, volume.domain().maximumDepth());
            RgnVolumeRegionInput.temporaryBytes(region, volume.temporaryBytes());
            RgnVolumeRegionInput.retainedBytes(region, volume.retainedBytes());
            RgnVolumeRegionInput.cells(region, volume.cells());
            RgnVolumeRegionInput.sourceBytes(region, volume.sourceBytes());
            RgnVolumeRegionInput.sourceScratchBytes(region, volume.sourceScratchBytes());
            RgnVolumeRegionInput.proposalsPerState(region, volume.proposalsPerState());
            writePort(RgnMixedInput.departure(input), request.departure());
            writePort(RgnMixedInput.arrival(input), request.arrival());

            var callbacks = mixedHost(call, lifetime, callback, host, classifier);
            var triangles = ground.triangles(call);
            var groundMoves = ground.moves(call);
            var variants = air.variants(call);
            var volumeMoves = air.moves(call);
            var orientation = writeFrame(call, frame);
            if (smoothing != null) {
                return RgnNative.rgnMixedPlanWithSmoothing(input, orientation, triangles,
                    ground.triangleCount(), groundMoves, ground.moveCount(), variants,
                    air.variantCount(), volumeMoves, air.moveCount(), callbacks,
                    SmoothingWire.write(call, smoothing), handle, report);
            }
            if (frame == null) {
                return RgnNative.rgnMixedPlan(input, triangles, ground.triangleCount(), groundMoves,
                    ground.moveCount(), variants, air.variantCount(), volumeMoves, air.moveCount(),
                    callbacks, handle, report);
            }
            return RgnNative.rgnMixedPlanInFrame(input, orientation, triangles,
                ground.triangleCount(), groundMoves, ground.moveCount(), variants,
                air.variantCount(), volumeMoves, air.moveCount(), callbacks, handle, report);
        });
    }

    static MemorySegment mixedHost(Arena call, Arena lifetime, HostCallbacks callback,
        GroundHost host, Classifier classifier) {
        var output = RgnMixedHost.allocate(call);
        RgnMixedHost.sample(output, GroundHostWire.sampler(host::sample, call, callback));
        RgnMixedHost.classify(output, VolumeHostWire.classifier(call, callback, classifier));
        RgnMixedHost.validate(output, callback.validator(host::validate, lifetime));
        return output;
    }

    static MemorySegment writeFrame(Arena call, Frame frame) {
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
    /** Open against one borrowed resolved profile and its exact configuration. */
    public static NavigationPlan openResolvedProfile(NavigationProfile profile,
        MixedRequest.Attempt attempt, GroundHost host, Classifier classifier, Frame frame,
        OrientedFollowing.Binding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            return MixedProfileWire.open(
                access.handle(), attempt, host, classifier, frame, following);
        }
    }

    public static MixedSession openResolvedProfileSession(NavigationProfile profile,
        MixedRequest.Attempt attempt, SessionRevisions revisions, GroundHost snapshot,
        Classifier classifier, MovementValidator live, Frame frame,
        OrientedFollowing.SessionBinding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            return MixedProfileWire.openSession(access.handle(), attempt, revisions, snapshot,
                classifier, live, frame, following, access.changedStates());
        }
    }
}
