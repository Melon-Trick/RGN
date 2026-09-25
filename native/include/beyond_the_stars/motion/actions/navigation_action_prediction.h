#pragma once
#include <beyond_the_stars/motion/actions/navigation_action_system.h>
#include <beyond_the_stars/motion/control/movement_controller.h>

#include <functional>
#include <optional>
namespace beyond_the_stars {
/// Pure action prediction, including the host's collision/contact policy. No live body changes.
struct NavigationActionPrediction {
    MovementState state;
    bool complete{};
};
/// Called before the isolated action clock advances. Return no value when the swept body or
/// action cannot be predicted. Completion is acknowledged on the next observed landing tick.
/// During Engine recovery the operation lock is held: do not reenter that Engine, mutate the
/// world/table, or advance a live executor. Prediction may be repeated before admission.
using NavigationActionPredictor = std::function<std::optional<NavigationActionPrediction>(
    const NavigationPendingAction&, const MovementState&, float)>;
} // namespace beyond_the_stars
