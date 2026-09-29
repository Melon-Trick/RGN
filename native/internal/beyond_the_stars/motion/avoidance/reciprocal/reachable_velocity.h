#pragma once
#include <optional>
#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <cstddef>
#include <span>
#include "plane.h"
#include "vector3.h"
namespace beyond_the_stars::avoidance_detail {
struct ReciprocalMotion {
    Vector3 acceleration;
    float maximumAcceleration{},maximumDeceleration{},maximumJerk{};
    std::size_t maximumIterations{512};
    float maximumSpeed{};
    Vector3 observedAnchor,centerOffset;
    AvoidanceMotionAlgorithm algorithm{AvoidanceMotionAlgorithm::orca};
};
[[nodiscard]] bool reachableVelocity(std::span<const Plane> planes,std::span<const Plane> continuationPlanes,const Vector3& position,
    const Vector3& velocity,const Vector3& preferred,const Vector3& planeNormal,float maximumSpeed,
    const ReciprocalMotion& motion,float timeStep,Vector3& output,std::size_t& iterations);
}
