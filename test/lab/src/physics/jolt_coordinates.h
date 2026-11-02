#pragma once

#include <rgn/navigation/foundation/navigation_types.h>

// Jolt's prelude precedes narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Math/Real.h>
#include <Jolt/Math/Vec3.h>

namespace rgn::test_lab::physics_detail {
// Lab's existing Z-up <-> Jolt Y-up basis, with the original binary32 casts.
// Pure fixed-dimension conversions: O(1) time/stack, no allocation or authority.
[[nodiscard]] inline JPH::RVec3 toPhysics(Vec3 value) noexcept {
    return {value.x, value.z, value.y};
}
[[nodiscard]] inline JPH::Vec3 toPhysicsVector(Vec3 value) noexcept {
    return {value.x, value.z, value.y};
}
[[nodiscard]] inline Vec3 fromPhysicsVector(JPH::Vec3Arg value) noexcept {
    return {value.GetX(), value.GetZ(), value.GetY()};
}
[[nodiscard]] inline Vec3 fromPhysics(JPH::RVec3Arg value) noexcept {
    return {static_cast<float>(value.GetX()),
            static_cast<float>(value.GetZ()),
            static_cast<float>(value.GetY())};
}
} // namespace rgn::test_lab::physics_detail
