#pragma once

#include <rgn/motion/control/movement_prediction_mode.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include <nlohmann/json.hpp>

namespace rgn_editor {
inline nlohmann::json movementPredictionModesJson(
    const std::optional<std::vector<rgn::MovementPredictionMode>>& selected) {
    if (!selected)
        return nullptr;
    auto result = nlohmann::json::array();
    for (const auto mode : *selected)
        result.push_back(static_cast<std::int32_t>(mode));
    return result;
}
inline std::optional<std::vector<rgn::MovementPredictionMode>>
readMovementPredictionModes(const nlohmann::json& source) {
    if (source.is_null())
        return std::nullopt;
    if (!source.is_array() || source.empty())
        throw std::runtime_error("Les modes de prevision attendent une liste ordonnee non vide");
    std::vector<rgn::MovementPredictionMode> result;
    result.reserve(source.size());
    for (const auto& value : source) {
        if (!value.is_number_integer() || value < std::numeric_limits<std::int32_t>::min()
            || value > std::numeric_limits<std::int32_t>::max())
            throw std::runtime_error("Identite de prevision invalide");
        const auto mode = static_cast<rgn::MovementPredictionMode>(value.get<std::int32_t>());
        if (!rgn::validMovementPredictionMode(mode))
            throw std::runtime_error("Mode de prevision inconnu");
        result.push_back(mode);
    }
    return result;
}
} // namespace rgn_editor
