// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.regional;

import rgn.geometry.Vec3;
import rgn.navigation.regional.RegionalRefinement.WindowLimits;
import rgn.support.Revision;

/** Physical configuration and window grant for a selected regional step. */
public sealed interface RegionalRefinementInput
    permits RegionalRefinement, RegionalRefinement.Profiled {
    Revision world();
    Revision window();
    Vec3 gravity();
    WindowLimits windowLimits();
}
