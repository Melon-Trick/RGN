// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.planning;

import rgn.internal.transport.navigation.HostCallbacks;
import java.lang.foreign.MemorySegment;
import java.util.List;
import java.util.Objects;
import rgn.internal.ffm.RgnGroundProfileSource;
import rgn.internal.ffm.RgnNative;
import rgn.internal.runtime.navigation.NativePlan;
import rgn.internal.runtime.profile.NativeGroundProfileHandle;
import rgn.internal.runtime.profile.ProfileAccess;
import rgn.internal.runtime.session.NativeGroundSession;
import rgn.internal.transport.BindingFailures;
import rgn.internal.transport.following.OrientedFollowingWire;
import rgn.internal.transport.ground.GroundHostWire;
import rgn.internal.transport.ground.GroundProfileWire;
import rgn.internal.transport.ground.GroundWire;
import rgn.internal.transport.navigation.NavigationOptionsWire;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.AnchorValidator;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.navigation.ground.GroundPlanner;
import rgn.navigation.ground.GroundProfileHandle.NamedMove;
import rgn.navigation.ground.GroundProfileHandle.SetupLimits;
import rgn.navigation.ground.GroundProfileHandle;
import rgn.navigation.ground.GroundRequest.Attempt;
import rgn.navigation.ground.GroundRequest.AttemptLimits;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.profile.NavigationProfile.GroundSource;
import rgn.navigation.profile.NavigationProfile.SessionRevisions;
import rgn.navigation.profile.NavigationProfile;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;

/** Host-owned Ground planning. Calls must run on the plan's creating thread. */
public final class NativeGroundPlanner implements GroundPlanner {
    public NativeGroundPlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */

    public NavigationPlan open(GroundRequest request, GroundHost host) {
        return openGround(request, host, null, null, null);
    }

    /** Resolve a named catalogue and explicit selection once for multiple Ground attempts. */
    public GroundProfileHandle resolveProfile(Revision profile, Revision catalogueRevision,
                                              List<NamedMove> catalogue, List<String> selection,
                                              Settings settings, Limits limits, SetupLimits setup,
                                              NavigationOptions options) {
        return NativeGroundProfileHandle.resolve(profile, catalogueRevision, List.copyOf(catalogue),
                                                 List.copyOf(selection), settings, limits, setup,
                                                 Objects.requireNonNull(options));
    }

    /** Verify distinct requested anchors before building the source, including a zero-phase plan. */
    public NavigationPlan open(GroundRequest request, GroundHost host, AnchorValidator anchors) {
        return openGround(request, host, Objects.requireNonNull(anchors), null, null);
    }

