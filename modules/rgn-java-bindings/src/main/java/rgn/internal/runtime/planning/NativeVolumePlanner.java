// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.planning;

import rgn.internal.transport.navigation.HostCallbacks;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.runtime.session.NativeNavigationSession;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.internal.transport.profile.NavigationProfileWire;
import rgn.internal.transport.session.SessionWire;
import rgn.internal.transport.volume.VolumeHostWire;
import rgn.internal.transport.volume.VolumeWire;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.navigation.volume.VolumeHost;
import rgn.navigation.volume.VolumePlanner;
import rgn.navigation.volume.VolumeRequest;

/** Host-owned Volume planning using the shared plan handle and owner thread. */
public final class NativeVolumePlanner implements VolumePlanner {
    public NativeVolumePlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */

    public NavigationPlan open(VolumeRequest request, VolumeHost host) {
        return openVolume(request, host, null, null);
    }

    public NavigationPlan openWithSmoothing(VolumeRequest request, VolumeHost host,
                                            PlanSmoothing.Settings smoothing) {
        return openVolume(request, host,
                          new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public NavigationPlan openWithOptions(VolumeRequest request, VolumeHost host,
                                          NavigationOptions options) {
        return openVolume(request, host, Objects.requireNonNull(options), null);
    }

    public NavigationPlan openWithOrientedFollowing(VolumeRequest request, VolumeHost host,
                                                    OrientedFollowing.Options options) {
        return openVolume(request, host, null, Objects.requireNonNull(options));
    }

    private NavigationPlan openVolume(VolumeRequest request, VolumeHost host,
                                      NavigationOptions options,
                                      OrientedFollowing.Options oriented) {
        Objects.requireNonNull(host);
        var data = VolumeWire.inputs(request);
        return NativePlan.open(false, (call, lifetime, callback, handle, report) -> {
            var hostData = VolumeHostWire.volumeHost(call, lifetime, callback, host);
            if (oriented != null) {
                if (oriented.avoidance() != null) {
                    return RgnNative.rgnVolumePlanWithAvoidingFollowing(
                        VolumeWire.input(call, request), data.variants(call), data.variantCount(),
                        data.moves(call), data.moveCount(), hostData,
                        OrientedFollowingWire.write(call, lifetime, callback, oriented), handle,
                        report);
                }
                return RgnNative.rgnVolumePlanWithOrientedFollowing(
                    VolumeWire.input(call, request), data.variants(call), data.variantCount(),
                    data.moves(call), data.moveCount(), hostData,
                    OrientedFollowingWire.write(call, lifetime, callback, oriented), handle,
                    report);
            }
            if (options != null) {
                return RgnNative.rgnVolumePlanWithOptions(
                    VolumeWire.input(call, request), data.variants(call), data.variantCount(),
                    data.moves(call), data.moveCount(), hostData,
                    NavigationOptionsWire.write(call, options), handle, report);
            }
            return RgnNative.rgnVolumePlan(VolumeWire.input(call, request), data.variants(call),
                                           data.variantCount(), data.moves(call), data.moveCount(),
                                           hostData, handle, report);
        });
    }

    /** The static Volume search strategy field is superseded by the session strategy. */

    public NavigationSession openSession(SessionInput input, VolumeHost initial,
                                         MovementValidator live) {
        return openSession(input, IncrementalStrategy.LPA_STAR, initial, live);
    }

    public NavigationSession openSession(SessionInput input, IncrementalStrategy strategy,
                                         VolumeHost initial, MovementValidator live) {
        return openSession(input, strategy, initial, live, null, null);
    }

    public NavigationSession openSessionWithSmoothing(SessionInput input,
                                                      IncrementalStrategy strategy,
                                                      VolumeHost initial, MovementValidator live,
                                                      PlanSmoothing.Settings smoothing) {
        return openSession(input, strategy, initial, live,
                           new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public NavigationSession openSessionWithOptions(SessionInput input,
                                                    IncrementalStrategy strategy,
                                                    VolumeHost initial, MovementValidator live,
                                                    NavigationOptions options) {
        return openSession(input, strategy, initial, live, Objects.requireNonNull(options), null);
    }

    public NavigationSession openSessionWithOrientedFollowing(SessionInput input,
                                                              IncrementalStrategy strategy,
                                                              VolumeHost initial,
                                                              MovementValidator live,
                                                              OrientedFollowing.Options options) {
        return openSession(input, strategy, initial, live, null, Objects.requireNonNull(options));
    }

    private NavigationSession openSession(SessionInput input, IncrementalStrategy strategy,
                                          VolumeHost initial, MovementValidator live,
                                          NavigationOptions options,
                                          OrientedFollowing.Options oriented) {
        Objects.requireNonNull(strategy);
        Objects.requireNonNull(initial);
        Objects.requireNonNull(live);
        var data = VolumeWire.inputs(input.volume());
        return NativeNavigationSession.open(
            input.changedStates(), NativeNavigationSession::new,
            (call, lifetime, snapshot, callback, handle, report) -> {
                var host = VolumeHostWire.volumeHost(call, snapshot, callback, initial);
                var liveValidator = callback.validator(live, lifetime);
                if (oriented != null) {
                    if (oriented.avoidance() != null) {
                        return RgnNative.rgnVolumeSessionWithAvoidingFollowing(
                            SessionWire.input(call, input, strategy), data.variants(call),
                            data.variantCount(), data.moves(call), data.moveCount(), host,
                            liveValidator, MemorySegment.NULL,
                            OrientedFollowingWire.write(call, lifetime, callback, oriented), handle,
                            report);
                    }
                    return RgnNative.rgnVolumeSessionWithOrientedFollowing(
                        SessionWire.input(call, input, strategy), data.variants(call),
                        data.variantCount(), data.moves(call), data.moveCount(), host,
                        liveValidator, MemorySegment.NULL,
                        OrientedFollowingWire.write(call, lifetime, callback, oriented), handle,
                        report);
                }
                if (options != null) {
                    return RgnNative.rgnVolumeSessionWithOptions(
                        SessionWire.input(call, input, strategy), data.variants(call),
                        data.variantCount(), data.moves(call), data.moveCount(), host,
                        liveValidator, MemorySegment.NULL,
                        NavigationOptionsWire.write(call, options), handle, report);
                }
                return RgnNative.rgnVolumeSession(
                    SessionWire.input(call, input, strategy), data.variants(call),
                    data.variantCount(), data.moves(call), data.moveCount(), host, liveValidator,
                    MemorySegment.NULL, handle, report);
            });
    }

    static NavigationSession openResolvedSession(MemorySegment profile, Object modelRoots,
                                                 VolumeRequest.Attempt attempt,
                                                 NavigationProfile.SessionRevisions revisions,
                                                 VolumeHost initial, MovementValidator live,
                                                 long changedStates,
                                                 OrientedFollowing.SessionBinding following) {
        Objects.requireNonNull(initial);
        Objects.requireNonNull(live);
        var data = VolumeWire.inputs(attempt.variants(), List.of());
        if (data.wireBytes() > attempt.limits().inputBytes()) {
            throw BindingFailures.inputLimit();
        }
        return NativeNavigationSession.open(
            modelRoots, new HostCallbacks(), changedStates, NativeNavigationSession::new,
            (call, lifetime, snapshot, callback, handle, report)
                -> RgnNative.rgnNavigationProfileOpenVolumeSessionWithOrientation(
                    profile, VolumeWire.profileRequest(call, attempt),
                    NavigationProfileWire.session(call, revisions), data.variants(call),
                    data.variantCount(),
                    VolumeHostWire.volumeHost(call, snapshot, callback, initial),
                    callback.validator(live, lifetime), MemorySegment.NULL,
                    OrientedFollowingWire.writeSessionBinding(call, lifetime, snapshot, callback,
                                                              following),
                    handle, report));
    }

    /** Open a typed resolved profile; its configuration is pinned through preparation. */
    public static NavigationPlan openResolvedProfile(NavigationProfile profile,
                                                     VolumeRequest.Attempt attempt, VolumeHost host,
                                                     OrientedFollowing.Binding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            Objects.requireNonNull(host);
            var data = VolumeWire.inputs(attempt.variants(), List.of());
            if (data.wireBytes() > attempt.limits().inputBytes()) {
                throw BindingFailures.inputLimit();
            }
            return NativePlan.open(
                false, access.modelRoots(), new HostCallbacks(),
                (call, lifetime, callbacks, result, report) -> {
                    var input = VolumeWire.profileRequest(call, attempt);
                    var variants = data.variants(call);
                    var volume = VolumeHostWire.volumeHost(call, lifetime, callbacks, host);
                    return following == null
                        ? RgnNative.rgnNavigationProfileOpenVolume(access.handle(), input, variants,
                                                                   data.variantCount(), volume,
                                                                   result, report)
                        : RgnNative.rgnNavigationProfileOpenVolumeWithOrientation(
                              access.handle(), input, variants, data.variantCount(), volume,
                              OrientedFollowingWire.writeBinding(call, lifetime, callbacks,
                                                                 following),
                              result, report);
                });
        }
    }

    public static NavigationSession
    openResolvedProfileSession(NavigationProfile profile, VolumeRequest.Attempt attempt,
                               SessionRevisions revisions, VolumeHost snapshot,
                               MovementValidator live, OrientedFollowing.SessionBinding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            return openResolvedSession(access.handle(), access.modelRoots(), attempt, revisions,
                                       snapshot, live, access.changedStates(), following);
        }
    }
}
