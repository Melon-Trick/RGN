#include <beyond_the_stars/motion/constraints/velocity_projection_internal.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "beyond_the_stars/motion/constraints/velocity_projection.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::motion_detail::projection_detail {
VelocityProjectionResult dykstra(Vec3 preferred,
                                 std::span<const VelocityBall> balls,
                                 std::span<const VelocityHalfSpace> planes,
                                 const VelocityProjectionSettings& settings) {
    VelocityProjectionResult out;
    const auto count = balls.size() + planes.size();
    std::array<D3, 32> stack;
    std::vector<D3> heap;
    if (count > stack.size())
        heap.resize(count);
    std::span<D3> corrections =
        count <= stack.size() ? std::span<D3>(stack).first(count) : std::span<D3>(heap);
    D3 value(preferred);
    for (std::size_t pass = 0; pass < settings.maximumIterations; ++pass) {
        std::size_t index{};
        for (const auto& ball : balls) {
            const auto original = value + corrections[index];
            value = projectBall(original, ball, settings.inwardMargin);
            corrections[index++] = original - value;
        }
        for (const auto& plane : planes) {
            const auto original = value + corrections[index];
            value = projectPlane(original, plane, settings.inwardMargin);
            corrections[index++] = original - value;
        }
        out.iterations = pass + 1;
        const auto candidate = value.value();
        if (permitsVelocity(candidate, balls, planes)) {
            out.status = VelocityProjectionStatus::success;
            out.velocity = candidate;
            // Stop once a representable feasible velocity is found. Further optimization must
            // never replace an admissible bounded result with an uncertified approximation.
            return out;
        }
        if (!std::isfinite(value.length()))
            break;
    }
    out.status = VelocityProjectionStatus::exhausted;
    return out;
}
} // namespace beyond_the_stars::motion_detail::projection_detail
