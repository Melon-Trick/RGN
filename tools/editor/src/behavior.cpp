#include <beyond_the_stars/navigation/foundation/math_constants.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <bts_editor/behavior.h>

namespace bts_editor {
using beyond_the_stars::Vec3;
bool Behavior::valid() const {
    return kind >= BehaviorKind::once && kind < BehaviorKind::count && points.size() <= 256
           && center.finite() && std::isfinite(radius) && radius > .01F && radius <= 100000
           && std::isfinite(pauseSeconds) && pauseSeconds >= 0 && pauseSeconds <= 3600
           && samples >= 3 && samples <= 128 && cycles >= 0 && cycles <= 100000
           && std::all_of(points.begin(), points.end(), [](Vec3 point) { return point.finite(); });
}
bool Behavior::repeats() const {
    return kind != BehaviorKind::once && kind != BehaviorKind::idle;
}
std::vector<Vec3> behaviorTargets(const Behavior& behavior, Vec3 start, Vec3 goal) {
    if (!behavior.valid() || !start.finite() || !goal.finite())
        throw std::runtime_error("Comportement invalide");
    if (behavior.kind == BehaviorKind::idle)
        return {};
    if (behavior.kind == BehaviorKind::once)
        return {goal};
    if (behavior.kind == BehaviorKind::pingPong)
        return {goal, start};
    if (behavior.kind == BehaviorKind::circle) {
        std::vector<Vec3> result;
        for (int i = 1; i <= behavior.samples; ++i) {
            const float angle = beyond_the_stars::math::tau * static_cast<float>(i)
                                / static_cast<float>(behavior.samples)
                                * (behavior.clockwise ? -1.F : 1.F);
            result.push_back(
                behavior.center
                + Vec3{std::cos(angle) * behavior.radius, std::sin(angle) * behavior.radius, 0});
        }
        return result;
    }
    auto result = behavior.points.empty() ? std::vector<Vec3>{goal} : behavior.points;
    if (behavior.kind == BehaviorKind::patrol) {
        for (std::size_t i = result.size() - 1; i > 0; --i)
            result.push_back(result[i - 1]);
    }
    result.push_back(start);
    return result;
}
} // namespace bts_editor
