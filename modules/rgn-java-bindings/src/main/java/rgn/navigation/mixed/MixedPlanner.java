// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.mixed;

import java.io.IOException;
import java.nio.file.Path;
import rgn.internal.jni.navigation.profile.BoundMixedPlanner;
import rgn.internal.runtime.NativeLibrary;
import rgn.motion.smoothing.PlanSmoothing;
import rgn.navigation.NavigationPlan;
import rgn.navigation.ground.GroundHost;
import rgn.geometry.PlacementRotation;
import rgn.navigation.volume.VolumeHost.Classifier;

/** Typed domain planning and session opening; implementations use the shared native kernel. */
public interface MixedPlanner {
    /** Use the canonical shared library and one stateless native implementation. */
    static MixedPlanner load(Path path) throws IOException {
        NativeLibrary.load(path);
        return new BoundMixedPlanner();
    }

    /** The host validates every phase in world coordinates. Only classification is Volume-local. */
    public NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier);

    /** Rotate Volume-local axes into the world frame while preserving the region's origin. */
    public NavigationPlan open(MixedRequest request, GroundHost host, Classifier classifier,
                               PlacementRotation frame);

    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
                                            Classifier classifier,
                                            PlanSmoothing.Settings smoothing);

    public NavigationPlan openWithSmoothing(MixedRequest request, GroundHost host,
                                            Classifier classifier, PlacementRotation frame,
                                            PlanSmoothing.Settings smoothing);
}
