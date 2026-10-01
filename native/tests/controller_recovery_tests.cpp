#include "controller_recovery_tests.h"

#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/constraints/kinematic_velocity_bounds.h>
#include <beyond_the_stars/motion/control/controller_intent_access.h>
#include <beyond_the_stars/motion/control/kinematic_position.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/foundation/navigation_domain.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iostream>
#include <memory>

namespace {
using namespace beyond_the_stars;
class HalfSpaceSupport final : public TrajectoryConstraint {
public:
    HalfSpaceSupport(Vec3 normal, float limit) : normal_(normal), limit_(limit) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 67, 0};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && dot(p, normal_) <= limit_;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return contains(a) && contains(b) && radius >= 0
               && std::max(dot(a, normal_), dot(b, normal_)) + radius <= limit_;
    }

private:
    Vec3 normal_;
    float limit_;
};
bool boundaryRecovery(Vec3 normal, Vec3 tangent, float scale) {
    auto support = std::make_shared<HalfSpaceSupport>(normal, 2 * scale);
    NavigationAgentProfile profile;
    profile.radius = .3F * scale;
    profile.height = .6F * scale;
    profile.maximumSpeed = 3 * scale;
    profile.maximumAcceleration = 8 * scale;
    profile.maximumDeceleration = 12 * scale;
    profile.maximumJerk = 64 * scale;
    MovementControllerSettings settings;
    settings.waypointTolerance *= scale;
    settings.lookAheadDistance *= scale;
    settings.slowdownDistance *= scale;
    settings.progress.minimumProgressDistance *= scale;
    MovementController controller(profile, settings);
    MovementState state;
    state.position = normal * (1.699612F * scale);
    state.velocity = (normal * .0216925F + tangent * .0676183F) * scale;
    state.acceleration = (normal * .215937F - tangent * 1.38307F) * scale;
    const auto goal = (normal * 1.68907F + tangent * .890887F) * scale;
    Path path;
    path.points = {{state.position}, {goal}};
    if (!controller.setMotionPlan(MotionPlan::buildConstrained(path, support, profile.radius)))
        return false;
    constexpr float dt = 1.F / 60;
    auto raw = snapshotMotionController(controller);
    // This observed state has a safe braking command but cannot turn under the
    // same jerk limit without crossing the wall. Ordinary tracking must refuse.
    if (!raw || motion_detail::ControllerIntentAccess::step(*raw, state, dt).valid)
        return false;
    bool arrived = false;
    for (unsigned step = 0; step < 600; ++step) {
        const auto command = controller.update(state, dt);
        const auto next = integrateKinematicPosition(state.position, command.desiredVelocity, dt);
        if (!command.valid || controller.isBraking()
            || !support->permitsSegment(state.position, next, profile.radius)
            || !motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                        state.velocity,
                                                        state.acceleration,
                                                        profile.maximumSpeed,
                                                        profile.maximumAcceleration,
                                                        profile.maximumDeceleration,
                                                        profile.maximumJerk,
                                                        dt))
            return false;
        if (step == 0 && command.reachedPathEnd)
            return false;
        state.acceleration = (command.desiredVelocity - state.velocity) / dt;
        state.velocity = command.desiredVelocity;
        state.position = next;
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{}) {
            arrived = distance(state.position, goal) <= settings.effectiveArrivalTolerance();
            break;
        }
    }
    return arrived;
}
} // namespace
bool controllerRecoveryContracts() {
    constexpr std::array normals{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    constexpr std::array tangents{Vec3{0, 1, 0}, Vec3{0, 0, 1}, Vec3{1, 0, 0}};
    for (std::size_t axis = 0; axis < normals.size(); ++axis)
        for (float sign : {-1.F, 1.F})
            for (float scale : {.5F, 1.F, 2.F})
                if (!boundaryRecovery(normals[axis] * sign, tangents[axis], scale)) {
                    std::cerr << "Physical tracking recovery failed: axis=" << axis
                              << " sign=" << sign << " scale=" << scale << '\n';
                    return false;
                }
    return true;
}
