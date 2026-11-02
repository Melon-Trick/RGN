#pragma once
#include <rgn/engine/session/execution/service_completion.h>
#include <rgn/engine/session/execution/step_context.h>
#include <rgn/engine/session/navigation_service.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/planning/coordination/navigation_reservations.h>
#include <rgn/planning/core/navigation_domain_route.h>

#include <optional>

namespace rgn {
/// Follows the admitted route using existing movement/model/reservation contracts.
/// Rejection preserves occupied reservations; departure is admitted only after
/// the active segment's physical stop and current route have been checked.
struct NavigationService::Implementation::MovementStep {
    StepContext& step;
    [[nodiscard]] NavigationServiceOutput advance();
    static void completeDestination(Agent& target);
    [[nodiscard]] static engine_detail::ServiceCompletionStatus
    admitCompletion(Implementation& service,
                    const Agent& target,
                    const engine_detail::ServiceCompletionEvidence& evidence,
                    const NavigationDrivenState& observed,
                    std::optional<NavigationReservationConflict>& reservation);

private:
    [[nodiscard]] bool admitRoute();
    [[nodiscard]] MovementCommand computeMovement();
    void rejectMovement();
    [[nodiscard]] NavigationServiceOutput finishSegment(MovementCommand movement);
    [[nodiscard]] NavigationServiceOutput beginTransition(const TransitionTraversal& transition,
                                                          MovementCommand movement);
};
} // namespace rgn
