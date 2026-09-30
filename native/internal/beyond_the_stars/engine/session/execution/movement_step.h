#pragma once
#include <beyond_the_stars/engine/session/execution/step_context.h>

namespace beyond_the_stars {
/// Follows the admitted route using existing movement/model/reservation contracts.
/// Rejection preserves occupied reservations; departure is admitted only after
/// the active segment's physical stop and current route have been checked.
struct NavigationService::Implementation::MovementStep {
    StepContext& step;
    [[nodiscard]] NavigationServiceOutput advance();

private:
    [[nodiscard]] bool admitRoute();
    [[nodiscard]] MovementCommand computeMovement();
    void rejectMovement();
    [[nodiscard]] NavigationServiceOutput finishSegment(MovementCommand movement);
    [[nodiscard]] NavigationServiceOutput beginTransition(const TransitionTraversal& transition,
                                                          MovementCommand movement);
};
} // namespace beyond_the_stars
