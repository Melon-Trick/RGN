#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>

#include "generator.h"

namespace rgn_editor::behavior_detail {
std::vector<Vec3> pingPong(const Behavior&, Vec3 start, Vec3 goal) {
    return {goal, start};
}
} // namespace rgn_editor::behavior_detail
