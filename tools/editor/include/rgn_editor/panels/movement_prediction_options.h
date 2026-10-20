#pragma once

#include <rgn/motion/control/movement_prediction_mode.h>

#include <array>
#include <string_view>
#include <utility>

namespace rgn_editor {
/// Consumer names keyed by public native identities; no algorithm or default order.
/// Actor selection and explicit guidance grants share this one UI catalogue.
inline constexpr std::array movementPredictionOptions{
    std::pair{rgn::MovementPredictionMode::tracking, std::string_view{"Suivi reactif"}},
    std::pair{rgn::MovementPredictionMode::brakingPrefix, std::string_view{"Prefixe de freinage"}}};
[[nodiscard]] inline std::string_view
movementPredictionName(rgn::MovementPredictionMode mode) noexcept {
    for (const auto& [value, name] : movementPredictionOptions)
        if (value == mode)
            return name;
    return "Inconnu";
}
} // namespace rgn_editor
