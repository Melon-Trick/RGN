#pragma once
#include <cstdint>

namespace rgn {
/// Finite ordinary-controller continuation. Neither policy simulates host avoidance,
/// contact or actions; an exhausted horizon is not a complete stopping certificate.
enum class MovementPredictionMode : std::int32_t {
    tracking = 0,
    brakingPrefix = 1,
};
/// Reject unknown identities without selecting a different implementation.
[[nodiscard]] bool validMovementPredictionMode(MovementPredictionMode mode) noexcept;
/// Full-state driven models currently support only the original tracking policy.
[[nodiscard]] bool movementPredictionSupportsDriven(MovementPredictionMode mode) noexcept;
} // namespace rgn
