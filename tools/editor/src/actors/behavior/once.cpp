#include <vector>

#include <bts_editor/actors/behavior/behavior.h>

#include "generator.h"

namespace bts_editor::behavior_detail {
std::vector<Vec3> once(const Behavior&, Vec3, Vec3 goal) {
    return {goal};
}
} // namespace bts_editor::behavior_detail
