#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/prediction/algorithm.h>
#include <rgn/motion/control/prediction/prefix.h>
#include <rgn/motion/control/schedule/tracking_preview_workspace.h>

#include <cstddef>

namespace rgn::prediction_detail {
bool tracking(const Context& context) {
    Prefix prefix{context.observation, false};
    motion_detail::applyCommand(prefix.state, context.candidate, context.timeStep);
    const auto expected = prefix.state;
    const auto terminal = [](const MovementCommand& command, const MovementState& state) {
        return command.reachedPathEnd && resting(state);
    };
    prefix.terminal = terminal(context.candidate, prefix.state);
    std::size_t first = 1;
    if (context.workspace && context.workspace->restoreTail(prefix.state, prefix.terminal))
        first = context.maximumSteps - 1;
    // With S uninterrupted observations and horizon N, slide the previously
    // certified tracking prefix and append one tail step: O(S+N) kernel calls
    // instead of O(SN), O(1) temporary state. Invalidations retain worst-case O(SN).
    // Requires bit-identical expected observations, fixed route/mode/dt and stable
    // support; never refunds callback credits. Output storage, each kernel's costs
    // and eventual reclamation remain separate. Evidence: ground-prediction-gate-20261020.
    if (!finishPrefix(context, prefix, first, context.trackingStep, terminal))
        return false;
    if (context.workspace && context.maximumSteps > 1)
        context.workspace->remember(expected, prefix.state, prefix.terminal);
    return true;
}
} // namespace rgn::prediction_detail
