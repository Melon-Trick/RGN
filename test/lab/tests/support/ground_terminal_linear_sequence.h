#pragma once

#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>

#include "../../src/physics/command_sequence.h"
#include "../../src/physics/velocity_control_map.h"
#include "ground_terminal_sequence.h"

namespace rgn::test_lab::test::ground {
// Private request family, NOT a jerk/acceleration or contact certificate.
// Reuse the existing explicit coefficients, validity and value ownership. Only
// the approach requests interpolate linearly to the supplied resting request;
// counts, interval, search control and whole-physics hard gates stay unchanged.
// A single approach sample retains its requested value (no interpolation span).
// For D=7 fields: O(D) validation/map/copies, O(1) scalar interpolation, O(D)
// owned value storage and no own allocation or borrowed callback/World. Backend,
// callbacks, allocation/reclamation and diagnostics keep their costs. No CPU gain.
class LinearVelocitySequence final {
public:
    explicit LinearVelocitySequence(PhysicsVelocitySequence value) : value_(value) {}
    LinearVelocitySequence(physics_detail::VelocityControlMap map,
                           NavigationMotionControl approach,
                           Vec3 restingRequest,
                           std::size_t approachSteps,
                           std::size_t restingSteps,
                           float interval)
        : value_{map, approach, restingRequest, approachSteps, restingSteps, interval} {}
    [[nodiscard]] bool valid() const noexcept {
        return value_.valid();
    }
    [[nodiscard]] NavigationMotionControl control() const noexcept {
        return value_.control();
    }
    [[nodiscard]] LinearVelocitySequence
    withControl(NavigationMotionControl control) const noexcept {
        auto result = *this;
        result.value_ = value_.withControl(control);
        return result;
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return value_.size();
    }
    [[nodiscard]] float interval() const noexcept {
        return value_.interval();
    }
    [[nodiscard]] Vec3 at(std::size_t index) const noexcept {
        if (index >= value_.approachSteps || value_.approachSteps == 1)
            return value_.at(index);
        if (index + 1 == value_.approachSteps)
            return value_.restingRequest;
        const float fraction = float(index) / float(value_.approachSteps - 1);
        return value_.at(0) * (1 - fraction) + value_.restingRequest * fraction;
    }

private:
    PhysicsVelocitySequence value_;
};
static_assert(physics_detail::PhysicsControlSequence<LinearVelocitySequence>);
} // namespace rgn::test_lab::test::ground
