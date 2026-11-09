// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.smoothing;

import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.navigation.profile.NavigationProfile;

/** Ordered native passes; duplicate keys are intentional and no physics is bypassed. */
public interface ProfileSmoothing {
    ProfileSmoothing then(String key);
    ProfileSmoothing then(Strategy strategy);
    NavigationProfile.Builder end();
}
