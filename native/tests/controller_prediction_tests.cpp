#include "controller_prediction_tests.h"

#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/schedule/tracking_preview_workspace.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/ground_discrete_prediction_fixture.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
namespace {
using namespace rgn;
// Two fixed spheres and four knots retain the original Ground overshoot while
// excluding routing, Studio ownership, other moving agents and terrain
// adapters. The route is geometrically certified; the old preview still drives
// the body into an unavoidable next-step refusal. Test literals are captured
// fixture data.
class CornerSpheres final : public TrajectoryConstraint {
public:
    std::array<Vec3, 2> centers;
    float radius;
    mutable std::size_t calls{};
    std::size_t throwAt{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 1, 0};
    }
    bool contains(Vec3 point) const override {
        return permitsSegment(point, point, 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float clearance) const override {
        ++calls;
        if (throwAt && calls == throwAt)
            throw std::runtime_error("prediction oracle failure");
        const motion_detail::StationarySphereChord chord(from, to, {}, clearance);
        for (const auto center : centers)
            if (!chord.pair(center, {}, radius).narrowSeparated())
                return false;
        return true;
    }
};
struct CornerVariant {
    float scale;
    unsigned turn;
    unsigned plane;
    bool reverse;
};
struct CornerFixture {
    std::shared_ptr<CornerSpheres> support;
    NavigationAgentProfile profile;
    MovementControllerSettings settings;
    MotionPlan plan;
    Vec3 start;
    Vec3 goal;
};
CornerFixture cornerFixture(const CornerVariant& variant) {
    const auto [scale, turn, plane, reverse] = variant;
    const auto pose = [&](Vec3 point) {
        for (unsigned i = 0; i < turn; ++i)
            point = {-point.y, point.x, point.z};
        for (unsigned i = 0; i < plane; ++i)
            point = {point.z, point.x, point.y};
        return point * scale;
    };
    auto support = std::make_shared<CornerSpheres>();
    support->radius = .3F * scale;
    support->centers = {pose({-13.762142181396484F, .6224640607833862F, .20000004768371582F}),
                        pose({-13.757830619812012F, -.5910159349441528F, .20000004768371582F})};
    if (reverse)
        std::swap(support->centers[0], support->centers[1]);
    Path path;
    for (const auto point :
         std::array{Vec3{-13.17184829711914F, 1.4781743288040161F, .20000004768371582F},
                    Vec3{-13.132715225219727F, .03409876301884651F, .20000004768371582F},
                    Vec3{-14.38725757598877F, -.0026506755966693163F, .20000004768371582F},
                    Vec3{-15.199999809265137F, .6000000238418579F, .20000004768371582F}})
        path.points.push_back({pose(point)});
    const auto goal = path.points.back().position;
    MovementControllerSettings settings;
    settings.arrivalRadius(.25F * scale);
    settings.lookAheadDistance = 2 * scale;
    settings.slowdownDistance = 2 * scale;
    settings.waypointTolerance = .25F * scale;
    settings.motionPlan.fitting.agentRadius = support->radius;
    settings.motionPlan.fitting.maximumCurveDeviation = .025F * scale;
    settings.motionPlan.fitting.maximumChordLength = .5F * scale;
    settings.motionPlan.smoothing.mode = SmoothingMode::cubicHermite;
    NavigationAgentProfile profile;
    profile.radius = support->radius;
    profile.height = .6F * scale;
    profile.maximumSpeed = 3 * scale;
    profile.maximumAcceleration = 8 * scale;
    profile.maximumDeceleration = 12 * scale;
    profile.maximumJerk = 64 * scale;
    const auto plan = MotionPlan::buildConstrained(path, support, 0, settings.motionPlan);
    if (plan.status() != MotionPlanStatus::certifiedProvider)
        throw std::runtime_error("captured corner was not geometrically certified");
    return {support, profile, settings, plan, path.points.front().position, goal};
}
bool sameCommand(const MovementCommand&, const MovementCommand&);
bool sameProgress(const MovementController& first, const MovementController& second) {
    const auto a = first.progress(), b = second.progress();
    return a.status == b.status && a.secondsWithoutProgress == b.secondsWithoutProgress
           && a.referenceRemainingDistance == b.referenceRemainingDistance
           && a.pathPointIndex == b.pathPointIndex;
}
bool trackingCorner(const CornerVariant& variant, MovementPredictionMode mode) {
    auto fixture = cornerFixture(variant);
    fixture.settings.prediction(mode);
    const auto& [support, profile, settings, plan, start, goal] = fixture;
    MovementController controller(profile, settings), rolling(profile, settings);
    if (!controller.setMotionPlan(plan) || !rolling.setMotionPlan(plan))
        return false;
    MovementState state;
    state.position = start;
    constexpr float dt = 1.F / 60;
    motion_detail::TrackingPreviewWorkspace preview(rolling, dt);
    for (std::size_t step = 0; step < 3200; ++step) {
        const auto command = controller.update(state, dt);
        if (!command.valid || controller.isBraking() || !sameCommand(command, preview.update(state))
            || !sameProgress(controller, rolling))
            return false;
        const auto next = integrateKinematicPosition(state.position, command.desiredVelocity, dt);
        if (!support->permitsSegment(state.position, next, plan.clearanceRadius())
            || !motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                        state.velocity,
                                                        state.acceleration,
                                                        profile.maximumSpeed,
                                                        profile.maximumAcceleration,
                                                        profile.maximumDeceleration,
                                                        profile.maximumJerk,
                                                        dt))
            return false;
        motion_detail::applyCommand(state, command, dt);
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return distance(state.position, goal) <= settings.arrivalTolerance;
    }
    return false;
}
bool sameCommand(const MovementCommand& first, const MovementCommand& second) {
    return first.desiredDirection == second.desiredDirection
           && first.desiredVelocity == second.desiredVelocity
           && first.desiredAcceleration == second.desiredAcceleration
           && first.desiredJerk == second.desiredJerk
           && first.desiredForward == second.desiredForward && first.desiredUp == second.desiredUp
           && first.target == second.target && first.desiredSpeed == second.desiredSpeed
           && first.remainingDistance == second.remainingDistance
           && first.pathPointIndex == second.pathPointIndex
           && first.reachedPathEnd == second.reachedPathEnd && first.valid == second.valid;
}
class BoundedQuerySupport final : public TrajectoryConstraint {
public:
    mutable std::size_t calls{};
    std::size_t maximum{std::numeric_limits<std::size_t>::max()};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 1, 0};
    }
    bool contains(Vec3 point) const override {
        return point.finite();
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        return ++calls <= maximum && contains(from) && contains(to) && radius >= 0;
    }
};
bool terminalForecastStopsAtRest(MovementPredictionMode mode) {
    auto support = std::make_shared<BoundedQuerySupport>();
    MovementControllerSettings settings;
    settings.predictionSteps(4096).arrivalRadius(.25F).prediction(mode);
    settings.motionPlan.smoothing.mode = SmoothingMode::cubicHermite;
    Path path;
    path.points = {{{0, 0, 0}}, {{.4F, 0, 0}}};
    const auto plan = MotionPlan::buildConstrained(path, support, .3F, settings.motionPlan);
    MovementController controller({}, settings);
    if (!controller.setMotionPlan(plan) || !controller.hasTrajectory())
        return false;
    // One operation's host query allowance begins after immutable plan fitting.
    support->calls = 0;
    support->maximum = 1000;
    const auto command = controller.update({}, 1.F / 60);
    return command.valid && !command.reachedPathEnd && support->calls < support->maximum;
}
// Compare complete commands/progress, not only arrival. A forced oracle throw
// a one-ULP observation correction and a sign-only zero change must discard it.
bool rollingPreviewRecovery(std::size_t predictionSteps) {
    const auto fixture = cornerFixture({1, 0, 0, false});
    auto settings = fixture.settings;
    settings.predictionSteps(predictionSteps);
    MovementController reference(fixture.profile, settings), rolling(fixture.profile, settings);
    if (!reference.setMotionPlan(fixture.plan) || !rolling.setMotionPlan(fixture.plan))
        return false;
    constexpr float dt = 1.F / 60;
    motion_detail::TrackingPreviewWorkspace preview(rolling, dt);
    MovementState state;
    state.position = fixture.start;
    std::size_t ordinaryQueries{}, rollingQueries{};
    for (std::size_t step = 0; step < 24; ++step) {
        if (step == 8) {
            fixture.support->throwAt = fixture.support->calls + 1;
            bool caught{};
            try {
                static_cast<void>(preview.update(state));
            } catch (const std::runtime_error&) {
                caught = true;
            }
            fixture.support->throwAt = 0;
            if (!caught)
                return false;
        }
        if (step == 16)
            state.position.y =
                std::nextafter(state.position.y, std::numeric_limits<float>::infinity());
        if (step == 20)
            state.up.y = std::signbit(state.up.y) ? 0.F : -0.F;
        auto before = fixture.support->calls;
        const auto expected = reference.update(state, dt);
        const auto fullQueries = fixture.support->calls - before;
        ordinaryQueries += fullQueries;
        before = fixture.support->calls;
        const auto actual = preview.update(state);
        const auto cachedQueries = fixture.support->calls - before;
        rollingQueries += cachedQueries;
        if (!expected.valid || !sameCommand(expected, actual) || !sameProgress(reference, rolling)
            || ((step == 8 || step == 16 || step == 20) && cachedQueries != fullQueries))
            return false;
        motion_detail::applyCommand(state, expected, dt);
    }
    // At N=2 both implementations need exactly one future step: there is no
    // overlapping future work to remove. Savings begin with N>2.
    return predictionSteps <= 2 ? ordinaryQueries == rollingQueries
                                : rollingQueries < ordinaryQueries;
}
// A horizon of zero disables prediction; one admits only the already certified
// candidate. Both must match reactive stepping until its first physical refusal.
// Stop before fallback: certified recovery from an invalid raw step is separate.
bool reactivePredictionBudget(std::size_t limit, MovementPredictionMode mode) {
    auto fixture = cornerFixture({1, 0, 0, false});
    fixture.settings.predictionSteps(limit).prediction(mode);
    MovementController controller(fixture.profile, fixture.settings);
    if (!controller.setMotionPlan(fixture.plan))
        return false;
    auto raw = snapshotMotionController(controller);
    if (!raw || raw->predictionMode() != mode)
        return false;
    MovementState state;
    state.position = fixture.start;
    constexpr float dt = 1.F / 60;
    for (std::size_t step = 0; step < 3200; ++step) {
        const auto expected = motion_detail::ControllerIntentAccess::step(raw.value(), state, dt);
        if (!expected.valid)
            return step > 0;
        const auto actual = controller.update(state, dt);
        if (!sameCommand(actual, expected))
            return false;
        motion_detail::applyCommand(state, actual, dt);
    }
    return false;
}
bool speculativeFailureRollback(MovementPredictionMode mode) {
    auto fixture = cornerFixture({1, 0, 0, false});
    fixture.settings.prediction(mode);
    const auto sample = fixture.plan.trajectory()->sampleNormalized(.25F);
    if (!sample)
        return false;
    MovementState displaced;
    displaced.position = sample->position;
    auto one = fixture.settings;
    one.predictionSteps(1);
    MovementController baseline(fixture.profile, one);
    if (!baseline.setMotionPlan(fixture.plan))
        return false;
    fixture.support->calls = 0;
    if (!baseline.update(displaced, 1.F / 60).valid)
        return false;
    const auto nominalCalls = fixture.support->calls;
    auto two = fixture.settings;
    two.predictionSteps(2);
    MovementController controller(fixture.profile, two), fresh(fixture.profile, two);
    if (!controller.setMotionPlan(fixture.plan) || !fresh.setMotionPlan(fixture.plan))
        return false;
    const auto before = controller.progress();
    fixture.support->calls = 0;
    fixture.support->throwAt = nominalCalls + 1;
    bool caught = false;
    try {
        static_cast<void>(controller.update(displaced, 1.F / 60));
    } catch (const std::runtime_error& error) {
        caught = std::string_view(error.what()) == "prediction oracle failure";
    }
    if (!caught || fixture.support->calls != fixture.support->throwAt)
        return false;
    fixture.support->throwAt = 0;
    const auto after = controller.progress();
    if (before.status != after.status || before.pathPointIndex != after.pathPointIndex
        || before.referenceRemainingDistance != after.referenceRemainingDistance
        || before.secondsWithoutProgress != after.secondsWithoutProgress)
        return false;
    // Re-observe the original start to expose a leaked speculative curve cursor.
    MovementState initial;
    initial.position = fixture.start;
    return sameCommand(controller.update(initial, 1.F / 60), fresh.update(initial, 1.F / 60));
}
// The same configured forecast must cover retained discrete support. A rejected
// nominal prefix cannot be retried unchanged as an unverified curve recovery.
bool discreteGroundPrediction(
    float scale, unsigned turn, bool recenter, MovementPredictionMode mode, std::size_t horizon) {
    const auto vector = [&](Vec3 value) {
        for (unsigned i = 0; i < turn; ++i)
            value = {-value.y, value.x, value.z};
        return value * scale;
    };
    const auto position = [&](Vec3 value) {
        return vector(recenter ? value - Vec3{5056, 5064, 0} : value);
    };
    auto path = rgn::test::capturedGroundDiscretePredictionPath();
    auto snapshot =
        std::make_shared<NavigationCorridorSnapshot>(*path.topology.front().geometry.snapshot);
    for (auto& vertex : snapshot->vertices)
        vertex = position(vertex);
    snapshot->bakedAgentRadius *= scale;
    snapshot->bakedAgentHeight *= scale;
    snapshot->bakedVerticalResolution *= scale;
    path.topology.front().geometry.snapshot = std::move(snapshot);
    for (auto& point : path.points) {
        point.position = position(point.position);
        point.recommendedSpeed *= scale;
    }
    path.length = pathLength(path);
    NavigationAgentProfile profile;
    profile.radius = 0;
    profile.height = 2 * scale;
    profile.maximumSpeed = 4 * scale;
    profile.maximumAcceleration = 12 * scale;
    profile.maximumDeceleration = 16 * scale;
    profile.maximumJerk = 96 * scale;
    MovementControllerSettings settings;
    settings.prediction(mode).predictionSteps(horizon);
    settings.waypointTolerance *= scale;
    settings.lookAheadDistance *= scale;
    settings.slowdownDistance *= scale;
    settings.progress.minimumProgressDistance *= scale;
    settings.motionPlan.maximumSurfaceDeviation *= scale;
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    const auto plan =
        MotionPlan::buildGround(path, profile.radius, profile.height, settings.motionPlan);
    MovementController controller(profile, settings), rolling(profile, settings);
    if (plan.status() != MotionPlanStatus::discrete || !controller.setMotionPlan(plan, false)
        || controller.hasTrajectory() || !plan.constraint() || !rolling.setMotionPlan(plan, false))
        return false;
    constexpr float dt = 1.F / 32;
    MovementState initial;
    initial.position = path.points.front().position;
    initial.forward = vector({1, 0, 0}).normalized();
    if (!controller.update(initial, dt).valid || !rolling.update(initial, dt).valid)
        return false;
    motion_detail::TrackingPreviewWorkspace preview(rolling, dt);
    // Consume the first ordered waypoint, then supply a later host observation.
    // Positions, velocities and accelerations are independent physical observations.
    MovementState state;
    state.position = position({5054.11963F, 5065.46582F, -1.89897943F});
    state.velocity = vector({-.151923746F, -.653329849F, -.218003005F});
    state.acceleration = vector({-.643254757F, -2.74221992F, .5434618F});
    state.forward = initial.forward;
    state.support = NavigationSupportState::supported;
    for (std::size_t step = 0; step < 1024; ++step) {
        auto raw = snapshotMotionController(controller);
        if (!raw)
            return false;
        const auto reactive = motion_detail::ControllerIntentAccess::step(*raw, state, dt);
        if (horizon <= 1 && !reactive.valid)
            return step > 0
                   && !controller.update(state, dt).valid; // Preserve the reactive refusal.
        const auto command = controller.update(state, dt);
        if (!command.valid || !sameCommand(command, preview.update(state))
            || !sameProgress(controller, rolling)
            || (horizon <= 1 && !sameCommand(command, reactive))
            || !plan.constraint()->permitsSegment(
                state.position,
                integrateKinematicPosition(state.position, command.desiredVelocity, dt),
                plan.clearanceRadius())
            || !motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                        state.velocity,
                                                        state.acceleration,
                                                        profile.maximumSpeed,
                                                        profile.maximumAcceleration,
                                                        profile.maximumDeceleration,
                                                        profile.maximumJerk,
                                                        dt))
            return false;
        motion_detail::applyCommand(state, command, dt);
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return horizon > 1
                   && distance(state.position, path.points.back().position)
                          <= settings.waypointTolerance;
    }
    return false;
}
} // namespace
bool controllerPredictionContracts() {
    for (const auto mode :
         {MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix})
        if (!reactivePredictionBudget(0, mode) || !reactivePredictionBudget(1, mode)
            || !speculativeFailureRollback(mode) || !terminalForecastStopsAtRest(mode)) {
            std::cerr << "Prediction budget or rollback contract failed: mode="
                      << static_cast<int>(mode) << '\n';
            return false;
        }
    for (const auto mode :
         {MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix}) {
        for (const auto horizon : std::array<std::size_t, 2>{0, 1})
            if (!discreteGroundPrediction(1, 0, false, mode, horizon))
                return false;
        for (float scale : {.5F, 1.F, 2.F})
            for (unsigned turn = 0; turn < 4; ++turn)
                for (bool recenter : {false, true})
                    if (!discreteGroundPrediction(scale, turn, recenter, mode, 32)) {
                        std::cerr << "Discrete prediction failed: scale=" << scale
                                  << " turn=" << turn << " recenter=" << recenter
                                  << " mode=" << static_cast<int>(mode) << '\n';
                        return false;
                    }
    }
    MovementControllerSettings unknown;
    // Unknown but representable int32 identity: this regression must keep testing refusal.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    unknown.prediction(static_cast<MovementPredictionMode>(-1));
    if (unknown.valid() || MovementController({}, unknown).valid()
        || movementPredictionSupportsDriven(MovementPredictionMode::brakingPrefix)
        || !movementPredictionSupportsDriven(MovementPredictionMode::tracking))
        return false;
    for (const auto horizon : std::array<std::size_t, 5>{0, 1, 2, 8, 32})
        if (!rollingPreviewRecovery(horizon)) {
            std::cerr << "Rolling prediction failed: horizon=" << horizon << '\n';
            return false;
        }
    for (const auto mode :
         {MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix})
        for (float scale : {.5F, 1.F, 2.F})
            for (unsigned turn = 0; turn < 4; ++turn)
                for (unsigned plane = 0; plane < 3; ++plane)
                    for (bool reverse : {false, true})
                        if (!trackingCorner({scale, turn, plane, reverse}, mode)) {
                            std::cerr << "Tracking prediction failed: scale=" << scale
                                      << " turn=" << turn << " plane=" << plane
                                      << " reverse=" << reverse
                                      << " mode=" << static_cast<int>(mode) << '\n';
                            return false;
                        }
    return true;
}
