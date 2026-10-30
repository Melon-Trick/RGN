#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
class Open final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 p) const override {
        return p.finite();
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return a.finite() && b.finite() && std::isfinite(radius) && radius >= 0;
    }
};
struct Frame {
    float origin, scale, sign;
    unsigned plane;
    Vec3 vector(Vec3 p) const {
        for (unsigned i = 0; i < plane; ++i)
            p = {p.z, p.x, p.y};
        return p * (scale * sign);
    }
    Vec3 position(Vec3 p) const {
        return Vec3{origin, origin, origin} + vector(p);
    }
};
double norm(Vec3 p) {
    return std::hypot(double(p.x), double(p.y), double(p.z));
}
void journey(Frame frame, MovementPredictionMode prediction, float dt) {
    NavigationAgentProfile profile;
    profile.domains = {navigation_domains::volume};
    profile.radius = .125F * frame.scale;
    const NavigationMotionLimits limits;
    profile.maximumSpeed = limits.maximumSpeed;
    profile.maximumAcceleration = limits.maximumAcceleration;
    profile.maximumDeceleration = limits.maximumDeceleration;
    profile.maximumJerk = limits.maximumJerk;
    MovementControllerSettings settings;
    settings.predictionMode = prediction;
    Path path;
    const std::array points{Vec3{},
                            Vec3{.25F, 0, .25F},
                            Vec3{.5F, 0, .5F},
                            Vec3{.515625F, 0, .4375F},
                            Vec3{2, 0, 2},
                            Vec3{4, 0, 3}};
    for (auto p : points)
        path.points.push_back({frame.position(p)});
    auto plan = MotionPlan::buildConstrained(
        path, std::make_shared<Open>(), profile.radius, settings.motionPlan);
    require(plan.trajectory() != nullptr, "fold journey lost its fitted trajectory");
    MovementController controller(profile, settings);
    require(controller.setMotionPlan(plan), "fold plan admission refused");
    MovementState state;
    state.position = path.points.front().position;
    state.forward = frame.vector({1, 0, 0}).normalized();
    for (unsigned frameIndex = 0; frameIndex < 2048; ++frameIndex) {
        const auto command = controller.update(state, dt);
        require(command.valid, "fold journey command refused");
        const Vec3 acceleration = (command.desiredVelocity - state.velocity) / dt;
        const Vec3 jerk = (acceleration - state.acceleration) / dt;
        require(norm(command.desiredVelocity) <= double(profile.maximumSpeed)
                    && norm(acceleration) <= double(
                           std::min(profile.maximumAcceleration, profile.maximumDeceleration))
                    && norm(jerk) <= double(profile.maximumJerk)
                    && acceleration == command.desiredAcceleration && jerk == command.desiredJerk,
                "fold journey exceeded actual binary32 physical derivatives");
        state.position += command.desiredVelocity * dt;
        state.velocity = command.desiredVelocity;
        state.acceleration = acceleration;
        state.forward = command.desiredForward;
        state.up = command.desiredUp;
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{}) {
            require(distance(state.position, path.points.back().position)
                        <= settings.effectiveArrivalTolerance(),
                    "fold journey declared arrival outside its user radius");
            return;
        }
    }
    throw std::runtime_error("fold journey exhausted the original 2048-step cap");
}
} // namespace
int main() {
    try {
        for (float origin : {0.F, 5000.F})
            for (unsigned plane = 0; plane < 3; ++plane)
                for (float sign : {-1.F, 1.F})
                    for (float scale : {.5F, 1.F, 2.F})
                        for (auto prediction : {MovementPredictionMode::tracking,
                                                MovementPredictionMode::brakingPrefix})
                            for (float dt : {1.F / 32, 1.F / 64})
                                journey({origin, scale, sign, plane}, prediction, dt);
        std::cout << "fitted_fold_journeys=144 complete_at_rest=144 positive_body_radius=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
