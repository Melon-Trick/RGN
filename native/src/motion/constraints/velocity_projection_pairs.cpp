#include <beyond_the_stars/motion/constraints/velocity_projection_internal.h>

#include <cmath>
#include <cstddef>
#include <span>

#include "beyond_the_stars/motion/constraints/velocity_projection.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
namespace beyond_the_stars::motion_detail::projection_detail {
VelocityProjectionResult alternatingPairs(Vec3 preferred,
                                          std::span<const VelocityBall> balls,
                                          std::span<const VelocityHalfSpace> planes,
                                          const VelocityProjectionSettings& settings) {
    VelocityProjectionResult out;
    D3 value(preferred);
    for (std::size_t pass = 0; pass < settings.maximumIterations; ++pass) {
        const auto previous = value;
        for (const auto& ball : balls)
            value = projectBall(value, ball, settings.inwardMargin);
        for (std::size_t k = 0; k < planes.size(); k += 2) {
            const auto& plane = planes[k];
            const auto original = value;
            const D3 normal(plane.normal);
            const auto norm = normal.length();
            const double minimum =
                plane.minimum + (plane.tighten ? settings.inwardMargin * norm : 0.);
            const auto a = normal.dot(normal);
            const auto first = minimum - normal.dot(original);
            value = first > 0 ? original + normal * (first / a) : original;
            if (k + 1 < planes.size()) {
                const auto& second = planes[k + 1];
                const D3 n(second.normal);
                const auto length = n.length();
                const auto bound =
                    second.minimum + (second.tighten ? settings.inwardMargin * length : 0.);
                const auto b = normal.dot(n), c = n.dot(n);
                const auto miss = bound - n.dot(original);
                if (n.dot(value) < bound) {
                    const auto projected = miss > 0 ? original + n * (miss / c) : original;
                    if (normal.dot(projected) >= minimum)
                        value = projected;
                    else {
                        const auto determinant = a * c - b * b;
                        if (determinant > 1e-14 * a * c)
                            value = original + normal * ((first * c - miss * b) / determinant)
                                    + n * ((miss * a - first * b) / determinant);
                        else
                            value = value + n * ((bound - n.dot(value)) / c);
                    }
                }
            }
        }
        out.iterations = pass + 1;
        const auto candidate = value.value();
        // On exhaustion this remains diagnostic only; callers must certify it independently.
        out.velocity = candidate;
        if (permitsVelocity(candidate, balls, planes)) {
            out.status = VelocityProjectionStatus::success;
            out.velocity = candidate;
            // Stop once a representable feasible velocity is found. Further optimization must
            // never replace an admissible bounded result with an uncertified approximation.
            return out;
        }
        // A complete deterministic sweep at the same double point will repeat
        // forever. Preserve the remaining caller budget for another candidate;
        // this is exhaustion of this search, never a proof of infeasibility.
        if (!std::isfinite(value.length())
            || (value.x == previous.x && value.y == previous.y && value.z == previous.z))
            break;
    }
    out.status = VelocityProjectionStatus::exhausted;
    return out;
}
} // namespace beyond_the_stars::motion_detail::projection_detail
