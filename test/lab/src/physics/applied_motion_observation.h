#pragma once

#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>

#include <cmath>
#include <variant>

#include "context.h"
#include "motion_driver_rollout.h"
#include "world_attempt.h"

namespace rgn::test_lab::physics_detail {
// Synchronous borrowed source input, independent of any navigation Service or
// completion receipt. The original applied interval, anchor frame and control
// belong to the host; this source owner neither invents nor renews them.
struct PhysicsAppliedMotionInput {
    PhysicsWorldAttempt& attempt;
    const PhysicsWorld& world;
    Vec3 anchorOffset;
    NavigationMotionControl control;
    float interval;
};
// Owned historical facts, including source identity/version. Retaining these
// values pins no backend and grants no later validity or application authority.
struct PhysicsAppliedMotionObservation {
    PhysicsSourceStamp source;
    NavigationDrivenState observed;
};
using PhysicsAppliedMotionObservationResult =
    std::variant<PhysicsBranchFailure, PhysicsAppliedMotionObservation>;

// Observe before logical admission. Serialize World mutation and the consumer
// through the ensuing admission; there is no callback, native publication,
// replay, body command or clock/grant renewal here. Preserve refusal order:
// charged actual-source read, interval, anchor, then translation capability.
// O(1) own arithmetic/value storage, one original-ledger read, no allocation
// or added retained owner state. Token refcount/reclamation, backend locks and
// query/diagnostic costs keep their owners' contracts. No performance claim.
[[nodiscard]] inline PhysicsAppliedMotionObservationResult
observeAppliedMotion(const PhysicsAppliedMotionInput& input) {
    const auto read = input.attempt.observeAcknowledged(input.world);
    if (const auto* failure = std::get_if<PhysicsBranchFailure>(&read))
        return *failure;
    if (!std::isfinite(input.interval) || input.interval <= 0)
        return PhysicsBranchFailure::invalidClock;
    if (!input.anchorOffset.finite())
        return PhysicsBranchFailure::invalidSource;
    const auto source = input.attempt.preview().linearSource();
    if (!source)
        return PhysicsBranchFailure::unsupportedSource;
    const auto& actual = std::get<PhysicsAcknowledgedObservation>(read);
    PhysicsAppliedMotionObservation result;
    result.source = actual.source;
    result.observed.motion.state = linearMotionState(*source, input.anchorOffset);
    result.observed.motion.state.transform.translation =
        actual.observation.position - input.anchorOffset;
    result.observed.motion.state.linearVelocity = actual.observation.velocity;
    result.observed.observedAcceleration =
        (actual.observation.velocity - source->observation.velocity) / input.interval;
    result.observed.control = input.control;
    return result;
}
} // namespace rgn::test_lab::physics_detail
