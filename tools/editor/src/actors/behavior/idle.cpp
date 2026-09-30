#include <vector>

#include <bts_editor/actors/behavior/behavior.h>

#include "generator.h"

namespace bts_editor::behavior_detail {
std::vector<Vec3> idle(const Behavior&, Vec3, Vec3) {
    return {};
}
} // namespace bts_editor::behavior_detail
