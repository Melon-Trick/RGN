#pragma once
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>

#include <stdexcept>

#include <nlohmann/json.hpp>
namespace bts_editor {
inline nlohmann::json avoidanceMotionJson(const beyond_the_stars::AvoidanceMotionSettings& value) {
    return {{"algorithm", static_cast<unsigned>(value.algorithm)},
            {"maximumIterations", value.maximumIterations}};
}
inline void readAvoidanceMotion(const nlohmann::json& value,
                                beyond_the_stars::AvoidanceMotionSettings& target) {
    const auto algorithm = value.value("algorithm", static_cast<unsigned>(target.algorithm));
    const auto iterations = value.value("maximumIterations", target.maximumIterations);
    if (algorithm > 1 || !iterations)
        throw std::invalid_argument("invalid physical avoidance policy");
    target.strategy(static_cast<beyond_the_stars::AvoidanceMotionAlgorithm>(algorithm))
        .iterations(iterations);
}
} // namespace bts_editor
