#pragma once

#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <cstddef>
#include <limits>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/motion_driver_rollout.h"

namespace rgn::test_lab::test::ground {
// Existing constant approach followed by the explicit resting request. All
// coefficients, durations and commands belong to the composing fixture; no
// settings/defaults are selected here. No physics, certificate or live authority.
// For D=7 actuator fields: validation/mapping and value copies use O(D) scalar
// time/storage; size/interval use O(1). No own allocation or retained callback.
// Provider/backend/callback/allocation/reclamation costs remain separate. This
// is an extraction of the original representation, not an optimization.
struct PhysicsVelocitySequence {
    physics_detail::VelocityControlMap map;
    NavigationMotionControl approach;
    Vec3 restingRequest;
    std::size_t approachSteps;
    std::size_t restingSteps;
    float stepInterval;

    [[nodiscard]] bool valid() const noexcept {
        return map.valid() && approach.valid() && restingRequest.finite()
               && std::isfinite(stepInterval) && stepInterval > 0 && approachSteps != 0
               && restingSteps != 0
               && approachSteps <= std::numeric_limits<std::size_t>::max() - restingSteps;
    }
    [[nodiscard]] NavigationMotionControl control() const noexcept {
        return approach;
    }
    [[nodiscard]] PhysicsVelocitySequence
    withControl(NavigationMotionControl value) const noexcept {
        auto result = *this;
        result.approach = value;
        return result;
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return approachSteps + restingSteps;
    }
    [[nodiscard]] float interval() const noexcept {
        return stepInterval;
    }
    [[nodiscard]] Vec3 at(std::size_t index) const noexcept {
        return index < approachSteps ? map.request(approach) : restingRequest;
    }
};
static_assert(physics_detail::PhysicsControlSequence<PhysicsVelocitySequence>);
} // namespace rgn::test_lab::test::ground
