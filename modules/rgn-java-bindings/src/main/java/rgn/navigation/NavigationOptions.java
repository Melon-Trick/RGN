// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation;

import rgn.motion.following.PathFollowing;
import rgn.motion.smoothing.PlanSmoothing;

/** Input sections borrowed during opening and resolved by the Ground or Volume owner. */
public record
    NavigationOptions(PlanSmoothing.Settings smoothing, PathFollowing.Settings following) {}
