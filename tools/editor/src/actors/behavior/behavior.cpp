#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include <bts_editor/actors/behavior/behavior.h>

#include "generator.h"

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
    const auto selected = behavior_detail::generator(behavior.kind);
    if (!selected)
        throw std::runtime_error("Comportement non enregistre");
    return selected(behavior, start, goal);
}
} // namespace bts_editor
