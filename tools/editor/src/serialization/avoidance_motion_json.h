#pragma once
#include <rgn/motion/avoidance/avoidance_motion.h>

#include <stdexcept>

#include <nlohmann/json.hpp>
namespace rgn_editor {
inline nlohmann::json avoidanceMotionJson(const rgn::AvoidanceMotionSettings& value) {
    return {{"algorithm", static_cast<unsigned>(value.algorithm)},
            {"maximumIterations", value.maximumIterations}};
}
inline void readAvoidanceMotion(const nlohmann::json& value, rgn::AvoidanceMotionSettings& target) {
    const auto algorithm = value.value("algorithm", static_cast<unsigned>(target.algorithm));
    const auto iterations = value.value("maximumIterations", target.maximumIterations);
    if (algorithm > 1 || !iterations)
        throw std::invalid_argument("invalid physical avoidance policy");
    target.strategy(static_cast<rgn::AvoidanceMotionAlgorithm>(algorithm)).iterations(iterations);
}
} // namespace rgn_editor
