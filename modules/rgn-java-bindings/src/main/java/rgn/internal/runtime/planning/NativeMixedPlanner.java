// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.planning;

import rgn.internal.transport.navigation.HostCallbacks;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.util.Objects;
import rgn.internal.ffm.RgnMixedSessionPorts;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.runtime.session.NativeMixedSession;
import rgn.internal.runtime.session.NativeNavigationSession;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.mixed.MixedProfileWire;
import rgn.internal.transport.mixed.MixedWire;
import rgn.internal.transport.profile.NavigationProfileWire;
import rgn.internal.transport.steering.SteeringWire;
import rgn.motion.following.OrientedFollowing.SessionBinding;
import rgn.motion.following.OrientedFollowing;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationPlan.PlanningException;
import rgn.navigation.NavigationPlan.Report;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.mixed.MixedRequest.Attempt;
import rgn.geometry.PlacementRotation;
import rgn.navigation.mixed.MixedSession;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.volume.VolumeHost.Classifier;

/** Temporary C25 entry points for resolved profiles that have not switched to JNI. */
public final class NativeMixedPlanner {
    private NativeMixedPlanner() {}

    /** Open against one borrowed resolved profile and its exact configuration. */
    public static NavigationPlan openResolvedProfile(NavigationProfile profile,
                                                     Attempt attempt, GroundHost host,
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
        NavigationProfile profile, Attempt attempt, SessionRevisions revisions,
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
