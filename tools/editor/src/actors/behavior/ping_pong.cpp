#include <vector>

#include <bts_editor/actors/behavior/behavior.h>

#include "generator.h"

namespace bts_editor::behavior_detail {
std::vector<Vec3> pingPong(const Behavior&, Vec3 start, Vec3 goal) {
    return {goal, start};
}
} // namespace bts_editor::behavior_detail
