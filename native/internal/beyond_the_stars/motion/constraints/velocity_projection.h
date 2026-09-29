#pragma once
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <span>
namespace beyond_the_stars::motion_detail {
struct VelocityBall {
    Vec3 center{};
    double radius{};
};
/// Accepted side is dot(normal,velocity)>=minimum. Normal need not be unit length.
struct VelocityHalfSpace {
    Vec3 normal{};
    double minimum{};
    bool tighten{true};
};
enum class VelocityProjectionStatus {
    success,
    invalidInput,
    exhausted
};
enum class VelocityProjectionAlgorithm {
    dykstra,
    alternatingPairs
};
struct VelocityProjectionSettings {
    std::size_t maximumIterations{512};
    double inwardMargin{};
    VelocityProjectionAlgorithm algorithm{VelocityProjectionAlgorithm::dykstra};
};
struct VelocityProjectionResult {
    VelocityProjectionStatus status{VelocityProjectionStatus::invalidInput};
    Vec3 velocity{};
    std::size_t iterations{};
};
/// Strict double evaluation of the original constraints at a representable float candidate.
[[nodiscard]] bool permitsVelocity(Vec3 velocity,
                                   std::span<const VelocityBall> balls,
                                   std::span<const VelocityHalfSpace> planes) noexcept;
/// Bounded projection shared by motion controllers and reciprocal avoidance.
/// Tightening reserves rounding space inside each original inequality; it never widens bounds.
/// Exhaustion means no candidate was certified within the work bound, not proof of infeasibility.
[[nodiscard]] VelocityProjectionResult
projectVelocity(Vec3 preferred,
                std::span<const VelocityBall> balls,
                std::span<const VelocityHalfSpace> planes,
                const VelocityProjectionSettings& settings = {});
} // namespace beyond_the_stars::motion_detail
