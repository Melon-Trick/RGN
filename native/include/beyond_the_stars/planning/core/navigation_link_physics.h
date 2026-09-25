#pragma once
#include <beyond_the_stars/planning/core/navigation_domain_route.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace beyond_the_stars {
class NavigationActionTrajectory;
/// Callback-local values; existing engine operations own validation and publication.
class NavigationLinkPhysics final {
public:
    NavigationLinkPhysics& settings(NavigationTransitionConstraint value) {
        value_ = std::move(value);
        return *this;
    }
    NavigationLinkPhysics& motion(NavigationTransitionMotion value) {
        value_.motion = value;
        return *this;
    }
    NavigationLinkPhysics& entryDirection(Vec3 value) {
        value_.entryDirection = value;
        return *this;
    }
    NavigationLinkPhysics& exitDirection(Vec3 value) {
        value_.exitDirection = value;
        return *this;
    }
    NavigationLinkPhysics& directionToleranceRadians(float value) {
        value_.directionToleranceRadians = value;
        return *this;
    }
    NavigationLinkPhysics& minimumSpeed(float value) {
        value_.minimumSpeed = value;
        return *this;
    }
    NavigationLinkPhysics& maximumSpeed(float value) {
        value_.maximumSpeed = value;
        return *this;
    }
    NavigationLinkPhysics& durationSeconds(float value) {
        value_.duration = value;
        return *this;
    }
    NavigationLinkPhysics& gravity(Vec3 value) {
        value_.gravity = value;
        return *this;
    }
    NavigationLinkPhysics& guidePoints(std::vector<Vec3> value) {
        value_.guidePoints = std::move(value);
        return *this;
    }

private:
    friend class NavigationLinkSetup;
    friend std::shared_ptr<const NavigationActionTrajectory> makeActionTrajectory(
        Vec3, Vec3, std::size_t, const std::function<void(NavigationLinkPhysics&)>&);
    NavigationTransitionConstraint value_{};
};
} // namespace beyond_the_stars
