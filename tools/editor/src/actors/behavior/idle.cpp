#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>

#include "generator.h"

namespace rgn_editor::behavior_detail {
std::vector<Vec3> idle(const Behavior&, Vec3, Vec3) {
    return {};
}
} // namespace rgn_editor::behavior_detail
