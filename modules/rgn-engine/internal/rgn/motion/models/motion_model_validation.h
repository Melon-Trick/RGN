#pragma once

#include <rgn/motion/models/navigation_motion_model.h>

namespace rgn::motion_detail {
/// Shared request validation for built-in models, plugin adapters and the C boundary.
[[nodiscard]] bool validMotionRequest(const NavigationMotionState&,
                                      const NavigationMotionControl&,
                                      const NavigationMotionEnvironment&,
                                      float deltaTime) noexcept;
/// Rejects overflow or invalid host output before a caller can publish the state.
void requireValidMotionStep(const NavigationMotionStep&);
} // namespace rgn::motion_detail
