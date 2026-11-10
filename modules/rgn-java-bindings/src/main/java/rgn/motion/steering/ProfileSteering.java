// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.motion.steering;

import rgn.navigation.configuration.NavigationSections.Avoidance;
import rgn.navigation.profile.NavigationProfile;

/** Profile settings and shared recipe; current observations remain per physical request. */
public interface ProfileSteering {
    ProfileSteering recipe(SteeringRecipe value);
    ProfileSteering program(SteeringProgram value);
    ProfileSteering avoidance(Avoidance value);
    NavigationProfile.Builder end();
}
