#include <cstddef>
#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>

#include "generator.h"
#include "waypoint_targets.h"

namespace rgn_editor::behavior_detail {
std::vector<Vec3> patrol(const Behavior& behavior, Vec3 start, Vec3 goal) {
    auto result = outboundTargets(behavior, goal);
    for (std::size_t i = result.size() - 1; i > 0; --i)
        result.push_back(result[i - 1]);
    result.push_back(start);
    return result;
}
} // namespace rgn_editor::behavior_detail