    public NavigationPlan openWithSmoothing(GroundRequest request, GroundHost host,
                                            PlanSmoothing.Settings smoothing) {
        return openGround(request, host, null,
                          new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public NavigationPlan openWithSmoothing(GroundRequest request, GroundHost host,
                                            AnchorValidator anchors,
                                            PlanSmoothing.Settings smoothing) {
        return openGround(request, host, Objects.requireNonNull(anchors),
                          new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public NavigationPlan openWithOptions(GroundRequest request, GroundHost host,
                                          NavigationOptions options) {
        return openGround(request, host, null, Objects.requireNonNull(options), null);
    }

    public NavigationPlan openWithOptions(GroundRequest request, GroundHost host,
                                          AnchorValidator anchors, NavigationOptions options) {
        return openGround(request, host, Objects.requireNonNull(anchors),
                          Objects.requireNonNull(options), null);
    }

    public NavigationPlan openWithOrientedFollowing(GroundRequest request, GroundHost host,
                                                    OrientedFollowing.Options options) {
        return openGround(request, host, null, null, Objects.requireNonNull(options));
    }

    public NavigationPlan openWithOrientedFollowing(GroundRequest request, GroundHost host,
                                                    AnchorValidator anchors,
                                                    OrientedFollowing.Options options) {
        return openGround(request, host, Objects.requireNonNull(anchors), null,
                          Objects.requireNonNull(options));
    }

    private NavigationPlan openGround(GroundRequest request, GroundHost host,
                                      AnchorValidator anchors, NavigationOptions options,
                                      OrientedFollowing.Options oriented) {
        Objects.requireNonNull(host);
        var geometry = GroundWire.geometry(request);
        return NativePlan.open(false, (call, lifetime, callback, result, report) -> {
            var callbacks = GroundHostWire.write(call, host, lifetime, callback);
            var input = GroundWire.input(call, request);
            var triangles = geometry.triangles(call);
            var moves = geometry.moves(call);
            if (oriented != null) {
                if (oriented.avoidance() != null) {
                    return RgnNative.rgnGroundPlanWithAvoidingFollowing(
                        input, triangles, geometry.triangleCount(), moves, geometry.moveCount(),
                        callbacks,
                        anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                        OrientedFollowingWire.write(call, lifetime, callback, oriented), result,
                        report);
                }
                return RgnNative.rgnGroundPlanWithOrientedFollowing(
                    input, triangles, geometry.triangleCount(), moves, geometry.moveCount(),
                    callbacks,
                    anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                    OrientedFollowingWire.write(call, lifetime, callback, oriented), result,
                    report);
            }
            if (options != null) {
                return RgnNative.rgnGroundPlanWithOptions(
                    input, triangles, geometry.triangleCount(), moves, geometry.moveCount(),
                    callbacks,
                    anchors == null ? MemorySegment.NULL : callback.anchor(anchors, call),
                    NavigationOptionsWire.write(call, options), result, report);
            }
            if (anchors != null) {
                return RgnNative.rgnGroundPlanChecked(
                    input, triangles, geometry.triangleCount(), moves, geometry.moveCount(),
                    callbacks, callback.anchor(anchors, call), result, report);
            }
            return RgnNative.rgnGroundPlan(input, triangles, geometry.triangleCount(), moves,
                                           geometry.moveCount(), callbacks, result, report);
        });
    }

    /** Open a revisable Ground source with separate snapshot and current-world callbacks. */
    public GroundSession openSession(GroundSession.Input input, GroundHost snapshot,
                                     MovementValidator live) {
        return openSession(input, IncrementalStrategy.LPA_STAR, snapshot, live);
    }

    public GroundSession openSession(GroundSession.Input input, IncrementalStrategy strategy,
                                     GroundHost snapshot, MovementValidator live) {
        return NativeGroundSession.open(input, strategy, snapshot, live, null, null);
    }

    public GroundSession openSessionWithSmoothing(GroundSession.Input input,
                                                  IncrementalStrategy strategy, GroundHost snapshot,
                                                  MovementValidator live,
                                                  PlanSmoothing.Settings smoothing) {
        return NativeGroundSession.open(
            input, strategy, snapshot, live,
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public GroundSession openSessionWithOptions(GroundSession.Input input,
                                                IncrementalStrategy strategy, GroundHost snapshot,
                                                MovementValidator live, NavigationOptions options) {
        return NativeGroundSession.open(input, strategy, snapshot, live,
                                        Objects.requireNonNull(options), null);
    }

    public GroundSession openSessionWithOrientedFollowing(GroundSession.Input input,
                                                          IncrementalStrategy strategy,
                                                          GroundHost snapshot,
                                                          MovementValidator live,
                                                          OrientedFollowing.Options options) {
        return NativeGroundSession.open(input, strategy, snapshot, live, null,
                                        Objects.requireNonNull(options));
    }

    /** Open a typed resolved profile; its configuration is pinned through preparation. */
    public static NavigationPlan openResolvedProfile(NavigationProfile profile, Attempt attempt,
                                                     GroundSource source, AttemptLimits limits,
                                                     GroundHost host, AnchorValidator anchors,
                                                     OrientedFollowing.Binding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            Objects.requireNonNull(host);
            var triangles = attempt.mesh().triangles();
            var geometry = new GroundWire.Geometry(triangles, List.of(), triangles.size(), 0);
            if (geometry.wireBytes() > limits.inputBytes()) {
                throw BindingFailures.inputLimit();
            }
            return NativePlan.open(
                false, access.modelRoots(), new HostCallbacks(),
                (call, lifetime, callbacks, result, report) -> {
                    var routing = RgnGroundProfileSource.allocate(call);
                    GroundProfileWire.writeSource(routing, source);
                    var input = GroundProfileWire.request(call, attempt, limits);
                    var surfaces = geometry.triangles(call);
                    var ground = GroundHostWire.write(call, host, lifetime, callbacks);
                    var anchor =
                        anchors == null ? MemorySegment.NULL : callbacks.anchor(anchors, call);
                    return following == null
                        ? RgnNative.rgnNavigationProfileOpenGround(
                              access.handle(), routing, input, surfaces, geometry.triangleCount(),
                              ground, anchor, result, report)
                        : RgnNative.rgnNavigationProfileOpenGroundWithOrientation(
                              access.handle(), routing, input, surfaces, geometry.triangleCount(),
                              ground, anchor,
                              OrientedFollowingWire.writeBinding(call, lifetime, callbacks,
                                                                 following),
                              result, report);
                });
        }
    }

    public static GroundSession
    openResolvedProfileSession(NavigationProfile profile, Attempt attempt, GroundSource source,
                               AttemptLimits limits, SessionRevisions revisions,
                               GroundHost snapshot, MovementValidator live,
                               OrientedFollowing.SessionBinding following) {
        try (var access = ProfileAccess.borrow(profile)) {
            return NativeGroundSession.openResolved(access.handle(), access.modelRoots(), attempt,
                                                    source, limits, revisions, snapshot, live,
                                                    access.changedStates(), following);
        }
    }
}
