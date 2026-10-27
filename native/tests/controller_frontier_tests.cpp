#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/constraints/stationary_sphere_chord.h>
#include <rgn/motion/control/command_application.h>
#include <rgn/motion/control/controller_intent_access.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/movement_prediction_mode.h>
#include <rgn/motion/control/schedule/tracking_preview_workspace.h>
#include <rgn/motion/following/navigation_path_follower.h>
#include <rgn/motion/following/navigation_progress_monitor.h>
#include <rgn/motion/following/tracking_intent.h>
#include <rgn/motion/models/navigation_support_state.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/ground_frontier_fixture.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <utility>

namespace {
using namespace rgn;
struct Frame {
    float scale;
    unsigned turn;
    bool translated;
    Vec3 vector(Vec3 value) const {
        for (unsigned i = 0; i < turn; ++i)
            value = {-value.y, value.x, value.z};
        return value * scale;
    }
    Vec3 position(Vec3 value) const {
        return vector(value) + (translated ? Vec3{64, -32, 8} : Vec3{});
    }
};
class BendObstacle final : public TrajectoryConstraint {
public:
    explicit BendObstacle(Frame frame)
        : center_(frame.position({-.3F, 1, 0})), radius_(.25F * frame.scale) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 1, 0};
    }
    bool contains(Vec3 point) const override {
        return permitsSegment(point, point, 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        ++calls;
        const motion_detail::StationarySphereChord chord(from, to, {}, radius);
        return chord.finite() && chord.pair(center_, {}, radius_).narrowSeparated();
    }
    mutable std::size_t calls{};

private:
    Vec3 center_;
    float radius_;
};
Path bendPath(Frame frame, unsigned duplicates) {
    Path path;
    path.points.push_back({frame.position({-1, 0, 0})});
    for (unsigned i = 0; i <= duplicates; ++i)
        path.points.push_back({frame.position({0, 0, 0})});
    path.points.push_back({frame.position({0, 2, 0})});
    path.points.push_back({frame.position({0, 4, 0})});
    return path;
}
motion_detail::TrackingIntent prepare(NavigationPathFollower& follower,
                                      Frame frame,
                                      Vec3 position,
                                      const TrajectoryConstraint& support) {
    return motion_detail::PathTrackingProducer::follow(
        follower, frame.position(position), {}, 1.F / 32, &support, 0, 8, false);
}
bool close(float a, float b, float scale) {
    return std::abs(a - b) <= .00002F * scale;
}
bool frontierCase(Frame frame, unsigned duplicates, bool shared) {
    const auto path = bendPath(frame, duplicates);
    NavigationPathFollower follower(
        {.25F * frame.scale, 2 * frame.scale, frame.scale, 8 * frame.scale, 2 * frame.scale});
    const auto source = std::make_shared<const Path>(path);
    if (!(shared ? follower.setSharedPath(source) : follower.setPath(path)))
        return false;
    BendObstacle support(frame);
    static_cast<void>(prepare(follower, frame, {-1, 0, 0}, support));
    const auto retained = prepare(follower, frame, {-.2F, 0, 0}, support);
    if (!retained.motion.valid || follower.cursor() != duplicates + 1)
        return false;
    auto copied = follower;
    support.calls = 0;
    const auto consumed = prepare(follower, frame, {-.05F, 0, 0}, support);
    const auto calls = support.calls;
    const auto copy = prepare(copied, frame, {-.05F, 0, 0}, support);
    if (!consumed.motion.valid || follower.cursor() != duplicates + 2 || !consumed.approach
        || !copy.approach || !close(consumed.approach->distance, .05F * frame.scale, frame.scale)
        || consumed.approach->distance != copy.approach->distance || calls > duplicates + 4)
        return false;
    const auto passed = prepare(follower, frame, {0, .2F, 0}, support);
    if (!passed.motion.valid || passed.approachSpeedLimit() < frame.scale)
        return false;
    // Successful replacement/clear retire the hint, failed admission preserves it.
    Path invalid = path;
    invalid.points.clear();
    if (copied.setPath(invalid))
        return false;
    const auto preserved = prepare(copied, frame, {-.05F, 0, 0}, support);
    if (!preserved.approach || preserved.approach->distance != copy.approach->distance)
        return false;
    auto cleared = copied;
    cleared.clear();
    if (cleared.hasPath() || !copied.setPath(path))
        return false;
    const auto replaced = prepare(copied, frame, {-.05F, 0, 0}, support);
    return replaced.motion.valid && replaced.approachSpeedLimit() > consumed.approachSpeedLimit();
}
bool preparationContracts() {
    unsigned count{};
    for (float scale : {.25F, 1.F, 4.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (bool translated : {false, true})
                for (unsigned duplicates : {0U, 3U})
                    for (bool shared : {false, true}) {
                        if (!frontierCase({scale, turn, translated}, duplicates, shared)) {
                            std::cerr << "Retained approach lost across cursor handover\n";
                            return false;
                        }
                        ++count;
                    }
    std::cout << "retained_frontier_variants=" << count << '\n';
    return true;
}
MovementCommand intent(MovementController& owner, Vec3 position) {
    MovementState state;
    state.position = position;
    return motion_detail::ControllerIntentAccess::follow(owner, state, 1.F / 32, false);
}
bool checkpointContract(bool release) {
    const Frame frame{1, 0, false};
    const auto support = std::make_shared<BendObstacle>(frame);
    MovementControllerSettings settings;
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    const auto plan =
        MotionPlan::buildConstrained(bendPath(frame, 0), support, 0, settings.motionPlan);
    MovementController tested({}, settings), control({}, settings);
    if (!tested.setMotionPlan(plan, false) || !control.setMotionPlan(plan, false))
        return false;
    for (auto* owner : {&tested, &control}) {
        static_cast<void>(intent(*owner, {-1, 0, 0}));
        if (release)
            static_cast<void>(intent(*owner, {-.2F, 0, 0}));
    }
    {
        motion_detail::ControllerStepTransaction transaction(tested);
        static_cast<void>(intent(tested, release ? Vec3{0, .2F, 0} : Vec3{-.2F, 0, 0}));
    }
    const auto result = intent(tested, {-.05F, 0, 0});
    const auto expected = intent(control, {-.05F, 0, 0});
    return result.valid && expected.valid && result.target == expected.target
           && result.desiredVelocity == expected.desiredVelocity
           && result.remainingDistance == expected.remainingDistance;
}
Path transformedGround(Frame frame) {
    auto path = test::capturedGroundFrontierPath();
    auto snapshot =
        std::make_shared<NavigationCorridorSnapshot>(*path.topology.front().geometry.snapshot);
    const auto position = [&](Vec3 value) {
        return frame.vector(frame.translated ? value - Vec3{5050, 5024, 0} : value);
    };
    for (auto& point : path.points) {
        point.position = position(point.position);
        point.direction = frame.vector(point.direction) / frame.scale;
        point.facingDirection = frame.vector(point.facingDirection) / frame.scale;
        point.clearance *= frame.scale;
        point.curvature /= frame.scale;
        point.recommendedSpeed *= frame.scale;
    }
    for (auto& vertex : snapshot->vertices)
        vertex = position(vertex);
    snapshot->bakedAgentRadius *= frame.scale;
    snapshot->bakedAgentHeight *= frame.scale;
    snapshot->bakedVerticalResolution *= frame.scale;
    path.topology.front().geometry.snapshot = std::move(snapshot);
    path.length = pathLength(path);
    return path;
}
enum class JourneyOutcome {
    failed,
    arrived,
    held
};
JourneyOutcome physicalJourney(Frame frame, MovementPredictionMode mode) {
    const auto path = transformedGround(frame);
    NavigationAgentProfile profile;
    profile.radius = 0;
    profile.height = 2 * frame.scale;
    profile.maximumSpeed = 4 * frame.scale;
    profile.maximumAcceleration = 12 * frame.scale;
    profile.maximumDeceleration = 16 * frame.scale;
    profile.maximumJerk = 96 * frame.scale;
    MovementControllerSettings settings;
    settings.prediction(mode);
    settings.waypointTolerance *= frame.scale;
    settings.lookAheadDistance *= frame.scale;
    settings.slowdownDistance *= frame.scale;
    settings.motionPlan.maximumSurfaceDeviation *= frame.scale;
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    const auto plan =
        MotionPlan::buildGround(path, profile.radius, profile.height, settings.motionPlan);
    MovementController owner(profile, settings), rolling(profile, settings);
    if (plan.status() != MotionPlanStatus::discrete || !plan.constraint()
        || !owner.setMotionPlan(plan) || !rolling.setMotionPlan(plan))
        return JourneyOutcome::failed;
    constexpr float dt = 1.F / 32;
    motion_detail::TrackingPreviewWorkspace preview(rolling, dt);
    MovementState state;
    state.position = path.points.front().position;
    state.support = NavigationSupportState::supported;
    for (unsigned step = 0; step < 4096; ++step) {
        const auto command = owner.update(state, dt);
        const auto cached = preview.update(state);
        if (!command.valid || !cached.valid || command.desiredVelocity != cached.desiredVelocity
            || command.target != cached.target || command.reachedPathEnd != cached.reachedPathEnd
            || owner.progress().pathPointIndex != rolling.progress().pathPointIndex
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
                                                        dt)) {
            std::cerr << "step=" << step << " valid=" << command.valid << " cached=" << cached.valid
                      << " pose=" << state.position.x << ',' << state.position.y << ','
                      << state.position.z << " speed=" << state.velocity.length() << '\n';
            return JourneyOutcome::failed;
        }
        motion_detail::applyCommand(state, command, dt);
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return distance(state.position, path.points.back().position)
                           <= settings.waypointTolerance
                       ? JourneyOutcome::arrived
                       : JourneyOutcome::failed;
        // A braking-prefix certificate promises only its bounded stopping
        // continuation. It may hold; this is a reported limitation, never arrival.
        // Tracking is required to complete these same captured routes below.
        if (state.velocity == Vec3{} && state.acceleration == Vec3{} && !command.reachedPathEnd
            && !owner.isBraking() && owner.progress().status == NavigationProgressStatus::stalled
            && rolling.progress().status == NavigationProgressStatus::stalled)
            return JourneyOutcome::held;
    }
    std::cerr << "Journey cap: pose=" << state.position.x << ',' << state.position.y << ','
              << state.position.z << " velocity=" << state.velocity.length()
              << " remaining=" << distance(state.position, path.points.back().position) << '\n';
    return JourneyOutcome::failed;
}
bool physicalContracts() {
    bool ok = true;
    unsigned arrived{}, held{};
    for (float scale : {.5F, 1.F, 2.F})
        for (unsigned turn : {0U, 1U})
            for (bool recenter : {false, true})
                for (const auto mode :
                     {MovementPredictionMode::tracking, MovementPredictionMode::brakingPrefix}) {
                    const auto outcome = physicalJourney({scale, turn, recenter}, mode);
                    if (outcome == JourneyOutcome::arrived)
                        ++arrived;
                    // The six recentered braking-prefix journeys already arrive:
                    // a new hold there must fail instead of passing as bounded refusal.
                    else if (outcome == JourneyOutcome::held
                             && mode == MovementPredictionMode::brakingPrefix && !recenter)
                        ++held;
                    else {
                        std::cerr << "Ground frontier journey failed: scale=" << scale
                                  << " turn=" << turn << " recenter=" << recenter
                                  << " mode=" << static_cast<int>(mode) << '\n';
                        ok = false;
                    }
                }
    std::cout << "ground_frontier_arrivals=" << arrived << " braking_prefix_holds=" << held << '\n';
    return ok;
}
} // namespace
int main() {
    if (!preparationContracts() || !checkpointContract(false) || !checkpointContract(true)
        || !physicalContracts())
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
