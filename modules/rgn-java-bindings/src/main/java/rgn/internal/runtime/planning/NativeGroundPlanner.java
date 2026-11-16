// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.planning;

import java.util.List;
import java.util.Objects;
import rgn.internal.jni.navigation.profile.BoundGroundProfile;
import rgn.internal.jni.navigation.profile.StandaloneOpenings;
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
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.ground.GroundRequest;
import rgn.navigation.ground.GroundSession;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;

/** Host-owned Ground planning. Calls must run on the plan's creating thread. */
public final class NativeGroundPlanner implements GroundPlanner {
    public NativeGroundPlanner() {}

    /** Load the platform library from an explicit location. Enable native access at launch. */

    public NavigationPlan open(GroundRequest request, GroundHost host) {
        return StandaloneOpenings.ground(request, host, null, null);
    }

    /** Resolve a named catalogue and explicit selection once for multiple Ground attempts. */
    public GroundProfileHandle resolveProfile(Revision profile, Revision catalogueRevision,
                                              List<NamedMove> catalogue, List<String> selection,
                                              Settings settings, Limits limits, SetupLimits setup,
                                              NavigationOptions options) {
        return BoundGroundProfile.resolve(profile, catalogueRevision, catalogue, selection,
                                         settings, limits, setup, options);
    }

    /** Verify distinct requested anchors before building the source, including a zero-phase plan. */
    public NavigationPlan open(GroundRequest request, GroundHost host, AnchorValidator anchors) {
        return StandaloneOpenings.ground(request, host, Objects.requireNonNull(anchors), null);
    }

    public NavigationPlan openWithSmoothing(GroundRequest request, GroundHost host,
                                            PlanSmoothing.Settings smoothing) {
        return StandaloneOpenings.ground(
            request, host, null, new NavigationOptions(Objects.requireNonNull(smoothing), null));
    }

    public NavigationPlan openWithSmoothing(GroundRequest request, GroundHost host,
                                            AnchorValidator anchors,
                                            PlanSmoothing.Settings smoothing) {
        return StandaloneOpenings.ground(
            request, host, Objects.requireNonNull(anchors),
            new NavigationOptions(Objects.requireNonNull(smoothing), null));
    }

    public NavigationPlan openWithOptions(GroundRequest request, GroundHost host,
                                          NavigationOptions options) {
        return StandaloneOpenings.ground(request, host, null, Objects.requireNonNull(options));
    }

    public NavigationPlan openWithOptions(GroundRequest request, GroundHost host,
                                          AnchorValidator anchors, NavigationOptions options) {
        return StandaloneOpenings.ground(request, host, Objects.requireNonNull(anchors),
                                         Objects.requireNonNull(options));
    }

    public NavigationPlan openWithOrientedFollowing(GroundRequest request, GroundHost host,
                                                    OrientedFollowing.Options options) {
        return StandaloneOpenings.groundOriented(request, host, null, Objects.requireNonNull(options));
    }

    public NavigationPlan openWithOrientedFollowing(GroundRequest request, GroundHost host,
                                                    AnchorValidator anchors,
                                                    OrientedFollowing.Options options) {
        return StandaloneOpenings.groundOriented(request, host, Objects.requireNonNull(anchors),
                                                Objects.requireNonNull(options));
    }

    /** Open a revisable Ground source with separate snapshot and current-world callbacks. */
    public GroundSession openSession(GroundSession.Input input, GroundHost snapshot,
                                     MovementValidator live) {
        return openSession(input, IncrementalStrategy.LPA_STAR, snapshot, live);
    }

    public GroundSession openSession(GroundSession.Input input, IncrementalStrategy strategy,
                                     GroundHost snapshot, MovementValidator live) {
        return StandaloneOpenings.groundSession(input, strategy, snapshot, live, null, null);
    }

    public GroundSession openSessionWithSmoothing(GroundSession.Input input,
                                                  IncrementalStrategy strategy, GroundHost snapshot,
                                                  MovementValidator live,
                                                  PlanSmoothing.Settings smoothing) {
        return StandaloneOpenings.groundSession(
            input, strategy, snapshot, live,
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public GroundSession openSessionWithOptions(GroundSession.Input input,
                                                IncrementalStrategy strategy, GroundHost snapshot,
                                                MovementValidator live, NavigationOptions options) {
        return StandaloneOpenings.groundSession(input, strategy, snapshot, live,
                                                Objects.requireNonNull(options), null);
    }

    public GroundSession openSessionWithOrientedFollowing(GroundSession.Input input,
                                                          IncrementalStrategy strategy,
                                                          GroundHost snapshot,
                                                          MovementValidator live,
                                                          OrientedFollowing.Options options) {
        return StandaloneOpenings.groundSession(input, strategy, snapshot, live, null,
                                                Objects.requireNonNull(options));
    }
}
