#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/following/trajectory_tracking.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>

namespace {
using namespace rgn;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
double norm(Vec3 value) {
    return std::hypot(double(value.x), double(value.y), double(value.z));
}
struct Frame {
    float scale;
    unsigned axis;
    float sign;
    Vec3 vector(Vec3 value) const {
        if (axis == 1)
            std::swap(value.x, value.y);
        if (axis == 2)
            std::swap(value.x, value.z);
        return value * (sign * scale);
    }
    Vec3 point(Vec3 value) const {
        return vector(value) + Vec3{8, -12, 4} * scale;
    }
};
class OpenSpace final : public TrajectoryConstraint {
public:
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 97, 0};
    }
    bool contains(Vec3 position) const override {
        return position.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        return contains(from) && contains(to) && std::isfinite(radius) && radius >= 0;
    }
};
MotionPlan bentPlan(Frame frame, SmoothingMode mode) {
    Path path;
    for (Vec3 point : {Vec3{}, Vec3{4, 0, 0}, Vec3{4, 4, 0}, Vec3{8, 4, 0}})
        path.points.push_back({frame.point(point)});
    MotionPlanSettings planSettings;
    planSettings.smoothing.mode = mode;
    return MotionPlan::buildConstrained(
        path, std::make_shared<OpenSpace>(), .125F * frame.scale, planSettings);
}
void curvatureGapCase(Frame frame, SmoothingMode mode, float reach) {
    const auto plan = bentPlan(frame, mode);
    require(plan.trajectory(), "curvature fixture requires the selected fitted curve");
    const auto& curve = *plan.trajectory();
    const motion_detail::TrajectoryTrackingDynamics dynamics{
        16 * frame.scale, 2 * frame.scale, 4 * frame.scale};
    const motion_detail::TrajectoryTrackingSettings settings{
        .025F * frame.scale, reach * frame.scale, .25F * frame.scale, 0, 24, false};
    float cursor{};
    const auto prepared = motion_detail::TrajectoryTrackingProducer::follow(curve,
                                                                            plan.constraint(),
                                                                            cursor,
                                                                            dynamics,
                                                                            settings,
                                                                            true,
                                                                            frame.point({}),
                                                                            {},
                                                                            1.F / 32,
                                                                            false);
    const auto target = curve.sample(reach * frame.scale);
    require(prepared.motion.valid && target && prepared.motion.target == target->position
                && target->curvature > 0 && cursor == 0,
            "the measured future bend is the selected ordered preview");
    const double localSquared = double(dynamics.maximumAcceleration) / double(target->curvature);
    const double actualSquared =
        double(prepared.motion.speedLimit) * double(prepared.motion.speedLimit);
    const double available = 2. * double(dynamics.maximumDeceleration) * double(target->distance);
    // Arithmetic comparison of a preference, never an epsilon on physical limits.
    const double tolerance =
        8. * double(std::numeric_limits<float>::epsilon()) * std::max(1., localSquared + available);
    require(
        actualSquared > localSquared && actualSquared <= localSquared + available + tolerance
            && prepared.motion.speedLimit <= dynamics.maximumSpeed,
        "future curvature must leave braking distance instead of throttling to its local speed");
}
void captureCase(Frame frame, SmoothingMode mode, float step) {
    NavigationAgentProfile profile;
    profile.radius = .125F * frame.scale;
    profile.maximumSpeed = 2 * frame.scale;
    profile.maximumAcceleration = profile.maximumDeceleration = 8 * frame.scale;
    profile.maximumJerk = 64 * frame.scale;
    MovementControllerSettings settings;
    settings.waypointTolerance = settings.arrivalTolerance = .25F * frame.scale;
    settings.lookAheadDistance = settings.slowdownDistance = 2 * frame.scale;
    settings.motionPlan.smoothing.mode = mode;
    Path path;
    path.points = {{frame.point({})}, {frame.point({4, 0, 0})}};
    auto support = std::make_shared<OpenSpace>();
    const auto plan =
        MotionPlan::buildConstrained(path, support, profile.radius, settings.motionPlan);
    MovementController controller(profile, settings);
    require(controller.setMotionPlan(plan)
                && (mode == SmoothingMode::linear || controller.trajectory()),
            "capture retains the selected source and fitted family");
    MovementState state;
    state.position = path.points.front().position;
    state.forward = frame.vector({1, 0, 0}) / frame.scale;
    require(controller.update(state, step).valid, "consume the starting waypoint");
    const Vec3 goal = path.points.back().position;
    state.position = goal - frame.vector({.125F, 0, 0});
    state.velocity = state.forward * (1.5F * profile.maximumJerk * step * step);
    state.acceleration = state.forward * (-.5F * profile.maximumJerk * step);
    // These initial derivatives permit a moving first step, exact zero velocity
    // next, then zero acceleration at the SAME position. Three physical commands,
    // with no host retry, instantaneous stop or endpoint-centre requirement.
    for (unsigned tick = 0; tick < 3; ++tick) {
        const auto command = controller.update(state, step);
        const auto acceleration = (command.desiredVelocity - state.velocity) / step;
        const auto jerk = (acceleration - state.acceleration) / step;
        require(command.valid && command.reachedPathEnd
                    && command.desiredAcceleration == acceleration && command.desiredJerk == jerk
                    && norm(command.desiredVelocity) <= double(profile.maximumSpeed)
                    && norm(acceleration) <= double(profile.maximumAcceleration)
                    && norm(jerk) <= double(profile.maximumJerk),
                "each capture command preserves exact observed derivatives and original limits");
        motion_detail::applyCommand(state, command, step);
        require(distance(state.position, goal) <= settings.arrivalTolerance,
                "every observed capture position stays inside the accepted final region");
    }
    require(state.velocity == Vec3{} && state.acceleration == Vec3{},
            "an attainable exact-rest tail must finish without being pulled toward the centre");
}
std::size_t curvatureBoundaryCases() {
    std::size_t count{};
    for (auto mode : {SmoothingMode::cubicHermite,
                      SmoothingMode::centripetalCatmullRom,
                      SmoothingMode::naturalCubicSpline}) {
        const auto plan = bentPlan({1, 0, 1}, mode);
        require(plan.trajectory(), "numeric boundary requires its selected fitted curve");
        const auto& curve = *plan.trajectory();
        const auto origin = curve.sample(.5F);
        require(origin.has_value(), "numeric origin is on the retained curve");
        for (float deceleration :
             {std::numeric_limits<float>::max() / 4, std::numeric_limits<float>::max()})
            for (float reach : {0.F, std::numeric_limits<float>::epsilon()}) {
                NavigationAgentProfile profile;
                profile.maximumSpeed = 16;
                profile.maximumAcceleration = 2;
                profile.maximumDeceleration = deceleration;
                require(profile.valid(), "finite large user deceleration is publicly valid");
                const motion_detail::TrajectoryTrackingDynamics dynamics{
                    profile.maximumSpeed, profile.maximumAcceleration, profile.maximumDeceleration};
                const motion_detail::TrajectoryTrackingSettings settings{
                    0, reach, .25F, 0, 24, false};
                float cursor = .5F;
                const auto intent =
                    motion_detail::TrajectoryTrackingProducer::follow(curve,
                                                                      plan.constraint(),
                                                                      cursor,
                                                                      dynamics,
                                                                      settings,
                                                                      true,
                                                                      origin->position,
                                                                      {},
                                                                      1.F / 32,
                                                                      false);
                const auto target = curve.sample(cursor + reach);
                require(intent.motion.valid && cursor == .5F && target && target->curvature > 1.e-6F
                            && intent.motion.target == target->position,
                        "numeric test retains its zero or positive ordered target gap");
                const double expected = std::min(
                    double(profile.maximumSpeed),
                    std::sqrt(double(profile.maximumAcceleration) / double(target->curvature)
                              + 2. * double(deceleration) * double(target->distance - cursor)));
                require(std::isfinite(intent.motion.speedLimit)
                            && std::abs(double(intent.motion.speedLimit) - expected)
                                   <= 8. * double(std::numeric_limits<float>::epsilon())
                                          * std::max(1., expected),
                        "finite large deceleration must not erase the curvature cap through NaN");
                ++count;
            }
    }
    return count;
}
void frameCases(Frame frame, std::size_t& curvature, std::size_t& capture) {
    for (auto mode : {SmoothingMode::cubicHermite,
                      SmoothingMode::centripetalCatmullRom,
                      SmoothingMode::naturalCubicSpline})
        for (float reach : {.5F, 1.F, 2.F}) {
            curvatureGapCase(frame, mode, reach);
            ++curvature;
        }
    for (auto mode : {SmoothingMode::linear,
                      SmoothingMode::cubicHermite,
                      SmoothingMode::centripetalCatmullRom,
                      SmoothingMode::naturalCubicSpline})
        for (float step : {1.F / 64, 1.F / 32, 1.F / 16}) {
            captureCase(frame, mode, step);
            ++capture;
        }
}
} // namespace
int main() {
    try {
        std::size_t curvature{}, capture{};
        for (float scale : {.5F, 1.F, 2.F})
            for (unsigned axis = 0; axis < 3; ++axis)
                for (float sign : {-1.F, 1.F})
                    frameCases({scale, axis, sign}, curvature, capture);
        std::cout << "curvature_boundary_cases=" << curvatureBoundaryCases() << '\n';
        std::cout << "curvature_gap_cases=" << curvature << " terminal_capture_cases=" << capture
                  << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
