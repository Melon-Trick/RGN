#pragma once

#include <rgn/motion/control/navigation_reservation_recovery.h>
#include <rgn/planning/coordination/navigation_formation.h>

namespace rgn {
/// Proposed matching plus its physical publication outcome. Assignment agent IDs are one-based
/// indices in the supplied observation group; slot identities belong to the requested layout.
/// A successful placement alone never certifies execution: admission must succeed too.
struct NavigationFormationExecution {
    NavigationFormationResult placement;
    NavigationReservationRecovery admission;
};
} // namespace rgn
