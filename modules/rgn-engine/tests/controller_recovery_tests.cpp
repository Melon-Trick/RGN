#include "controller_recovery_tests.h"

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/navigation_trajectory.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
using namespace rgn;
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
// An observed braking response can be physically admissible while rounded world
// coordinates leave a diagonal half-space. Relative double geometry isolates
// that quantization from cancellation in the test oracle. The motion is tangent
// or inward in exact arithmetic; the nearest legal lattice endpoint is not the
// controller's current pose, which is a stop intent, not a tracking destination.
struct StopLatticeFrame {
    float scale;
    unsigned turn, plane;
    float origin;
    Vec3 rotate(Vec3 value) const {
        for (unsigned i = 0; i < turn; ++i)
            value = {-value.y, value.x, value.z};
        for (unsigned i = 0; i < plane; ++i)
            value = {value.z, value.x, value.y};
        return value;
    }
    Vec3 vector(Vec3 value) const {
        return rotate(value) * scale;
    }
    Vec3 position() const {
        return vector({origin, origin, origin});
    }
};
class StopLatticeSupport final : public TrajectoryConstraint {
public:
    StopLatticeSupport(const StopLatticeFrame& frame, float radius)
        : origin_(frame.position()), normal_(frame.rotate({16, 1, 0})) {
        const auto minor = frame.rotate({0, 1, 0});
        const float coordinate = minor.x != 0 ? origin_.x : minor.y != 0 ? origin_.y : origin_.z;
        const float sign = minor.x + minor.y + minor.z;
        const float toward = sign > 0 ? -std::numeric_limits<float>::infinity()
                                      : std::numeric_limits<float>::infinity();
        const double quantum =
            std::abs(double(std::nextafter(coordinate, toward)) - double(coordinate));
        minimum_ = -double(radius) * std::sqrt(257.) - quantum;
    }
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && side(p) >= minimum_;
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        ++calls;
        return a.finite() && b.finite() && radius >= 0
               && std::min(side(a), side(b)) >= minimum_ + double(radius) * std::sqrt(257.);
    }
    mutable std::size_t calls{};

