#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/prediction/algorithm.h>
#include <rgn/motion/control/prediction/prefix.h>
#include <rgn/motion/control/schedule/tracking_preview_workspace.h>

namespace rgn::prediction_detail {
bool brakingPrefix(const Context& context) {
    // The next real command need not equal a speculative braking step, so the
    // tracking-prefix reuse contract is inapplicable. Never reuse its tail here.
    if (context.workspace)
        context.workspace->invalidate();
    Prefix prefix{context.observation, false};
    motion_detail::applyCommand(prefix.state, context.candidate, context.timeStep);
    prefix.terminal = resting(prefix.state);
    return finishPrefix(
        context,
        prefix,
        1,
        context.brakingStep,
        [](const MovementCommand&, const MovementState& state) { return resting(state); });
}
} // namespace rgn::prediction_detail
