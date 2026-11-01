#pragma once

#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <cmath>
#include <cstddef>

#include "../../src/physics/command_sequence.h"
#include "ground_terminal_sequence.h"

namespace rgn::test_lab::test::ground {
// Private command-value proposal, never a prediction or dynamic certificate.
// Hermite velocity starts at the captured velocity/acceleration and ends at the
// explicit rest request with zero derivative. A normalized quartic interior
// adjustment preserves those four endpoint conditions: 16*s^2*(1-s)^2 has unit
// peak at s=1/2 and zero value/first derivative at both ends. Those coefficients
// are polynomial identities, not behavior settings. Control scales come from
// the supplied map; count/interval are supplied explicitly by composition.
// at(i) samples the end of interval i, with the final approach request exact.
// Actual forces, rounding, gravity, contact, sleep, acceleration/jerk and support
// can invalidate this profile; complete physical certification remains required.
// For D=7 controls/K=3 axes: O(D+K) map/arithmetic/value storage, no own heap,
// callbacks, source references or authority. Backend/replay/allocation/diagnostic
// and reclamation costs remain separate. No optimality or performance claim.
struct ClampedVelocitySequence {
    PhysicsVelocitySequence value;
    Vec3 sourceVelocity;
    Vec3 sourceAcceleration;

    [[nodiscard]] bool valid() const noexcept {
        return value.valid() && sourceVelocity.finite() && sourceAcceleration.finite()
               && std::isfinite(float(value.approachSteps) * value.stepInterval);
    }
    [[nodiscard]] NavigationMotionControl control() const noexcept {
        return value.control();
    }
    [[nodiscard]] ClampedVelocitySequence
    withControl(NavigationMotionControl control) const noexcept {
        return {value.withControl(control), sourceVelocity, sourceAcceleration};
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return value.size();
    }
    [[nodiscard]] float interval() const noexcept {
        return value.interval();
    }
    [[nodiscard]] Vec3 at(std::size_t index) const noexcept {
        if (index >= value.approachSteps - 1)
            return value.restingRequest;
        const float s = float(index + 1) / float(value.approachSteps);
        const float q = 1 - s;
        const float duration = float(value.approachSteps) * value.stepInterval;
        return value.restingRequest
               + ((sourceVelocity - value.restingRequest) * (1 + 2 * s)
                  + sourceAcceleration * (duration * s)
                  + value.map.request(value.approach) * (16 * s * s))
                     * (q * q);
    }
};
static_assert(physics_detail::PhysicsControlSequence<ClampedVelocitySequence>);
// Pure factory selected by the composing host. No source/settings borrow or
// physics claim: the sequence remains a proposal until whole-replay admission.
struct GroundClampedStoppingFamily {
    [[nodiscard]] ClampedVelocitySequence
    operator()(PhysicsVelocitySequence prototype, Vec3 velocity, Vec3 acceleration) const noexcept {
        return {prototype, velocity, acceleration};
    }
};
} // namespace rgn::test_lab::test::ground
