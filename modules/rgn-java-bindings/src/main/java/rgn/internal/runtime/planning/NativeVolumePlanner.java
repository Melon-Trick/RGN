// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.runtime.planning;

import java.util.Objects;
import rgn.internal.jni.navigation.profile.StandaloneOpenings;
import rgn.motion.following.OrientedFollowing;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.movement.MovementValidator;
import rgn.navigation.NavigationOptions;
import rgn.navigation.NavigationPlan;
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
        return StandaloneOpenings.volume(request, host, null);
    }

    public NavigationPlan openWithSmoothing(VolumeRequest request, VolumeHost host,
                                            PlanSmoothing.Settings smoothing) {
        return StandaloneOpenings.volume(
            request, host, new NavigationOptions(Objects.requireNonNull(smoothing), null));
    }

    public NavigationPlan openWithOptions(VolumeRequest request, VolumeHost host,
                                          NavigationOptions options) {
        return StandaloneOpenings.volume(request, host, Objects.requireNonNull(options));
    }

    public NavigationPlan openWithOrientedFollowing(VolumeRequest request, VolumeHost host,
                                                    OrientedFollowing.Options options) {
        return StandaloneOpenings.volumeOriented(request, host, Objects.requireNonNull(options));
    }

    /** The static Volume search strategy field is superseded by the session strategy. */

    public NavigationSession openSession(SessionInput input, VolumeHost initial,
                                         MovementValidator live) {
        return openSession(input, IncrementalStrategy.LPA_STAR, initial, live);
    }

    public NavigationSession openSession(SessionInput input, IncrementalStrategy strategy,
                                         VolumeHost initial, MovementValidator live) {
        return StandaloneOpenings.volumeSession(input, strategy, initial, live, null, null);
    }

    public NavigationSession openSessionWithSmoothing(SessionInput input,
                                                      IncrementalStrategy strategy,
                                                      VolumeHost initial, MovementValidator live,
                                                      PlanSmoothing.Settings smoothing) {
        return StandaloneOpenings.volumeSession(
            input, strategy, initial, live,
            new NavigationOptions(Objects.requireNonNull(smoothing), null), null);
    }

    public NavigationSession openSessionWithOptions(SessionInput input,
                                                    IncrementalStrategy strategy,
                                                    VolumeHost initial, MovementValidator live,
                                                    NavigationOptions options) {
        return StandaloneOpenings.volumeSession(input, strategy, initial, live,
                                                Objects.requireNonNull(options), null);
    }

    public NavigationSession openSessionWithOrientedFollowing(SessionInput input,
                                                              IncrementalStrategy strategy,
                                                              VolumeHost initial,
                                                              MovementValidator live,
                                                              OrientedFollowing.Options options) {
        return StandaloneOpenings.volumeSession(input, strategy, initial, live, null,
                                                Objects.requireNonNull(options));
    }
}
