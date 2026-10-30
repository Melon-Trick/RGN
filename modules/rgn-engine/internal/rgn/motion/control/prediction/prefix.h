#pragma once
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/prediction/algorithm.h>

namespace rgn::prediction_detail {
struct Prefix {
    MovementState state;
    bool terminal;
};
inline bool resting(const MovementState& state) noexcept {
    return state.velocity == Vec3{} && state.acceleration == Vec3{};
}
/// Shared physical-prefix integration, not a second dynamics implementation.
/// N counts candidate plus speculative steps: O(N) kernel calls/O(1) stack, no
/// retained allocation. Each kernel's geometry, shaping/lattice, callbacks and
/// allocation/reclamation costs stay separate. First invalid command refuses;
/// exceptions propagate. Completion must describe a fixed point under the chosen
/// continuation, so terminal rest never spends the unused horizon on repeat holds.
template <class Terminal>
bool finishPrefix(const Context& context,
                  Prefix& prefix,
                  std::size_t first,
                  Step step,
                  const Terminal& terminal) {
    for (auto i = first; !prefix.terminal && i < context.maximumSteps; ++i) {
        const auto command = step(context.controller, prefix.state, context.timeStep);
        if (!command.valid)
            return false;
        motion_detail::applyCommand(prefix.state, command, context.timeStep);
        prefix.terminal = terminal(command, prefix.state);
    }
    return true;
}
} // namespace rgn::prediction_detail
