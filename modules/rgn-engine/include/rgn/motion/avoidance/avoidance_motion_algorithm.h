#pragma once
#include <cstdint>
namespace rgn {
/// Collision-plane construction used with observed physical motion.
enum class AvoidanceMotionAlgorithm : std::uint32_t {
    orca = 0,
    reciprocalBraking = 1
};
} // namespace rgn
