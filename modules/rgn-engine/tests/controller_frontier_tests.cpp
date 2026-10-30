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
#include <limits>
#include <memory>
#include <string_view>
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
                    else {
                        // Every captured variant now arrives under its selected
                        // policy. Keep holds as diagnostics, never accepted results.
                        if (outcome == JourneyOutcome::held)
                            ++held;
                        std::cerr << "Ground frontier journey failed: scale=" << scale
                                  << " turn=" << turn << " recenter=" << recenter
                                  << " mode=" << static_cast<int>(mode) << '\n';
                        ok = false;
                    }
                }
    std::cout << "ground_frontier_arrivals=" << arrived << " braking_prefix_holds=" << held << '\n';
    return ok;
}
// Two supported half-spaces meet at a corner. A chord cutting their missing
// quadrant is refused; Z stays free. This is geometry, not a host projection.
class QuantizedCorner final : public TrajectoryConstraint {
public:
    QuantizedCorner(Frame frame, Vec3 corner, bool verticalGate)
        : corner_(corner), x_(frame.vector({1, 0, 0}) / frame.scale),
          y_(frame.vector({0, 1, 0}) / frame.scale), verticalGate_(verticalGate) {}
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::ground, 1, 0};
    }
    Vec3 local(Vec3 point) const {
        return {dot(point - corner_, x_), dot(point - corner_, y_), point.z - corner_.z};
    }
    bool contains(Vec3 point) const override {
        const auto value = local(point);
        return point.finite() && (value.x >= 0 || value.y >= 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        if (radius != 0 || !contains(from) || !contains(to))
            return false;
        // A separate geometric control permits vertical travel below the ledge,
        // but rejects horizontal travel there. The nominal supported hold must
        // survive a refused numerical proposal; no physical observation is reset.
        if (verticalGate_ && to.z < corner_.z && (from.x != to.x || from.y != to.y))
            return false;
        const auto a = local(from), b = local(to);
        if ((a.x >= 0 && b.x >= 0) || (a.y >= 0 && b.y >= 0))
            return true;
        const double crossing = -double(a.x) / (double(b.x) - double(a.x));
        return double(a.y) + crossing * (double(b.y) - double(a.y)) >= 0;
    }

private:
    Vec3 corner_, x_, y_;
    bool verticalGate_;
};
bool quantizedFilteredCase(Frame frame, float dt, bool gate, bool expectProgress) {
    const auto corner = frame.position({1.25F, 1.5F, .05F});
    Path path;
    path.points = {
        {corner + frame.vector({1, -1, 0})}, {corner}, {corner + frame.vector({-1, 0, 0})}};
    NavigationAgentProfile profile;
    profile.maximumSpeed = 2 * frame.scale;
    profile.maximumAcceleration = 32 * frame.scale;
    profile.maximumDeceleration = 32 * frame.scale;
    profile.maximumJerk = 2048 * frame.scale;
    MovementControllerSettings settings;
    settings.maximumPredictionSteps = 0;
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    const auto support = std::make_shared<QuantizedCorner>(frame, corner, gate);
    const auto plan = MotionPlan::buildConstrained(path, support, 0, settings.motionPlan);
    MovementController owner(profile, settings);
    if (!owner.setMotionPlan(plan, false))
        return false;
    MovementState observed;
    observed.position = path.points.front().position;
    if (!owner.update(observed, dt).valid)
        return false;
    const auto incoming = frame.vector({1, -1, 0});
    const auto adjacent = [](float origin, float direction) {
        return direction == 0
                   ? origin
                   : std::nextafter(
                         origin, std::copysign(std::numeric_limits<float>::infinity(), direction));
    };
    observed.position = {adjacent(corner.x, incoming.x),
                         adjacent(corner.y, incoming.y),
                         frame.position({0, 0, 0}).z};
    const auto original = observed;
    const auto command = owner.update(observed, dt);
    const auto next = integrateKinematicPosition(observed.position, command.desiredVelocity, dt);
    const auto beforeLocal = support->local(observed.position), afterLocal = support->local(next);
    const bool progress = afterLocal.x < beforeLocal.x && afterLocal.y > beforeLocal.y;
    const bool physical = motion_detail::permitsKinematicVelocity(command.desiredVelocity,
                                                                  observed.velocity,
                                                                  observed.acceleration,
                                                                  profile.maximumSpeed,
                                                                  profile.maximumAcceleration,
                                                                  profile.maximumDeceleration,
                                                                  profile.maximumJerk,
                                                                  dt);
    const bool geometry = support->permitsSegment(observed.position, next, 0);
    const bool unchanged = observed.position == original.position
                           && observed.velocity == original.velocity
                           && observed.acceleration == original.acceleration;
    if (!command.valid || !physical || !geometry || !unchanged || (expectProgress && !progress)
        || (gate && (next.x != observed.position.x || next.y != observed.position.y))) {
        std::cerr << "Filtered step failed: scale=" << frame.scale << " turn=" << frame.turn
                  << " translated=" << frame.translated << " dt=" << dt << " gate=" << gate
                  << " valid=" << command.valid << " progress=" << progress
                  << " physical=" << physical << " geometry=" << geometry << '\n';
        return false;
    }
    return true;
}
struct FilteredStepCounts {
    unsigned progress{}, guarded{}, limited{};
};
bool quantizedFilteredFrame(Frame frame, FilteredStepCounts& counts) {
    for (float dt : {1.F / 128, 1.F / 64, 1.F / 32}) {
        // Translated cases include thin V/A/J lenses: certify boundedness there,
        // without promising progress when the joint proposal cannot be admitted.
        const bool expectProgress = !frame.translated;
        if (!quantizedFilteredCase(frame, dt, false, expectProgress))
            return false;
        expectProgress ? ++counts.progress : ++counts.limited;
        if (dt != 1.F / 32) {
            if (!quantizedFilteredCase(frame, dt, true, false))
                return false;
            ++counts.guarded;
        }
    }
    return true;
}
bool quantizedFilteredSteps() {
    FilteredStepCounts count;
    for (float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (bool translated : {false, true})
                if (!quantizedFilteredFrame({scale, turn, translated}, count))
                    return false;
    std::cout << "filtered_step_progress_cases=" << count.progress
              << " geometric_refusals=" << count.guarded
              << " limited_envelope_controls=" << count.limited << '\n';
    return count.progress == 36 && count.guarded == 48 && count.limited == 36;
}

// Two planar regions meet at X=0. On the incoming side Y>=0; on the
// outgoing side Y>=X/4. Z is unconstrained. Crossing this concave boundary
// from Y=0 requires reaching the seam before turning downward, even though
// both source legs are valid. This is independent of any world/fixture name.
class SlopedSeam final : public TrajectoryConstraint {
public:
    explicit SlopedSeam(Frame frame) : frame_(frame), corner_(frame.position({0, 1.5F, .05F})) {}
    Vec3 local(Vec3 point) const {
        const auto offset = point - corner_;
        return {dot(offset, frame_.vector({1, 0, 0})) / frame_.scale,
                dot(offset, frame_.vector({0, 1, 0})) / frame_.scale,
                offset.z};
    }
    Vec3 corner() const { return corner_; }
    TrajectoryConstraintStamp stamp() const override { return {navigation_domains::ground, 1, 0}; }
    bool contains(Vec3 point) const override {
        const auto p = local(point);
        return point.finite() && p.y >= (p.x < 0 ? p.x / 4 : 0);
    }
    bool permitsSegment(Vec3 from, Vec3 to, float radius) const override {
        if (radius != 0 || !contains(from) || !contains(to))
            return false;
        const auto a = local(from), b = local(to);
        if ((a.x < 0 && b.x > 0) || (a.x > 0 && b.x < 0)) {
            const double seamY = double(a.y) + (double(b.y) - double(a.y))
                                                  * (-double(a.x) / (double(b.x) - double(a.x)));
            return seamY >= 0;
        }
        return true;
    }
private:
    Frame frame_;
    Vec3 corner_;
};

bool observedSeamCase(Frame frame, float dt) {
    const auto support = std::make_shared<SlopedSeam>(frame);
    const auto corner = support->corner();
    Path path;
    path.points = {{corner + frame.vector({1, 0, 0})}, {corner},
                   {corner + frame.vector({-1, -.25F, 0})}};
    NavigationAgentProfile profile;
    profile.maximumSpeed = 2 * frame.scale;
    profile.maximumAcceleration = profile.maximumDeceleration = 32 * frame.scale;
    profile.maximumJerk = 2048 * frame.scale;
    MovementControllerSettings settings;
    settings.maximumPredictionSteps = 0;
    settings.motionPlan.smoothing.mode = SmoothingMode::linear;
    MovementController owner(profile, settings);
    const auto plan = MotionPlan::buildConstrained(path, support, 0, settings.motionPlan);
    if (!owner.setMotionPlan(plan, false))
        return false;
    MovementState observed;
    observed.position = path.points.front().position;
    if (!owner.update(observed, dt).valid)
        return false;
    // A fresh host observation approaches the seam while a physical constraint
    // keeps its height below the navigation plane. The fixture's actuator applies
    // the XY command and retains that measured height; it never edits production
    // physics. The controller still certifies the complete Cartesian command.
    observed.position = corner + frame.vector({1.e-12F, 0, -.05F});
    for (unsigned tick = 0; tick < 16; ++tick) {
        const auto before = observed;
        const auto command = owner.update(observed, dt);
        auto actual = integrateKinematicPosition(observed.position, command.desiredVelocity, dt);
        const auto predicted = actual;
        actual.z = observed.position.z;
        if (!command.valid || observed.position != before.position || observed.velocity != before.velocity
            || !support->permitsSegment(observed.position, predicted, 0)
            || !support->permitsSegment(observed.position, actual, 0)
            || !motion_detail::permitsKinematicVelocity(command.desiredVelocity, observed.velocity,
                                                        observed.acceleration, profile.maximumSpeed,
                                                        profile.maximumAcceleration, profile.maximumDeceleration,
                                                        profile.maximumJerk, dt))
            return false;
        observed.position = actual;
        const auto velocity = Vec3{command.desiredVelocity.x, command.desiredVelocity.y, 0};
        observed.acceleration = (velocity - observed.velocity) / dt;
        observed.velocity = velocity;
        if (support->local(actual).x < 0)
            return true;
    }
    std::cerr << "Seam remains unconsumed: scale=" << frame.scale << " turn=" << frame.turn
              << " translated=" << frame.translated << " dt=" << dt << '\n';
    return false;
}

bool observedSeamContracts() {
    unsigned count{};
    bool passed = true;
    for (float scale : {.5F, 1.F, 2.F})
        for (unsigned turn = 0; turn < 4; ++turn)
            for (bool translated : {false, true})
                for (float dt : {1.F / 128, 1.F / 64, 1.F / 32}) {
                    passed = observedSeamCase({scale, turn, translated}, dt) && passed;
                    ++count;
                }
    std::cout << "observed_seam_cases=" << count << " all_crossed=" << passed << '\n';
    return passed && count == 72;
}
} // namespace
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--seam-only")
        return observedSeamContracts() ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc == 2 && std::string_view(argv[1]) == "--filtered-step-only")
        return quantizedFilteredSteps() ? EXIT_SUCCESS : EXIT_FAILURE;
    if (argc != 1)
        return EXIT_FAILURE;
    if (!quantizedFilteredSteps() || !preparationContracts() || !checkpointContract(false)
        || !checkpointContract(true) || !physicalContracts())
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
