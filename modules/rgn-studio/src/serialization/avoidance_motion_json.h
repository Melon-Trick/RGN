#pragma once
#include <rgn/motion/avoidance/avoidance_motion.h>

#include <stdexcept>

#include <nlohmann/json.hpp>

#include "keys/avoidance_motion_keys.h"

namespace rgn_editor {
namespace avoidance_motion_fields = rgn_editor::serialization_keys::avoidance_motion;
} // namespace rgn_editor

namespace rgn_editor {
inline nlohmann::json avoidanceMotionJson(const rgn::AvoidanceMotionSettings& value) {
    return {{avoidance_motion_fields::algorithm, static_cast<unsigned>(value.algorithm)},
            {avoidance_motion_fields::maximumIterations, value.maximumIterations}};
}
inline void readAvoidanceMotion(const nlohmann::json& value, rgn::AvoidanceMotionSettings& target) {
    const auto algorithm =
        value.value(avoidance_motion_fields::algorithm, static_cast<unsigned>(target.algorithm));
    const auto iterations =
        value.value(avoidance_motion_fields::maximumIterations, target.maximumIterations);
    if (algorithm > 1 || !iterations)
        throw std::invalid_argument("invalid physical avoidance policy");
    target.strategy(static_cast<rgn::AvoidanceMotionAlgorithm>(algorithm)).iterations(iterations);
}
} // namespace rgn_editor
