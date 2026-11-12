// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.planning;

import rgn.internal.transport.navigation.HostCallbacks;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.ffm.RgnPlacementRotation;
import rgn.internal.ffm.RgnMixedPort;
import rgn.internal.ffm.RgnMixedSessionPorts;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.runtime.session.NativeMixedSession;
import rgn.internal.runtime.session.NativeNavigationSession;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.mixed.MixedProfileWire;
import rgn.internal.transport.mixed.MixedWire;
import rgn.internal.transport.profile.NavigationProfileWire;
import rgn.internal.transport.smoothing.SmoothingWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.motion.following.OrientedFollowing.Binding;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.mixed.MixedPlanner;
import rgn.navigation.mixed.MixedRequest.Attempt;
import rgn.geometry.PlacementRotation;
import rgn.navigation.mixed.MixedRequest;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumeHost.Classifier;

/** Ground and Volume planning with one native plan and one execution owner. */
public final class NativeMixedPlanner implements MixedPlanner {
    private static final int PORT_COUNT = 2;

    public NativeMixedPlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */

    /** The host validates every phase in world coordinates. Only classification is Volume-local. */
    public NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier) {
        return openMixed(request, host, classifier, null, null);
    }

    /** Rotate Volume-local axes into the world frame while preserving the region's origin. */
    public NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier,
                               PlacementRotation frame) {
        return openMixed(request, host, classifier, Objects.requireNonNull(frame), null);
    }

    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
                                            Classifier classifier,
                                            PlanSmoothing.Settings smoothing) {
        return openMixed(request, host, classifier, null, Objects.requireNonNull(smoothing));
    }

    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
                                            Classifier classifier, PlacementRotation frame,
                                            PlanSmoothing.Settings smoothing) {
        return openMixed(request, host, classifier, Objects.requireNonNull(frame),
                         Objects.requireNonNull(smoothing));
    }

    private NavigationPlan openMixed(MixedRequest request, GroundHost host, Classifier classifier,
                                     PlacementRotation frame, PlanSmoothing.Settings smoothing) {
        Objects.requireNonNull(host);
        Objects.requireNonNull(classifier);
        var ground = GroundWire.geometry(request.ground());
        var volume = request.volume();
        var air = VolumeWire.inputs(volume.variants(), volume.moves());
        var limits = request.ground().limits();
        long frameBytes = frame == null ? 0 : RgnPlacementRotation.sizeof();
        if (ground.wireBytes() + air.wireBytes() + PORT_COUNT * RgnMixedPort.sizeof() + frameBytes >
                limits.inputBytes() ||
            (long)ground.moveCount() + air.moveCount() + PORT_COUNT > limits.movementChoices()) {
            throw BindingFailures.inputLimit();
        }
        return NativePlan.open(false, (call, lifetime, callback, handle, report) -> {
            var input = MixedWire.input(call, request);

            var callbacks = MixedWire.mixedHost(call, lifetime, callback, host, classifier);
            var triangles = ground.triangles(call);
            var groundMoves = ground.moves(call);
            var variants = air.variants(call);
            var volumeMoves = air.moves(call);
            var orientation = MixedWire.writeFrame(call, frame);
            if (smoothing != null) {
                return RgnNative.rgnMixedPlanWithSmoothing(
                    input, orientation, triangles, ground.triangleCount(), groundMoves,
                    ground.moveCount(), variants, air.variantCount(), volumeMoves, air.moveCount(),
                    callbacks, SmoothingWire.write(call, smoothing), handle, report);
            }
            if (frame == null) {
                return RgnNative.rgnMixedPlan(input, triangles, ground.triangleCount(), groundMoves,
                                              ground.moveCount(), variants, air.variantCount(),
                                              volumeMoves, air.moveCount(), callbacks, handle,
                                              report);
            }
            return RgnNative.rgnMixedPlanInFrame(
                input, orientation, triangles, ground.triangleCount(), groundMoves,
                ground.moveCount(), variants, air.variantCount(), volumeMoves, air.moveCount(),
                callbacks, handle, report);
        });
    }

    /** Open against one borrowed resolved profile and its exact configuration. */
    public static NavigationPlan openResolvedProfile(NavigationProfile profile,
                                                     MixedRequest.Attempt attempt, GroundHost host,
                                                     Classifier classifier, PlacementRotation frame,
                                                     OrientedFollowing.Binding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            Objects.requireNonNull(host);
            Objects.requireNonNull(classifier);
            var inputs = MixedProfileWire.inputs(attempt, frame);
            var geometry = inputs.ground();
            var air = inputs.volume();
            try {
                return NativePlan.open(
                    false, access.modelRoots(), new HostCallbacks(),
                    (call, lifetime, callbacks, result, report) -> {
                        return RgnNative.rgnNavigationProfileOpenMixedWithOrientation(
                            access.handle(),
                            MixedProfileWire.writeRequest(call, attempt, inputs.keyBytes()),
                            MixedWire.writeFrame(call, frame), geometry.triangles(call),
                            geometry.triangleCount(), air.variants(call), air.variantCount(),
                            MixedWire.mixedHost(call, lifetime, callbacks, host, classifier),
                            OrientedFollowingWire.writeBinding(call, lifetime, callbacks,
                                                               following),
                            result, report);
                    });
            } catch (SteeringWire.Failure error) {
                throw new PlanningException(new Report(error.status, 0, 0, 0, 0), null);
            }
        }
    }

    public static MixedSession openResolvedProfileSession(
        NavigationProfile profile, MixedRequest.Attempt attempt, SessionRevisions revisions,
        GroundHost initial, Classifier classifier, MovementValidator live, PlacementRotation frame,
        OrientedFollowing.SessionBinding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            Objects.requireNonNull(initial);
            Objects.requireNonNull(classifier);
            Objects.requireNonNull(live);
            Objects.requireNonNull(revisions);
            var inputs = MixedProfileWire.inputs(attempt, frame);
            var geometry = inputs.ground();
            var air = inputs.volume();
            try (var resultArena = Arena.ofConfined()) {
                var ports = RgnMixedSessionPorts.allocate(resultArena);
                return NativeNavigationSession.open(
                    access.modelRoots(), new HostCallbacks(), access.changedStates(),
                    (plan, snapshot, limit)
                        -> new NativeMixedSession(plan, snapshot, limit,
                                                  MixedProfileWire.readPorts(ports)),
                    (call, lifetime, snapshot, callbacks, handle, report)
                        -> RgnNative.rgnNavigationProfileOpenMixedSession(
                            access.handle(),
                            MixedProfileWire.writeRequest(call, attempt, inputs.keyBytes()),
                            NavigationProfileWire.session(call, revisions),
                            MixedWire.writeFrame(call, frame), geometry.triangles(call),
                            geometry.triangleCount(), air.variants(call), air.variantCount(),
                            MixedWire.mixedHost(call, snapshot, callbacks, initial, classifier),
                            callbacks.validator(live, lifetime), MemorySegment.NULL,
                            OrientedFollowingWire.writeSessionBinding(call, lifetime, snapshot,
                                                                      callbacks, following),
                            handle, report, ports));
            } catch (SteeringWire.Failure error) {
                throw new PlanningException(new Report(error.status, 0, 0, 0, 0), null);
            }
        }
    }
}
