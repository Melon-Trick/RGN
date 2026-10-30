#pragma once
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cmath>
namespace rgn::motion_detail::built_in {
// Shared, unchanged arithmetic for the built-in model implementations. The
// finite fold checks K scalar settings in O(K) time/O(1) auxiliary storage;
// each built-in has a fixed K. Unit clamping and state accumulation are O(1)
// at fixed dimension three, with no allocation, callback or retained storage.
// Transform integration keeps its own math contract/cost. This extraction adds
// no physical tuning or guarantee; callers still validate complete requests and
// outputs before publication. Keep operation order for floating-point parity.
template <typename... Values>
bool finite(Values... values) {
    return (std::isfinite(values) && ...);
}
inline float clamp01(float value) {
    return std::clamp(value, 0.0F, 1.0F);
}
inline NavigationMotionState integrate(NavigationMotionState state,
                                       Vec3 acceleration,
                                       Vec3 angularAcceleration,
                                       float deltaTime) {
    state.linearVelocity += acceleration * deltaTime;
    state.angularVelocity += angularAcceleration * deltaTime;
    state.transform =
        state.transform.integrated(state.linearVelocity, state.angularVelocity, deltaTime);
    return state;
}
} // namespace rgn::motion_detail::built_in
