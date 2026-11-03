#pragma once

#include "generator.h"

namespace rgn_editor::behavior_detail {
inline std::vector<Vec3> outboundTargets(const Behavior& behavior, Vec3 goal) {
    return behavior.points.empty() ? std::vector<Vec3>{goal} : behavior.points;
}
} // namespace rgn_editor::behavior_detail
