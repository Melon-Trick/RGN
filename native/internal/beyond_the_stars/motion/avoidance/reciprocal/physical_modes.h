#pragma once

#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <beyond_the_stars/motion/avoidance/reciprocal/plane.h>

namespace beyond_the_stars::avoidance_detail {
/// Pure pair constraint shared by reciprocal avoidance strategies. The owning
/// solver validates inputs and certifies the chosen physical step afterwards.
struct ReciprocalPair {
    Vector3 relativePosition, relativeVelocity, velocity;
    float combinedRadius{}, timeHorizon{}, timeStep{};
};
using ReciprocalPlaneFunction = Plane (*)(const ReciprocalPair&);
/// Nominal heading is separate from the already acceleration-limited velocity.
/// A modifier only selects a preference: all collision/kinematic certificates still apply.
struct ReciprocalIntent {
    Vector3 relativePosition, preferred, otherPreferred, planeNormal;
    float maximumSpeed{}, otherMaximumSpeed{}, combinedRadius{}, timeHorizon{}, timeStep{};
};
using ReciprocalIntentFunction = Vector3 (*)(const ReciprocalIntent&);
struct ReciprocalStrategy {
    ReciprocalPlaneFunction plane{};
    ReciprocalIntentFunction preference{};
};
[[nodiscard]] const ReciprocalStrategy* motionStrategy(AvoidanceMotionAlgorithm) noexcept;
[[nodiscard]] ReciprocalPlaneFunction motionPlaneFunction(AvoidanceMotionAlgorithm) noexcept;
[[nodiscard]] Plane orcaMotionPlane(const ReciprocalPair&);
[[nodiscard]] Vector3 orcaIntentCorrection(const ReciprocalIntent&);
[[nodiscard]] Plane reciprocalBrakingPlane(const ReciprocalPair&);
} // namespace beyond_the_stars::avoidance_detail
