#pragma once

#include <rgn/motion/control/movement_prediction_mode.h>

#include <array>
#include <utility>

namespace rgn_editor {
/// Consumer names keyed by public native identities; no algorithm or default order.
/// Actor selection and explicit guidance grants share this one UI catalogue.
/// Labels are immutable null-terminated literals, suitable for the ImGui C API.
inline constexpr std::array movementPredictionOptions{
    std::pair{rgn::MovementPredictionMode::tracking, "Suivi reactif"},
    std::pair{rgn::MovementPredictionMode::brakingPrefix, "Prefixe de freinage"}};
[[nodiscard]] inline const char* movementPredictionName(rgn::MovementPredictionMode mode) noexcept {
    for (const auto& [value, name] : movementPredictionOptions)
        if (value == mode)
            return name;
    return "Inconnu";
}
} // namespace rgn_editor
