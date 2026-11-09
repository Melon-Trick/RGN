// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.ground;

import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.planning.NativeGroundPlanner;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.AnchorValidator;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundProfileHandle.NamedMove;
import rgn.navigation.ground.GroundProfileHandle.SetupLimits;
import rgn.navigation.ground.GroundRequest.Limits;
import rgn.navigation.ground.GroundRequest.Settings;
import rgn.navigation.search.IncrementalStrategy;
import rgn.support.Revision;

/** Typed domain planning and session opening; implementations use the shared native kernel. */
public interface GroundPlanner {
    /** Use the canonical shared library and one stateless native implementation. */
    static GroundPlanner load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new NativeGroundPlanner();
    }

    public NavigationPlan open(GroundRequest request, GroundHost host);

    /** Resolve a named catalogue and explicit selection once for multiple Ground attempts. */
    public GroundProfileHandle resolveProfile(Revision profile, Revision catalogueRevision,
        List<NamedMove> catalogue, List<String> selection, Settings settings, Limits limits,
        SetupLimits setup, NavigationOptions options);

    /** Verify distinct requested anchors before building the source, including a zero-phase plan. */
    public NavigationPlan open(GroundRequest request, GroundHost host, AnchorValidator anchors);

    public NavigationPlan openWithSmoothing(
        GroundRequest request, GroundHost host, PlanSmoothing.Settings smoothing);

    public NavigationPlan openWithSmoothing(GroundRequest request, GroundHost host,
        AnchorValidator anchors, PlanSmoothing.Settings smoothing);

    public NavigationPlan openWithOptions(
        GroundRequest request, GroundHost host, NavigationOptions options);

    public NavigationPlan openWithOptions(
        GroundRequest request, GroundHost host, AnchorValidator anchors, NavigationOptions options);

    public NavigationPlan openWithOrientedFollowing(
        GroundRequest request, GroundHost host, OrientedFollowing.Options options);

    public NavigationPlan openWithOrientedFollowing(GroundRequest request, GroundHost host,
        AnchorValidator anchors, OrientedFollowing.Options options);

    /** Open a revisable Ground source with separate snapshot and current-world callbacks. */
    public GroundSession openSession(
        GroundSession.Input input, GroundHost snapshot, MovementValidator live);

    public GroundSession openSession(GroundSession.Input input, IncrementalStrategy strategy,
        GroundHost snapshot, MovementValidator live);

    public GroundSession openSessionWithSmoothing(GroundSession.Input input,
        IncrementalStrategy strategy, GroundHost snapshot, MovementValidator live,
        PlanSmoothing.Settings smoothing);

    public GroundSession openSessionWithOptions(GroundSession.Input input,
        IncrementalStrategy strategy, GroundHost snapshot, MovementValidator live,
        NavigationOptions options);

    public GroundSession openSessionWithOrientedFollowing(GroundSession.Input input,
        IncrementalStrategy strategy, GroundHost snapshot, MovementValidator live,
        OrientedFollowing.Options options);
}
