#pragma once

#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>

#include <concepts>
#include <cstddef>

namespace rgn::test_lab::physics_detail {
// Private owned, immutable command value, not an actuator/publication authority.
// Copies retain their data after the producer dies; no borrowed World/source or
// command buffers. size() and interval() stay fixed, positive and representable.
// at(i), 0 <= i < size(), deterministically returns a body-center world velocity
// request at that uniform simulation interval. It never mutates/reenters physics.
// Source/profile/support validity and admission remain with the caller/replay.
// Exceptions propagate; consumers never retry or refund already charged work.
// Calls are synchronous and serialized per sequence; no implicit thread-safety
// or reentrancy guarantee. Implementations with extra storage carry its admitted
// ownership. Backend credits do not cover construction, CPU or allocation costs.
// Implementations declare their own bounded method/allocation/reclamation costs;
// this contract does not promise callback costs or a universal memory bound.
template <class Sequence>
concept PhysicsCommandSequence =
    std::copy_constructible<Sequence> && requires(const Sequence& sequence, std::size_t index) {
        { sequence.size() } -> std::same_as<std::size_t>;
        { sequence.interval() } -> std::same_as<float>;
        { sequence.at(index) } -> std::same_as<Vec3>;
    };

// Preparation additionally binds the existing seven normalized search actuators.
// valid() checks this family's explicit settings/control. withControl() produces
// an owned value with the SAME count, interval and settings; only its actuator
// parameter changes. It retains no evaluator or attempt. No live-state effects.
// Execution needs only PhysicsCommandSequence, not these preparation operations.
template <class Sequence>
concept PhysicsControlSequence =
    PhysicsCommandSequence<Sequence>
    && requires(const Sequence& sequence, NavigationMotionControl control) {
           { sequence.valid() } -> std::same_as<bool>;
           { sequence.control() } -> std::same_as<NavigationMotionControl>;
           { sequence.withControl(control) } -> std::same_as<Sequence>;
       };
} // namespace rgn::test_lab::physics_detail