private:
    double side(Vec3 p) const {
        return double(normal_.x) * (double(p.x) - double(origin_.x))
               + double(normal_.y) * (double(p.y) - double(origin_.y))
               + double(normal_.z) * (double(p.z) - double(origin_.z));
    }
    Vec3 origin_, normal_;
    double minimum_{};
};
bool brakingLatticeCase(const StopLatticeFrame& frame, float radius) {
    NavigationAgentProfile profile;
    profile.domains = {navigation_domains::volume};
    profile.radius = radius * frame.scale;
    profile.height = 2 * frame.scale;
    profile.maximumSpeed = 4 * frame.scale;
    profile.maximumAcceleration = 12 * frame.scale;
    profile.maximumDeceleration = 16 * frame.scale;
    profile.maximumJerk = 96 * frame.scale;
    MovementControllerSettings settings;
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    auto support = std::make_shared<StopLatticeSupport>(frame, profile.radius);
    MovementState observed;
    observed.position = frame.position();
    observed.velocity = frame.vector({.00455462188F, -.0726679713F, -.0590445027F});
    observed.acceleration = frame.vector({.1457479F, -2.32537508F, -1.88942409F});
    observed.forward = frame.rotate({1, 0, 0});
    observed.up = frame.rotate({0, 0, 1});
    Path path;
    path.points = {{observed.position}, {observed.position + frame.vector({1, -16, 0})}};
    const auto plan =
        MotionPlan::buildConstrained(path, support, profile.radius, settings.motionPlan);
    MovementController controller(profile, settings);
    if (plan.status() != MotionPlanStatus::discrete || !controller.setMotionPlan(plan))
        return false;
    controller.braking(true);
    constexpr float dt = 1.F / 32;
    for (unsigned step = 0; step < 64; ++step) {
        const auto before = support->calls;
        const auto command = controller.update(observed, dt);
        // Two ordinary shaping attempts, each one nominal sweep and the unchanged
        // 729-endpoint physical stencil. Forecasting is disabled by explicit braking.
        if (!command.valid || command.reachedPathEnd || !controller.isBraking()
            || support->calls - before > std::size_t{2} * (1 + 729)
            || !motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                        observed.velocity,
                                                        observed.acceleration,
                                                        profile.maximumSpeed,
                                                        profile.maximumAcceleration,
                                                        profile.maximumDeceleration,
                                                        profile.maximumJerk,
                                                        dt))
            return false;
        const auto next =
            integrateKinematicPosition(observed.position, command.desiredVelocity, dt);
        if (!permitsKinematicPosition(observed.position, command.desiredVelocity, dt, next)
            || !support->permitsSegment(observed.position, next, plan.clearanceRadius()))
            return false;
        motion_detail::applyCommand(observed, command, dt);
        if (observed.velocity == Vec3{} && observed.acceleration == Vec3{})
            return controller.hasPath();
    }
    return false;
}
bool brakingLatticeVariants() {
    unsigned count{};
    for (float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (unsigned plane = 0; plane < 3; ++plane)
                for (float origin : {0.F, 5000.F, -5000.F})
                    for (float radius : {0.F, .25F}) {
                        if (!brakingLatticeCase({scale, turn, plane, origin}, radius)) {
                            std::cerr << "Stop lattice failure: scale=" << scale << " turn=" << turn
                                      << " plane=" << plane << " origin=" << origin
                                      << " radius=" << radius << '\n';
                            return false;
                        }
                        ++count;
                    }
    std::cout << "braking_lattice_variants=" << count << '\n';
    return true;
}

Vec3 terminalAxis(unsigned axis, float amount) {
    return axis == 0 ? Vec3{amount, 0, 0} : axis == 1 ? Vec3{0, amount, 0} : Vec3{0, 0, amount};
}
bool terminalStateCase(float scale,
                       unsigned axis,
                       float sign,
                       float dt,
                       bool retained,
                       MovementPredictionMode prediction) {
    NavigationAgentProfile profile;
    profile.domains = {navigation_domains::volume};
    profile.radius = .4F * scale;
    profile.maximumSpeed = 8 * scale;
    profile.maximumAcceleration = profile.maximumDeceleration = 16 * scale;
    profile.maximumJerk = 32 * scale;
    MovementControllerSettings settings;
    settings.lookAheadDistance = settings.slowdownDistance = 2 * scale;
    settings.waypointTolerance = settings.arrivalTolerance = .2F * scale;
    settings.predictionMode = prediction;
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    const Vec3 start = Vec3{8, -12, 4} * scale;
    const Vec3 goal = start + terminalAxis(axis, 12 * sign * scale);
    Path path;
    // Collinear intermediate waypoints must not acquire a terminal response.
    path.points = {{start},
                   {start + terminalAxis(axis, 4 * sign * scale)},
                   {start + terminalAxis(axis, 8 * sign * scale)},
                   {goal}};
    auto support = std::make_shared<HalfSpaceSupport>(Vec3{}, std::numeric_limits<float>::max());
    MovementController controller(profile, settings);
    const bool admitted = retained ? controller.setMotionPlan(MotionPlan::buildConstrained(
                                         path, support, profile.radius, settings.motionPlan))
                                   : controller.setPath(path);
    if (!admitted)
        return false;
    MovementState state;
    state.position = start;
    state.forward = terminalAxis(axis, sign);
    for (unsigned tick = 0; tick < 2048; ++tick) {
        const auto command = controller.update(state, dt);
        const auto acceleration = (command.desiredVelocity - state.velocity) / dt;
        const auto jerk = (acceleration - state.acceleration) / dt;
        const auto norm = [](Vec3 v) { return std::hypot(double(v.x), double(v.y), double(v.z)); };
        if (!command.valid || norm(command.desiredVelocity) > double(profile.maximumSpeed)
            || norm(acceleration) > double(profile.maximumAcceleration)
            || norm(jerk) > double(profile.maximumJerk)
            || command.desiredAcceleration != acceleration || command.desiredJerk != jerk
            || (!command.reachedPathEnd && command.desiredVelocity == Vec3{}))
            return false;
        motion_detail::applyCommand(state, command, dt);
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return distance(state.position, goal) <= settings.arrivalTolerance;
    }
    return false;
}
bool terminalStateDirections(float scale, unsigned axis, unsigned& count) {
    for (float sign : {-1.F, 1.F})
        for (float dt : {1.F / 64, 1.F / 32, 1.F / 16})
            for (bool retained : {false, true})
                for (auto prediction :
                     {MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix}) {
                    if (!terminalStateCase(scale, axis, sign, dt, retained, prediction)) {
                        std::cerr << "Terminal state journey failed: " << scale << ' ' << axis
                                  << ' ' << sign << ' ' << dt << ' ' << retained << ' '
                                  << static_cast<unsigned>(prediction) << '\n';
                        return false;
                    }
                    ++count;
                }
    return true;
}
bool terminalStateJourneys() {
    unsigned count{};
    for (float scale : {.5F, 1.F, 2.F})
        for (unsigned axis = 0; axis < 3; ++axis)
            if (!terminalStateDirections(scale, axis, count))
                return false;
    std::cout << "terminal_state_journeys=" << count << '\n';
    return true;
}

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
    if (!raw)
        return false;
    // This capture originally needed the independent braking fallback. A more
    // capable interchangeable projection may now find a safe direct step: test
    // its physical certificate instead of requiring one implementation to fail.
    const auto direct = motion_detail::ControllerIntentAccess::step(*raw, state, dt);
    if (direct.valid) {
        const auto next = integrateKinematicPosition(state.position, direct.desiredVelocity, dt);
        const auto acceleration = (direct.desiredVelocity - state.velocity) / dt;
        const auto jerk = (acceleration - state.acceleration) / dt;
        if (direct.reachedPathEnd || direct.desiredAcceleration != acceleration
            || direct.desiredJerk != jerk
            || !support->permitsSegment(state.position, next, profile.radius)
            || !motion_detail::permitsKinematicVelocity(direct.desiredVelocity,
                                                        state.velocity,
                                                        state.acceleration,
                                                        profile.maximumSpeed,
                                                        profile.maximumAcceleration,
                                                        profile.maximumDeceleration,
                                                        profile.maximumJerk,
                                                        dt))
            return false;
    }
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
void requireBrake(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
class Wall final : public TrajectoryConstraint {
public:
    Vec3 along, across, origin;
    float scale;
    bool rejectCommands{}, throwQueries{};
    Wall(Vec3 a, Vec3 b, Vec3 o, float s) : along(a), across(b), origin(o), scale(s) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 91, 1};
    }
    bool contains(Vec3 p) const override {
        return permitsSegment(p, p, 0);
    }
    // Independent slab clipping against a rectangular prism. A sphere uses the
    // conservative radius-expanded prism; no production visibility code is used.
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        if (throwQueries)
            throw std::runtime_error("host support query failed");
        if (rejectCommands)
            return false;
        if (!a.finite() || !b.finite() || !std::isfinite(radius) || radius < 0)
            return false;
        double enter = 0, leave = 1;
        const std::array axes{along, across};
        const double s = static_cast<double>(scale), r = static_cast<double>(radius);
        const std::array low{-3. * s - r, -r};
        const std::array high{3. * s + r, .9 * s + r};
        for (std::size_t i = 0; i < axes.size(); ++i) {
            const double p = static_cast<double>(dot(a - origin, axes[i]));
            const double d = static_cast<double>(dot(b - a, axes[i]));
            if (d == 0) {
                if (p < low[i] || p > high[i])
                    return true;
                continue;
            }
            double first = (low[i] - p) / d, last = (high[i] - p) / d;
            if (first > last)
                std::swap(first, last);
            enter = std::max(enter, first);
            leave = std::min(leave, last);
            if (enter > leave)
                return true;
        }
        return false;
    }
};
void noTargetBrake(Vec3 along,
                   Vec3 across,
                   float scale,
                   bool accelerating,
                   SmoothingMode mode = SmoothingMode::cubicHermite) {
    const Vec3 origin{32, -16, 4};
    const auto pose = [&](float x, float y) {
        return origin + along * (x * scale) + across * (y * scale);
    };
    auto support = std::make_shared<Wall>(along, across, origin, scale);
    NavigationAgentProfile profile;
    profile.radius = .3F * scale;
    profile.height = .6F * scale;
    profile.maximumSpeed = 3 * scale;
    profile.maximumAcceleration = 8 * scale;
    profile.maximumDeceleration = 12 * scale;
    profile.maximumJerk = 64 * scale;
    MovementControllerSettings settings;
    settings.waypointTolerance = mode == SmoothingMode::linear ? 0.F : .25F * scale;
    // Linear following can select a short, visible off-route chord with a
    // positive look-ahead. Zero look-ahead with exact waypoint tolerance exposes
    // only the blocked ordered waypoint; fitted following uses its positive preview.
    settings.lookAheadDistance = mode == SmoothingMode::linear ? 0.F : 2 * scale;
    settings.slowdownDistance = 2 * scale;
    settings.arrivalRadius(.25F * scale);
    settings.progress.minimumProgressDistance = .1F * scale;
    Path path;
    path.points = {{pose(-8, 1.5F)}, {pose(-4, 1.5F)}, {pose(8, 1.5F)}};
    auto planSettings = settings.motionPlan;
    planSettings.smoothing.mode = mode;
    const auto plan = MotionPlan::buildConstrained(path, support, profile.radius, planSettings);
    MovementController controller(profile, settings);
    requireBrake(controller.setMotionPlan(plan), "wall fixture has an admitted route");
    MovementState state;
    state.position = pose(0, -1);
    state.forward = along;
    state.up = cross(along, across);
    state.velocity = accelerating ? Vec3{} : along * (.1F * scale);
    state.acceleration = accelerating ? along * (8 * scale) : Vec3{};
    const float dt = 1.F / 60;
    auto primed = state;
    primed.velocity = {};
    primed.acceleration = {};
    for (unsigned step = 0; step <= 16; ++step) {
        // Host corrections along the retained route establish an ordered prefix
        // before the later avoidance displacement. No priming step is an arrival.
        primed.position = pose(-8.F + static_cast<float>(step) * .25F, 1.5F);
        const auto initial = controller.update(primed, dt);
        requireBrake(initial.valid && !initial.reachedPathEnd, "prime ordered route progress");
    }
    requireBrake(controller.progress().pathPointIndex > 0, "fixture starts with a consumed prefix");
    requireBrake(support->permitsSegment(state.position, state.position, profile.radius),
                 "observed anchor is free");
    auto raw = snapshotMotionController(controller);
    auto brake = snapshotMotionController(controller);
    requireBrake(raw && brake, "independent fixture controllers");
    const auto rawIntent = motion_detail::ControllerIntentAccess::follow(*raw, state, dt, false);
    if (rawIntent.valid)
        std::cerr << "mode=" << static_cast<unsigned>(mode) << " scale=" << scale
                  << " along=" << along.x << ',' << along.y << ',' << along.z
                  << " target=" << rawIntent.target.x << ',' << rawIntent.target.y << ','
                  << rawIntent.target.z << " remaining=" << rawIntent.remainingDistance << '\n';
    requireBrake(!rawIntent.valid,
                 "no geometric tracking target is visible from the displaced observation");
    brake->braking(true);
    const auto explicitBrake = brake->update(state, dt);
    requireBrake(explicitBrake.valid, "the same native kernel can certify independent braking");
    const auto before = controller.progress();
    const auto command = controller.update(state, dt);
    requireBrake(command.valid, "missing target must not suppress a certified braking command");
    requireBrake(!command.reachedPathEnd && !controller.isBraking(),
                 "fallback keeps route and caller mode");
    requireBrake(command.pathPointIndex == before.pathPointIndex,
                 "brake consumes no ordered prefix");
    const auto next = integrateKinematicPosition(state.position, command.desiredVelocity, dt);
    requireBrake(support->permitsSegment(state.position, next, profile.radius),
                 "brake stays inside support");
    requireBrake(motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                         state.velocity,
                                                         state.acceleration,
                                                         profile.maximumSpeed,
                                                         profile.maximumAcceleration,
                                                         profile.maximumDeceleration,
                                                         profile.maximumJerk,
                                                         dt),
                 "original speed acceleration and jerk limits remain authoritative");
    auto observed = state;
    for (unsigned step = 0; step < 180; ++step) {
        const auto hold = controller.update(observed, dt);
        requireBrake(hold.valid && !hold.reachedPathEnd && !controller.isBraking(),
                     "support braking/holding remains valid without declaring arrival");
        const auto nextPosition =
            integrateKinematicPosition(observed.position, hold.desiredVelocity, dt);
        requireBrake(support->permitsSegment(observed.position, nextPosition, profile.radius)
                         && motion_detail::permitsKinematicVelocity(hold.desiredVelocity,
                                                                    observed.velocity,
                                                                    observed.acceleration,
                                                                    profile.maximumSpeed,
                                                                    profile.maximumAcceleration,
                                                                    profile.maximumDeceleration,
                                                                    profile.maximumJerk,
                                                                    dt),
                     "every brake/hold obeys physical support and limits");
        observed.position = nextPosition;
        observed.velocity = hold.desiredVelocity;
        observed.acceleration = hold.desiredAcceleration;
    }
    requireBrake(observed.velocity == Vec3{} && observed.acceleration == Vec3{},
                 "native braking reaches exact rest");
    requireBrake(controller.progress().status == NavigationProgressStatus::stalled,
                 "safe holding cannot hide a blocked route from the progress monitor");
    const auto stalled = controller.progress();
    const auto unchangedProgress = [&] {
        const auto now = controller.progress();
        return now.pathPointIndex == stalled.pathPointIndex
               && now.secondsWithoutProgress == stalled.secondsWithoutProgress
               && now.referenceRemainingDistance == stalled.referenceRemainingDistance
               && now.status == stalled.status;
    };
    support->rejectCommands = true;
    requireBrake(!controller.update(observed, dt).valid && unchangedProgress(),
                 "unsafe holding is refused without consuming tracking state");
    support->rejectCommands = false;
    support->throwQueries = true;
    bool threw = false;
    try {
        static_cast<void>(controller.update(observed, dt));
    } catch (const std::runtime_error&) {
        threw = true;
    }
    support->throwQueries = false;
    requireBrake(threw && unchangedProgress(), "host failure rolls back tracking state");
    auto unsafe = observed;
    unsafe.position = pose(0, -.31F);
    unsafe.velocity = across * (3 * scale);
    unsafe.acceleration = {};
    requireBrake(!controller.update(unsafe, dt).valid && unchangedProgress(),
                 "fallback cannot certify an unavoidable next-step wall crossing");
    auto explicitHold = snapshotMotionController(controller);
    explicitHold->braking(true);
    requireBrake(explicitHold->update(observed, dt).valid && explicitHold->isBraking(),
                 "caller-selected persistent braking remains selected");
    // A host correction puts the observation back on the retained route. The
    // fallback must not have latched a braking mode or consumed an ordered prefix.
    observed.position = pose(-4, 1.5F);
    observed.velocity = {};
    observed.acceleration = {};
    const auto resumed = controller.update(observed, dt);
    requireBrake(resumed.valid && resumed.desiredVelocity.lengthSquared() > 0
                     && !resumed.reachedPathEnd && !controller.isBraking(),
                 "tracking resumes as soon as a visible route target returns");
}
bool orderedLoopStart(
    SmoothingMode mode, float scale, float reach, unsigned turn, bool translated) {
    const auto pose = [=](Vec3 p) {
        for (unsigned i = 0; i < turn; ++i)
            p = {-p.y, p.x, p.z};
        return p * scale + (translated ? Vec3{64, -32, 8} : Vec3{});
    };
    Path path;
    for (auto p : {Vec3{}, Vec3{2, 0, 0}, Vec3{2, 2, 0}, Vec3{0, 2, 0}, Vec3{}})
        path.points.push_back({pose(p)});
    HalfSpaceSupport space({0, 0, 1}, 1024);
    NavigationTrajectorySettings fitting;
    fitting.agentRadius = 0;
    fitting.maximumChordLength = .25F * scale;
    fitting.maximumCurveDeviation = .005F * scale;
    SmoothingSettings smoothing;
    smoothing.mode = mode;
    auto built = NavigationTrajectory::build(path, space, fitting, smoothing);
    MovementControllerSettings settings;
    settings.waypointTolerance = .025F * scale;
    settings.arrivalTolerance = 0;
    settings.lookAheadDistance = reach;
    MovementController controller({}, settings);
    if (!built || !controller.setTrajectory(std::move(*built.trajectory)))
        return false;
    MovementState observed;
    observed.position = pose({0, .01F, 0});
    for (unsigned repeat = 0; repeat < 8; ++repeat) {
        const auto command = controller.update(observed, .03125F);
        if (!command.valid || command.reachedPathEnd || command.remainingDistance < 4 * scale
            || dot(command.target - pose({}), pose({2, 0, 0}) - pose({})) <= 0) {
            std::cerr << "Ordered loop start: mode=" << static_cast<unsigned>(mode)
                      << " scale=" << scale << " look_ahead=" << reach << " turn=" << turn
                      << " translated=" << translated << " repeat=" << repeat << '\n';
            return false;
        }
    }
    return true;
}
bool orderedLoopStarts() {
    std::size_t cases{};
    for (auto mode : {SmoothingMode::linear,
                      SmoothingMode::cubicHermite,
                      SmoothingMode::centripetalCatmullRom,
                      SmoothingMode::naturalCubicSpline})
        for (float scale : {.125F, .5F, 1.F, 4.F})
            for (float reach : {.25F, .5F, 2.F, 8.F})
                for (unsigned turn = 0; turn < 4; ++turn)
                    for (bool translated : {false, true}) {
                        if (!orderedLoopStart(mode, scale, reach, turn, translated))
                            return false;
                        ++cases;
                    }
    std::cout << "ordered_loop_start_variants=" << cases << '\n';
    return true;
}
bool orderedLoopJourney(
    SmoothingMode mode, float scale, float reach, bool forecast, Vec3 goalOffset = {}) {
    Path path;
    path.points = {{{0, 0, 0}},
                   {{2 * scale, 0, 0}},
                   {{2 * scale, 2 * scale, 0}},
                   {{0, 2 * scale, 0}},
                   {{0, 0, 0}}};
    path.points.back().position = goalOffset * scale;
    NavigationAgentProfile profile;
    profile.radius = .125F * scale;
    MovementControllerSettings settings;
    settings.waypointTolerance = .025F * scale;
    settings.arrivalTolerance = 0;
    settings.lookAheadDistance = reach;
    // Separate the step/ordered-progress contract from forecast work; four
    // additional journeys below retain the ordinary default forecast horizon.
    if (!forecast)
        settings.maximumPredictionSteps = 0;
    settings.motionPlan.fitting.maximumChordLength = .25F * scale;
    settings.motionPlan.fitting.maximumCurveDeviation = .005F * scale;
    settings.motionPlan.smoothing.mode = mode;
    const auto support = std::make_shared<HalfSpaceSupport>(Vec3{0, 0, 1}, 1024);
    const auto plan =
        MotionPlan::buildConstrained(path, support, profile.radius, settings.motionPlan);
    MovementController controller(profile, settings);
    if (!plan.constraint() || !controller.setMotionPlan(plan))
        return false;
    MovementState state;
    state.position = {0, .01F * scale, 0};
    float maximumDistance{};
    constexpr float dt = 1.F / 32;
    for (std::size_t step = 0; step < 4096; ++step) {
        const auto command = controller.update(state, dt);
        if (!command.valid
            || !motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                        state.velocity,
                                                        state.acceleration,
                                                        profile.maximumSpeed,
                                                        profile.maximumAcceleration,
                                                        profile.maximumDeceleration,
                                                        profile.maximumJerk,
                                                        dt))
            return false;
        const auto next = integrateKinematicPosition(state.position, command.desiredVelocity, dt);
        if (!support->permitsSegment(state.position, next, plan.clearanceRadius()))
            return false;
        motion_detail::applyCommand(state, command, dt);
        maximumDistance = std::max(maximumDistance, state.position.length());
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return maximumDistance > scale
                   && distance(state.position, path.points.back().position)
                          <= settings.waypointTolerance;
    }
    return false;
}
bool orderedLoopJourneys() {
    std::size_t count{};
    for (auto mode : {SmoothingMode::linear,
                      SmoothingMode::cubicHermite,
                      SmoothingMode::centripetalCatmullRom,
                      SmoothingMode::naturalCubicSpline}) {
        for (float scale : {.125F, .5F, 1.F, 4.F})
            for (float reach : {.25F, .5F, 2.F, 8.F}) {
                if (!orderedLoopJourney(mode, scale, reach, false)) {
                    std::cerr << "Ordered loop journey: mode=" << static_cast<unsigned>(mode)
                              << " scale=" << scale << " reach=" << reach << '\n';
                    return false;
                }
                ++count;
            }
        for (float tail : {-.01F, .01F})
            for (float scale : {.125F, .5F, 1.F, 4.F}) {
                if (!orderedLoopJourney(mode, scale, 8, false, {tail, .005F, 0}))
                    return false;
                ++count;
            }
        if (!orderedLoopJourney(mode, 1, 8, true))
            return false;
        ++count;
    }
    std::cout << "ordered_loop_journeys=" << count << '\n';
    return true;
}
// Full command-driven journeys complement the sampled-observation crossing
// contracts. An authoritative pose correction is an explicit test host action;
// subsequent native commands still obey the original dynamics/support checks.
struct CrossedJourneyCase {
    SmoothingMode mode;
    bool returning;
    bool reversed;
    float scale;
    float reach;
    bool perturbed;
    bool vertical;

