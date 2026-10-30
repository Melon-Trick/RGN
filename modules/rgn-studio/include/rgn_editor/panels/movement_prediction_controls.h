#pragma once

#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/movement_preparation.h>

#include <optional>
#include <vector>

namespace rgn_editor {
[[nodiscard]] const char* movementPreparationStatusName(rgn::MovementPreparationStatus) noexcept;
/// Edit an explicit ordered grant; no implicit selection or default order.
bool drawMovementPredictionGrants(std::optional<std::vector<rgn::MovementPredictionMode>>& modes);
} // namespace rgn_editor
