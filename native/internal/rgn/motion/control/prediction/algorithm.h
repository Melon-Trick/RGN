#pragma once
#include <rgn/motion/control/movement_controller.h>

#include <cstddef>

namespace rgn::motion_detail {
class TrackingPreviewWorkspace;
}
namespace rgn::prediction_detail {
/// Synchronous borrowed physical-step port. Both callbacks use the SAME controller,
/// dynamics, rounded integration and retained swept oracle. They may throw; neither
/// callback nor implementation may retain context or replace/reenter the controller.
using Step = MovementCommand (*)(MovementController&, const MovementState&, float);
struct Context {
    MovementController& controller;
    const MovementState& observation;
    const MovementCommand& candidate;
    float timeStep;
    std::size_t maximumSteps;
    Step trackingStep, brakingStep;
    motion_detail::TrackingPreviewWorkspace* workspace;
};
/// Candidate is already certified. Caller owns rollback of mutable tracking state,
/// including on exceptions; callback side effects/debits are NEVER rolled back.
/// Requires a valid observation/candidate, positive finite timeStep, maximumSteps
/// at least one, non-null step ports and immutable support throughout the borrow.
/// Certifies at most maximumSteps INCLUDING candidate. No output is published and
/// no command/path array is allocated. Returning true certifies only this prefix.
using Certificate = bool (*)(const Context&);
struct Algorithm {
    Certificate permits;
    bool certifyRecoveries;
    bool supportsDriven;
};
[[nodiscard]] const Algorithm* algorithm(MovementPredictionMode mode) noexcept;
[[nodiscard]] bool tracking(const Context&);
[[nodiscard]] bool brakingPrefix(const Context&);
} // namespace rgn::prediction_detail
