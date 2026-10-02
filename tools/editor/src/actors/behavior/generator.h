#pragma once

#include <vector>

#include <rgn_editor/actors/behavior/behavior.h>

namespace rgn_editor::behavior_detail {
using rgn::Vec3;
/// Pure destination generation for an already validated behavior and endpoints.
/// Inputs are borrowed for this call; the result owns its points. No state/callbacks,
/// synchronization or world access. The facade propagates allocation failures.
using Generator = std::vector<Vec3> (*)(const Behavior&, Vec3, Vec3);
[[nodiscard]] Generator generator(BehaviorKind kind) noexcept;
std::vector<Vec3> once(const Behavior&, Vec3, Vec3);
std::vector<Vec3> pingPong(const Behavior&, Vec3, Vec3);
std::vector<Vec3> patrol(const Behavior&, Vec3, Vec3);
std::vector<Vec3> loop(const Behavior&, Vec3, Vec3);
std::vector<Vec3> circle(const Behavior&, Vec3, Vec3);
std::vector<Vec3> idle(const Behavior&, Vec3, Vec3);
} // namespace rgn_editor::behavior_detail
