#pragma once

#include <rgn/motion/control/stationary_cohort_preparation.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include <rgn_editor/coordination/reservations/actor_continuation.h>

namespace rgn_editor {
/// Persisted permission, never an automatic retry or a startup execution mode.
/// Required zero ceilings and absent modes are ungranted structural states. Other
/// omitted values come from the native forecast/continuation owning defaults.
/// The saved grant has origin zero; one explicit invocation binds it to the
/// current host clock. Its timestep must match that host, without substitution.
/// Execution controls bound preparation AND the retained continuation cumulatively.
struct StationaryCohortPolicy {
    rgn::StationaryCohortGrant grant;
    std::optional<std::vector<rgn::MovementPredictionMode>> modes;
    ActorContinuationPolicy execution;

    [[nodiscard]] bool valid() const noexcept {
        return execution.valid() && grant.forecast.valid() && !grant.forecast.braking
               && grant.forecast.centerOffset == rgn::Vec3{} && grant.forecast.startSeconds == 0
               && std::isfinite(grant.trackingMargin) && grant.trackingMargin >= 0
               && (!modes
                   || (!modes->empty()
                       && std::ranges::all_of(*modes, rgn::validMovementPredictionMode)));
    }
    [[nodiscard]] bool ready() const noexcept {
        return valid() && execution.enabled && execution.maximumWorkspaceBytes
               && grant.maximumBodies && grant.maximumOrders && grant.maximumCertificateChecks
               && modes.has_value();
    }
};
} // namespace rgn_editor
