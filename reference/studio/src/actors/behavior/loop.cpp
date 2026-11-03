#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>

#include "generator.h"
#include "waypoint_targets.h"

namespace rgn_editor::behavior_detail {
std::vector<Vec3> loop(const Behavior& behavior, Vec3 start, Vec3 goal) {
    auto result = outboundTargets(behavior, goal);
    result.push_back(start);
    return result;
}
} // namespace rgn_editor::behavior_detail