    Vec3 world(Vec3 point) const {
        point = point * scale;
        return vertical ? Vec3{point.z, point.x, point.y} + Vec3{64, -32, 8} : point;
    }
    Vec3 local(Vec3 point) const {
        if (vertical) {
            point = point - Vec3{64, -32, 8};
            point = {point.y, point.z, point.x};
        }
        return point / scale;
    }
    Path path() const {
        Path result;
        result.points =
            returning ? std::vector<PathPoint>{{{-2, 0, 0}},
                                               {{2, 0, 0}},
                                               {{2, .25F, 0}},
                                               {{-2, .25F, 0}},
                                               {{-2, 2, 0}}}
                      : std::vector<PathPoint>{
                            {{-2, -2, 0}}, {{2, 2, 0}}, {{-2, 2, 0}}, {{2, -2, 0}}, {{4, -2, 0}}};
        if (reversed)
            std::reverse(result.points.begin(), result.points.end());
        for (auto& point : result.points)
            point.position = world(point.position);
        return result;
    }
};
bool crossedJourney(const CrossedJourneyCase& fixture) {
    const auto path = fixture.path();
    NavigationAgentProfile profile;
    profile.radius = .125F * fixture.scale;
    MovementControllerSettings settings;
    settings.waypointTolerance = .025F * fixture.scale;
    settings.arrivalTolerance = 0;
    settings.lookAheadDistance = fixture.reach * fixture.scale;
    settings.motionPlan.fitting.maximumChordLength = .25F * fixture.scale;
    settings.motionPlan.fitting.maximumCurveDeviation = .005F * fixture.scale;
    settings.motionPlan.smoothing.mode = fixture.mode;
    const auto support = std::make_shared<HalfSpaceSupport>(Vec3{0, 0, 1}, 1024);
    const auto plan =
        MotionPlan::buildConstrained(path, support, profile.radius, settings.motionPlan);
    MovementController controller(profile, settings);
    if (!plan.constraint() || !controller.setMotionPlan(plan)
        || (fixture.mode != SmoothingMode::linear && !plan.trajectory()))
        return false; // A requested fitted mode must not pass via discrete fallback.
    MovementState state;
    state.position = path.points.front().position;
    const auto initial = fixture.local(state.position);
    float maximumX = initial.x, maximumY = initial.y;
    bool corrected = false;
    constexpr float dt = 1.F / 32;
    for (std::size_t step = 0; step < 4096; ++step) {
        auto local = fixture.local(state.position);
        if (fixture.perturbed && !corrected && distance(local, initial) > 1) {
            // More than half the returning-leg separation: the other branch is
            // now nearer, but the host observation grants no prefix consumption.
            local.y += .1875F;
            state.position = fixture.world(local);
            corrected = true;
        }
        const auto command = controller.update(state, dt);
        if (!command.valid
            || !motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                        state.velocity,
                                                        state.acceleration,
                                                        profile.maximumSpeed,
                                                        profile.maximumAcceleration,
                                                        profile.maximumDeceleration,
                                                        profile.maximumJerk,
                                                        dt))
            return false;
        const auto next = integrateKinematicPosition(state.position, command.desiredVelocity, dt);
        if (!support->permitsSegment(state.position, next, plan.clearanceRadius()))
            return false;
        motion_detail::applyCommand(state, command, dt);
        local = fixture.local(state.position);
        maximumX = std::max(maximumX, local.x);
        maximumY = std::max(maximumY, local.y);
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return distance(state.position, path.points.back().position)
                       <= settings.waypointTolerance
                   && (fixture.returning ? maximumX > 1 : maximumY > 1)
                   && (!fixture.perturbed || corrected);
    }
    return false;
}
bool crossedJourneyVariants(SmoothingMode mode, bool returning, bool reversed, std::size_t& count) {
    for (float scale : {.5F, 4.F})
        for (float reach : {.25F, 8.F})
            for (bool perturbed : {false, true})
                for (bool vertical : {false, true}) {
                    if (!crossedJourney(
                            {mode, returning, reversed, scale, reach, perturbed, vertical})) {
                        std::cerr << "Crossed journey: mode=" << static_cast<unsigned>(mode)
                                  << " returning=" << returning << " reversed=" << reversed
                                  << " scale=" << scale << " reach=" << reach
                                  << " perturbed=" << perturbed << " vertical=" << vertical << '\n';
                        return false;
                    }
                    ++count;
                }
    return true;
}
bool orderedCrossedJourneys() {
    std::size_t count{};
    for (auto mode : {SmoothingMode::linear,
                      SmoothingMode::cubicHermite,
                      SmoothingMode::centripetalCatmullRom,
                      SmoothingMode::naturalCubicSpline})
        for (bool returning : {false, true})
            for (bool reversed : {false, true})
                if (!crossedJourneyVariants(mode, returning, reversed, count))
                    return false;
    std::cout << "ordered_crossed_journeys=" << count << '\n';
    return true;
}
void noTargetBrakeVariants(Vec3 normal, Vec3 tangent) {
    for (float sign : {-1.F, 1.F})
        for (float scale : {.5F, 1.F, 2.F})
            for (bool accelerating : {false, true})
                for (auto mode : {SmoothingMode::linear, SmoothingMode::cubicHermite})
                    noTargetBrake(normal * sign, tangent, scale, accelerating, mode);
}
bool supportRecoveryVariants() {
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
    try {
        for (std::size_t axis = 0; axis < normals.size(); ++axis)
            noTargetBrakeVariants(normals[axis], tangents[axis]);
    } catch (const std::exception& e) {
        std::cerr << "Independent braking recovery failed: " << e.what() << '\n';
        return false;
    }
    return true;
}
} // namespace
bool controllerRecoveryContracts() {
    if (!terminalStateJourneys())
        return false;
    if (!brakingLatticeVariants())
        return false;
    if (!orderedLoopStarts() || !orderedLoopJourneys() || !orderedCrossedJourneys())
        return false;
    return supportRecoveryVariants();
}
