// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.volume;

import java.io.IOException;
import java.nio.file.Path;
import rgn.internal.runtime.NativeLibrary;
import rgn.internal.runtime.planning.NativeVolumePlanner;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
import rgn.navigation.search.IncrementalStrategy;
import rgn.navigation.session.NavigationSession;
import rgn.support.Revision;

/** Typed domain planning and session opening; implementations use the shared native kernel. */
public interface VolumePlanner {
    /** Use the canonical shared library and one stateless native implementation. */
    static VolumePlanner load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new NativeVolumePlanner();
    }

    public record SessionInput(VolumeRequest volume, Revision source, Revision graph,
        long searchScratchBytes, long changedStates) {
        public SessionInput {
            if (searchScratchBytes < 0 || changedStates < 0) {
                throw new IllegalArgumentException("Session limits must be nonnegative");
            }
        }
    }

    public NavigationPlan open(VolumeRequest request, VolumeHost host);

    public NavigationPlan openWithSmoothing(
        VolumeRequest request, VolumeHost host, PlanSmoothing.Settings smoothing);

    public NavigationPlan openWithOptions(
        VolumeRequest request, VolumeHost host, NavigationOptions options);

    public NavigationPlan openWithOrientedFollowing(
        VolumeRequest request, VolumeHost host, OrientedFollowing.Options options);

    public NavigationSession openSession(
        SessionInput input, VolumeHost initial, MovementValidator live);

    public NavigationSession openSession(SessionInput input, IncrementalStrategy strategy,
        VolumeHost initial, MovementValidator live);

    public NavigationSession openSessionWithSmoothing(SessionInput input,
        IncrementalStrategy strategy, VolumeHost initial, MovementValidator live,
        PlanSmoothing.Settings smoothing);

    public NavigationSession openSessionWithOptions(SessionInput input,
        IncrementalStrategy strategy, VolumeHost initial, MovementValidator live,
        NavigationOptions options);

    public NavigationSession openSessionWithOrientedFollowing(SessionInput input,
        IncrementalStrategy strategy, VolumeHost initial, MovementValidator live,
        OrientedFollowing.Options options);
}
