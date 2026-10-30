#pragma once
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>

#include <stdexcept>

namespace rgn::test {
// Borrow the controller's retained plan until its next mutation. Missing fixture
// setup fails explicitly rather than dereferencing a nullable observer.
inline const MotionPlan& requiredMotionPlan(const MovementController& controller) {
    const auto* plan = controller.motionPlan();
    if (!plan)
        throw std::runtime_error("test fixture requires a motion plan");
    return *plan;
}
} // namespace rgn::test
