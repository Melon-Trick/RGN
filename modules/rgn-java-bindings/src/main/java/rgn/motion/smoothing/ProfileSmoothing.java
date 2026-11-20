// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.smoothing;

import rgn.motion.smoothing.PlanSmoothing.Strategy;
import rgn.navigation.profile.NavigationProfile;

/** Ordered native passes; duplicate keys are intentional and no physics is bypassed. */
public interface ProfileSmoothing {
    ProfileSmoothing then(String key);
    ProfileSmoothing then(Strategy strategy);

    /** Append the default adaptive pass. */
    default ProfileSmoothing mode() {
        return mode(SmoothingMode.OPTIMAL);
    }

    default ProfileSmoothing mode(SmoothingMode value) {
        return then(switch (value) {
            case OPTIMAL -> Strategy.ADAPTIVE_OPTIMAL;
            case COMFORTABLE -> Strategy.ADAPTIVE_COMFORT;
            case BALANCED -> Strategy.ADAPTIVE_BALANCED;
        });
    }

    NavigationProfile.Builder end();
}
