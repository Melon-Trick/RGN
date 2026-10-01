#pragma once
#include <beyond_the_stars/motion/control/moving_formation_work.h>

namespace beyond_the_stars::moving_formation_detail {
// Fit an adaptive layout on its retained per-member supports without changing slot identities,
// spacing or orientation. Existing supported layouts are unchanged. Only endpoint occupancy is
// established here; deformation and timed execution must still certify every swept movement.
// The bounded longitudinal search uses the shared Work quota and throws on failure. Rigid
// formations retain their exact frame placement. No partial layout is applied on refusal.
void fitLayoutSupport(Work&, const NavigationTransform&, float maximumRadius, Targets&);
} // namespace beyond_the_stars::moving_formation_detail
