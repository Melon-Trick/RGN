#pragma once

#include <rgn/motion/control/movement_controller.h>

#include <bit>
#include <cstdint>

namespace rgn::motion_detail {
/// Exact binary32 identity of immutable observations, not geometric equivalence
/// or validity. Signed zeros and NaN payloads remain distinct. Used by prepared
/// occupancy identity and by an isolated rollout's reusable reactive prefix.
/// A bounded number of scalar fields gives O(1) time/auxiliary storage, without
/// allocation, callbacks or ownership changes. Linear-motion equivalence used
/// by admission has different semantics and deliberately remains separate.
[[nodiscard]] inline bool identicalFloat(float a, float b) noexcept {
    return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b);
}
[[nodiscard]] inline bool identicalVector(Vec3 a, Vec3 b) noexcept {
    return identicalFloat(a.x, b.x) && identicalFloat(a.y, b.y) && identicalFloat(a.z, b.z);
}
[[nodiscard]] inline bool identicalMovementState(const MovementState& a,
                                                 const MovementState& b) noexcept {
    return identicalVector(a.position, b.position) && identicalVector(a.velocity, b.velocity)
           && identicalVector(a.acceleration, b.acceleration)
           && identicalVector(a.forward, b.forward) && identicalVector(a.up, b.up)
           && a.support == b.support;
}
} // namespace rgn::motion_detail
