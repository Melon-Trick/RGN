#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/navigation_motion_schedule.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/motion/trajectory/smoothing_settings.h>
#include <rgn/navigation/navigation.h>
#include <rgn/planning/core/navigation_path.h>
#include <rgn/world/geometry/trajectory_constraint.h>
#include <rgn/world/volume/volume.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <utility>

#include "controller_prediction_tests.h"
#include "controller_recovery_tests.h"
#include "controller_snapshot_tests.h"

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool finalArrivalRegion() {
    using namespace rgn;
    MovementControllerSettings settings;
    settings.arrivalRadius(2);
    Path path;
    path.points = {{{0, 0, 0}}, {{4, 0, 0}}};
    const auto plan = MotionPlan::buildGround(path, .3F, 1.8F);
    MovementController final({}, settings), intermediate({}, settings);
    if (!final.setMotionPlan(plan) || !intermediate.setMotionPlan(plan, false))
        return false;
    MovementState observed;
    // Consume the start, then observe the host inside the explicit final region.
    if (!final.update(observed, .05F).valid || !intermediate.update(observed, .05F).valid)
        return false;
    observed.position = {2.5F, 0, 0};
    const auto arrived = final.update(observed, .05F);
    const auto approach = intermediate.update(observed, .05F);
    auto snapshot = snapshotMotionController(intermediate);
    if (!arrived.valid || !arrived.reachedPathEnd || !approach.valid || approach.reachedPathEnd
        || !snapshot)
        return false;
    if (snapshot->update(observed, .05F).reachedPathEnd)
        return false;
    Path loop;
    loop.points = {{{0, 0, 0}}, {{8, 0, 0}}, {{8, 8, 0}}, {{0, 0, 0}}};
    if (!final.setPath(loop))
        return false;
    observed.position = {};
    const auto first = final.update(observed, .05F);
    return first.valid && !first.reachedPathEnd && first.remainingDistance > 20;
}

bool subSampleArrival() {
    using namespace rgn;
    const auto world = Volume::empty({{-40, -40, -40}, {40, 40, 40}}, {1.F, 0});
    if (!world)
        return false;
    for (const Vec3 axis : {Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}})
        for (const float sign : {-1.F, 1.F}) {
            const Vec3 direction = axis * sign;
            Path path;
            path.points = {{{0, 0, 0}}, {direction * 20.03F}};
            auto curve = NavigationTrajectory::build(path, *world.volume);
            MovementControllerSettings settings;
            settings.arrivalRadius(10.F);
            settings.lookAheadDistance = 2.F;
            MovementController controller({}, settings);
            if (!curve || !controller.setTrajectory(std::move(*curve.trajectory)))
                return false;
            MovementState state;
            // Observe ordered progress, then stop between the old projection samples,
            // just inside the host's acceptance region. Repeated rest must not be needed.
            for (int step = 0; step <= 90; ++step) {
                state.position = direction * (static_cast<float>(step) * .1F);
                const auto command = controller.update(state, 1.F / 60);
                if (!command.valid || command.reachedPathEnd)
                    return false;
            }
            state.position = direction * 10.031F;
            const auto command = controller.update(state, 1.F / 60);
            if (!command.valid || !command.reachedPathEnd)
                return false;
        }
    return true;
}

bool tinyResidualStop() {
    using namespace rgn;
    const auto world = Volume::empty({{-2, -2, -2}, {2, 2, 2}}, {.5F, 0});
    if (!world)
        return false;
    Path path;
    path.points = {{{0, 0, 0}}, {{.1F, 0, 0}}};
    const auto plan = MotionPlan::buildConstrained(
        path, std::make_shared<VolumeTrajectoryConstraint>(world.volume->immutableSnapshot()), .1F);
    NavigationAgentProfile agent;
    MovementController controller(agent);
    if (!controller.setMotionPlan(plan))
        return false;
    MovementState observed;
    observed.position = path.points.back().position;
    observed.velocity = {5.16988e-25F, -2.e-25F, 1.e-25F};
    const auto result = buildMotionSchedule(
        controller, observed, NavigationMotionScheduleSettings{}.step(1.F / 60).steps(4));
    if (result.status != PathStatus::success || result.terminal.velocity != Vec3{}
        || result.terminal.acceleration != Vec3{} || result.terminal.position != observed.position)
        return false;
    // Native Recast terminal state: rounding the cancellation must not leave a succession
    // of changing subnormal velocities instead of completing the certified two-step stop.
    observed.velocity = {-.00355710648F, -.005432384089F, .004651607946F};
    observed.acceleration = {.6347401738F, .969370544F, -.8300464153F};
    auto stopped = controller.update(observed, 1.F / 60);
    if (!stopped.valid || stopped.desiredVelocity != Vec3{}
        || stopped.desiredJerk.length() > agent.maximumJerk)
        return false;
    observed.velocity = stopped.desiredVelocity;
    observed.acceleration = stopped.desiredAcceleration;
    stopped = controller.update(observed, 1.F / 60);
    if (!stopped.valid || stopped.desiredVelocity != Vec3{} || stopped.desiredAcceleration != Vec3{}
        || stopped.desiredJerk.length() > agent.maximumJerk)
        return false;
    // An instantaneous zero that cannot release acceleration at the next step is not rest.
    observed.velocity = {.02F, 0, 0};
    observed.acceleration = {-1, 0, 0};
    const auto continuing = controller.update(observed, 1.F / 60);
    if (!continuing.valid || continuing.desiredVelocity == Vec3{})
        return false;
    observed.acceleration = {};
    // The exact-stop branch may not override a real physical limit at ordinary velocity.
    agent.maximumAcceleration = agent.maximumDeceleration = agent.maximumJerk = 1.e-8F;
    MovementController limited(agent);
    if (!limited.setMotionPlan(plan))
        return false;
    observed.velocity = {.1F, 0, 0};
    const auto command = limited.update(observed, 1.F / 60);
    return command.valid && command.desiredVelocity != Vec3{}
           && std::hypot(double(command.desiredJerk.x),
                         double(command.desiredJerk.y),
                         double(command.desiredJerk.z))
                  <= double(agent.maximumJerk);
}

bool terminalCurve() {
    using namespace rgn;
    auto world = Volume::empty({{-24, -24, 0}, {24, 24, 32}}, {1.F, 0.F, 1000000});
    if (!world)
        return false;
    auto constraint =
        std::make_shared<VolumeTrajectoryConstraint>(world.volume->immutableSnapshot());
    Path path;
    path.points = {
        {{-20, 1, 13}}, {{-2.25F, 2.25F, 19.25F}}, {{19.75F, 2.25F, 19.25F}}, {{20, 2, 19}}};
    const auto plan = MotionPlan::buildConstrained(path, constraint, .6F);
    NavigationAgentProfile agent;
    agent.maximumSpeed = 3;
    agent.maximumAcceleration = 8;
    agent.maximumDeceleration = 12;
    agent.maximumJerk = 64;
    MovementController controller(agent);
    if (!controller.setMotionPlan(plan) || !controller.hasTrajectory())
        return false;
    MovementState observed;
    observed.position = path.points.front().position;
    constexpr float dt = 1.F / 60;
    for (int step = 0; step < 1800; ++step) {
        const auto command = controller.update(observed, dt);
        if (!command.valid || controller.progress().status == NavigationProgressStatus::stalled) {
            return false;
        }
        if (command.reachedPathEnd)
            return true;
        if (command.desiredSpeed > agent.maximumSpeed + .001F
            || command.desiredJerk.length() > agent.maximumJerk + .001F)
            return false;
        observed.acceleration = (command.desiredVelocity - observed.velocity) / dt;
        observed.velocity = command.desiredVelocity;
        observed.position += observed.velocity * dt;
    }
    return false;
}

bool arrivalRegionDoesNotChangeCruiseProjection() {
    using namespace rgn;
    const auto world = Volume::empty({{-2, -2, -2}, {12, 12, 4}}, {.5F, 0, 1000000});
    if (!world)
        return false;
    auto constraint =
        std::make_shared<VolumeTrajectoryConstraint>(world.volume->immutableSnapshot());
    Path path;
    path.points = {{{0, 0, 1}}, {{8, 0, 1}}, {{8, 8, 1}}};
    const auto plan = MotionPlan::buildConstrained(path, constraint, .3F);
    if (!plan.trajectory())
        return false;
    MovementControllerSettings precise, regional;
    regional.arrivalRadius(.15F);
    MovementController exact({}, precise), region({}, regional);
    if (!exact.setMotionPlan(plan) || !region.setMotionPlan(plan))
        return false;
    for (int index = 0; index <= 40; ++index) {
        const auto sample = plan.trajectory()->sampleNormalized(static_cast<float>(index) / 100);
        if (!sample)
            return false;
        MovementState state;
        state.position = sample->position;
        state.velocity = sample->tangent;
        state.forward = sample->tangent;
        const auto first = exact.update(state, 1.F / 60);
        const auto second = region.update(state, 1.F / 60);
        // These observations are far outside either acceptance region; only projection differs
        // in the old implementation. Destination tolerance must not select a tracking algorithm.
        if (!first.valid || !second.valid || first.reachedPathEnd || second.reachedPathEnd
            || first.target != second.target || first.remainingDistance != second.remainingDistance
            || first.desiredVelocity != second.desiredVelocity
            || first.desiredAcceleration != second.desiredAcceleration) {
            std::cerr << "arrival policy changed cruising projection at sample=" << index << '\n';
            return false;
        }
    }
    return true;
}

bool preciseArrival() {
    using namespace rgn;
    auto world = Volume::empty({{-24, -24, 0}, {24, 24, 32}}, {1.F, 0.F, 1000000});
    if (!world)
        return false;
    auto constraint =
        std::make_shared<VolumeTrajectoryConstraint>(world.volume->immutableSnapshot());
    Path path;
    path.points = {{{-20, 1, 13}}, {{-8, 1, 13}}};
    NavigationAgentProfile agent;
    agent.maximumSpeed = 3;
    agent.maximumAcceleration = 8;
    agent.maximumDeceleration = 12;
    agent.maximumJerk = 64;
    MovementControllerSettings settings;
    settings.waypointTolerance = .025F; // Same precise takeoff requirement as the editor runner.
    MovementController controller(agent, settings);
    if (!controller.setMotionPlan(MotionPlan::buildConstrained(path, constraint, agent.radius)))
        return false;
    MovementState state;
    state.position = path.points.front().position;
    constexpr float dt = 1.F / 60;
    float slow = 0;
    for (int step = 0; step < 600; ++step) {
        const auto command = controller.update(state, dt);
        if (!command.valid || command.desiredSpeed > agent.maximumSpeed + .001F
            || command.desiredJerk.length() > agent.maximumJerk + .001F
            || command.desiredAcceleration.length() > agent.maximumDeceleration + .001F) {
            std::cerr << "precise step=" << step << " valid=" << command.valid
                      << " speed=" << command.desiredSpeed
                      << " acceleration=" << command.desiredAcceleration.length()
                      << " jerk=" << command.desiredJerk.length() << " x=" << state.position.x
                      << "\n";
            return false;
        }
        if (command.reachedPathEnd) {
            std::cout << "precise_arrival_slow_s=" << slow << "\n";
            return slow < 1.F;
        }
        if (state.position.x > -10 && command.desiredSpeed < .6F)
            slow += dt;
        state.acceleration = command.desiredAcceleration;
        state.velocity = command.desiredVelocity;
        state.position += state.velocity * dt;
    }
    return false;
}

bool quantizedApproach() {
    using namespace rgn;
    const Vec3 extreme{std::numeric_limits<float>::denorm_min(), 0, 0};
    if (!representableProgressVelocity({5000, 5000, 0},
                                       extreme,
                                       std::numeric_limits<float>::max(),
                                       std::numeric_limits<float>::min())
             .finite())
        return false;
    const Vec3 insufficient{.0001F, 0, 0};
    if (representableProgressVelocity({5000, 5000, 0}, insufficient, .0001F, .03125F)
            != insufficient
        || representableProgressVelocity({5000, 5000, 0}, {}, 1, .03125F) != Vec3{})
        return false;
    const Vec3 start{5005.40918F, 5037.65527F, -3.45477843F};
    const Vec3 target{5005.40576F, 5037.65186F, -3.4547801F};
    const auto world = Volume::empty({start - Vec3{1, 1, 1}, start + Vec3{1, 1, 1}}, {.25F, 0});
    if (!world)
        return false;
    Path path;
    path.points = {{start}, {target}};
    NavigationAgentProfile agent;
    agent.maximumSpeed = 1.5F;
    MovementControllerSettings settings;
    settings.waypointTolerance = 0;
    MovementController controller(agent, settings);
    if (!controller.setMotionPlan(MotionPlan::buildConstrained(
            path,
            std::make_shared<VolumeTrajectoryConstraint>(world.volume->immutableSnapshot()),
            0)))
        return false;
    MovementState state;
    state.position = start;
    state.velocity = {-.0072723492F, -.0072723492F, -3.55095176e-06F};
    constexpr float dt = .03125F;
    for (unsigned frame = 0; frame < 128; ++frame) {
        const auto command = controller.update(state, dt);
        const auto a = (command.desiredVelocity - state.velocity) / dt;
        const auto j = (a - state.acceleration) / dt;
        const auto norm = [](Vec3 value) {
            return std::hypot(double(value.x), double(value.y), double(value.z));
        };
        if (!command.valid || norm(command.desiredVelocity) > double(agent.maximumSpeed)
            || norm(a) > double(std::min(agent.maximumAcceleration, agent.maximumDeceleration))
            || norm(j) > double(agent.maximumJerk))
            return false;
        state.position += command.desiredVelocity * dt;
        state.velocity = command.desiredVelocity;
        state.acceleration = a;
        if (command.reachedPathEnd && state.velocity == Vec3{} && state.acceleration == Vec3{})
            return state.position == target;
    }
    std::cerr << "quantized approach frozen at " << state.position.x << ',' << state.position.y
              << ',' << state.position.z << '\n';
    return false;
}

bool translatedMotion() {
    using namespace rgn;
    for (float origin : {0.F, 5000.F, -5000.F}) {
        auto world = Volume::empty({{origin - 24, origin - 24, -8}, {origin + 24, origin + 24, 8}},
                                   {1.F, 0.F});
        if (!world)
            return false;
        const auto constraint =
            std::make_shared<VolumeTrajectoryConstraint>(world.volume->immutableSnapshot());
        for (bool reverse : {false, true}) {
            Path path;
            const Vec3 a{origin - 8, origin - 4, 0};
            const Vec3 b{origin + 8, origin + 4, 0};
            path.points = {{reverse ? b : a}, {reverse ? a : b}};
            for (float dt : {.03125F, 1.F / 60}) {
                NavigationAgentProfile agent;
                MovementController controller(agent);
                if (!controller.setMotionPlan(MotionPlan::buildConstrained(path, constraint, 0)))
                    return false;
                MovementState state;
                state.position = path.points.front().position;
                bool arrived = false;
                for (int step = 0; step < 1200; ++step) {
                    const auto command = controller.update(state, dt);
                    if (!command.valid || command.desiredSpeed > agent.maximumSpeed + .001F
                        || command.desiredJerk.length() > agent.maximumJerk + .001F
                        || command.desiredAcceleration.length()
                               > agent.maximumDeceleration + .001F) {
                        std::cerr << "translated failure origin=" << origin << " dt=" << dt
                                  << " step=" << step << " valid=" << command.valid
                                  << " speed=" << command.desiredSpeed
                                  << " acceleration=" << command.desiredAcceleration.length()
                                  << " jerk=" << command.desiredJerk.length() << '\n';
                        return false;
                    }
                    state.position += command.desiredVelocity * dt;
                    state.velocity = command.desiredVelocity;
                    state.acceleration = command.desiredAcceleration;
                    if (command.reachedPathEnd && state.velocity == Vec3{}
                        && state.acceleration == Vec3{}) {
                        arrived = true;
                        break;
                    }
                }
                if (!arrived) {
                    std::cerr << "translated origin=" << origin << " dt=" << dt << '\n';
                    return false;
                }
            }
        }
    }
    return true;
}

class CrossingSpace final : public rgn::TrajectoryConstraint {
public:
    rgn::TrajectoryConstraintStamp stamp() const override {
        return {};
    }
    bool contains(rgn::Vec3 p) const override {
        return p.finite();
    }
    bool permitsSegment(rgn::Vec3 a, rgn::Vec3 b, float) const override {
        return a.finite() && b.finite();
    }
};
bool curvedCrossing(rgn::SmoothingMode mode, float scale, unsigned turn) {
    using namespace rgn;
    Path path;
    path.points = {{{-2, -2, 0}}, {{2, 2, 0}}, {{-2, 2, 0}}, {{2, -2, 0}}, {{4, -2, 0}}};
    for (auto& point : path.points) {
        for (unsigned i = 0; i < turn; ++i)
            point.position = {-point.position.y, point.position.x, point.position.z};
        point.position = point.position * scale + Vec3{64, -32, 8};
    }
    CrossingSpace space;
    NavigationTrajectorySettings fitting;
    fitting.agentRadius = 0;
    SmoothingSettings smoothing;
    smoothing.mode = mode;
    auto built = NavigationTrajectory::build(path, space, fitting, smoothing);
    MovementControllerSettings settings;
    settings.waypointTolerance = .015625F * scale;
    settings.lookAheadDistance = .0625F * scale;
    settings.arrivalTolerance = 0;
    MovementController controller({}, settings);
    if (!built || !controller.setTrajectory(std::move(*built.trajectory)))
        return false;
    const auto* curve = controller.trajectory();
    std::size_t previous{};
    for (unsigned i = 0; i <= 512; ++i) {
        const auto sample = curve->sample(curve->length() * (static_cast<float>(i) / 512));
        if (!sample)
            return false;
        MovementState state;
        state.position = sample->position;
        const auto command = controller.update(state, .05F);
        if (!command.valid || command.pathPointIndex < previous
            || (command.reachedPathEnd && i != 512))
            return false;
        previous = command.pathPointIndex;
        if (i == 512 && !command.reachedPathEnd)
            return false;
    }
    return true;
}
bool curvedCrossings() {
    bool ok = true;
    for (auto mode : {rgn::SmoothingMode::cubicHermite,
                      rgn::SmoothingMode::centripetalCatmullRom,
                      rgn::SmoothingMode::naturalCubicSpline})
        for (float scale : {.5F, 1.F, 4.F})
            for (unsigned turn = 0; turn < 4; ++turn)
                ok &= curvedCrossing(mode, scale, turn);
    std::cout << "curved_crossing_variants=36\n";
    return ok;
}
} // namespace

int main() {
    if (!require(curvedCrossings(),
                 "curved crossings retain ordered progress without early arrival"))
        return EXIT_FAILURE;
    if (!controllerPredictionContracts())
        return EXIT_FAILURE;
    if (!controllerSnapshotContracts())
        return EXIT_FAILURE;
    if (!controllerRecoveryContracts())
        return EXIT_FAILURE;
    if (!require(subSampleArrival(), "arrival must not depend on the projection sampling phase"))
        return EXIT_FAILURE;
    if (!require(finalArrivalRegion(),
                 "final arrival region must preserve intermediate endpoints and loops"))
        return EXIT_FAILURE;
    if (!require(tinyResidualStop(),
                 "tiny residual velocity must reach exact rest within dynamics"))
        return EXIT_FAILURE;
    using namespace rgn;
    bool ok = true;
    ok &= require(quantizedApproach(),
                  "nonzero approach intent must survive translated coordinate quantization");
    ok &= require(translatedMotion(), "rounding must not consume the controller's steering budget");
    ok &=
        require(preciseArrival(),
                "precise takeoff approach must not spend a second creeping, with bounded dynamics");
    ok &= require(
        terminalCurve(),
        "a sharp terminal curve must arrive without creep, overshoot stall or invalid commands");
    ok &= require(arrivalRegionDoesNotChangeCruiseProjection(),
                  "arrival acceptance radius must not select the cruising projection algorithm");
    constexpr NavDomain zeroGravity = NavDomain::fromName("test.zero-gravity");
    NavigationAgentProfile directionalAgent;
    directionalAgent.domains = NavigationDomainSet{zeroGravity};
    directionalAgent.maximumSpeed = 4.0F;
    directionalAgent.maximumAcceleration = 10.0F;
    directionalAgent.maximumTurnRateRadians = math::halfPi;
    directionalAgent.moveOnlyInFacingDirection = true;
    MovementController controller(directionalAgent);
    Path movementPath;
    movementPath.points = {{{0.0F, 0.0F, 0.0F}}, {{0.0F, 10.0F, 0.0F}}};
    ok &= require(controller.setPath(movementPath),
                  "valid paths must feed the vector movement controller");
    MovementState state;
    const auto command = controller.update(state, 0.5F);
    ok &= require(command.valid && command.desiredForward.x > 0.70F
                      && command.desiredForward.y > 0.70F && command.desiredDirection.finite()
                      && command.desiredVelocity.finite()
                      && std::abs(dot(command.desiredForward, command.desiredUp)) < 0.001F
                      && command.desiredAcceleration.length() <= 10.001F,
                  "forward-only movement must respect turn and acceleration limits");

    directionalAgent.moveOnlyInFacingDirection = false;
    MovementController omnidirectional(directionalAgent);
    ok &= require(omnidirectional.setPath(std::move(movementPath)),
                  "omnidirectional movement must accept the same path");
    const auto direct = omnidirectional.update(state, 0.5F);
    ok &= require(direct.valid && direct.desiredForward.y > 0.99F
                      && std::abs(direct.desiredForward.x) < 0.01F,
                  "independent movement must use the path direction directly");

    NavigationProgressMonitor monitor({0.1F, 0.5F, 0.25F});
    ok &= require(
        monitor.valid()
            && monitor.observe(10.0F, 0, 0.1F, true).status == NavigationProgressStatus::progressing
            && monitor.observe(9.95F, 0, 0.2F, true).status == NavigationProgressStatus::progressing
            && monitor.observe(9.89F, 0, 0.2F, true).secondsWithoutProgress == 0.0F,
        "sub-threshold distance improvements must accumulate into one progress checkpoint");
    ok &= require(
        monitor.observe(9.89F, 0, 0.25F, true).status == NavigationProgressStatus::progressing
            && monitor.observe(9.89F, 0, 0.25F, true).status == NavigationProgressStatus::stalled,
        "continuous lack of route progress must trip the native stall timeout");
    ok &= require(
        monitor.observe(9.89F, 0, 1.0F, true).status == NavigationProgressStatus::progressing
            && monitor.snapshot().secondsWithoutProgress == 0.0F,
        "long host scheduling gaps must establish a fresh baseline instead of false-stalling");
    static_cast<void>(monitor.observe(9.89F, 0, 0.25F, true));
    ok &= require(monitor.observe(9.89F, 0, 0.25F, false).status
                      == NavigationProgressStatus::progressing,
                  "updates that do not request motion must suspend native stall detection");
    NavigationProgressMonitor slowMonitor({0.1F, 0.5F, 0.25F});
    for (int step = 0; step < 30; ++step)
        ok &= require(
            slowMonitor.observe(1.F - static_cast<float>(step) * .0025F, 0, .1F, true, .025F).status
                == NavigationProgressStatus::progressing,
            "intentional low-speed progress must not false-stall");
    for (int step = 0; step < 6; ++step)
        static_cast<void>(slowMonitor.observe(.9275F, 0, .1F, true, .025F));
    ok &= require(slowMonitor.snapshot().status == NavigationProgressStatus::stalled,
                  "an immobile slow agent must still stall");
    ok &= require(slowMonitor.observe(.9275F, 0, .1F, true, 0).status
                      == NavigationProgressStatus::stalled,
                  "zero expected speed must not manufacture observed progress");
    NavigationProgressMonitor steeringMonitor({.1F, .5F, .25F});
    for (std::size_t step = 0; step < 7; ++step)
        static_cast<void>(steeringMonitor.observe(1, step, .1F, true, -1, false));
    ok &= require(steeringMonitor.snapshot().status == NavigationProgressStatus::stalled
                      && steeringMonitor.snapshot().pathPointIndex == 6,
                  "advancing a look-ahead index cannot hide an immobile host");
    for (int step = 1; step <= 60; ++step)
        ok &= require(
            steeringMonitor.observe(1.F - static_cast<float>(step) * .002F, 6, .1F, true, -1, false)
                    .status
                == NavigationProgressStatus::stalled,
            "slow creep must not clear a stall by eventually crossing an old checkpoint");
    ok &= require(steeringMonitor.observe(.8F, 6, .1F, true, -1, false).status
                      == NavigationProgressStatus::progressing,
                  "fresh movement at a sufficient rate must recover from stall");
    Path large;
    large.points.resize(10'000);
    for (std::size_t index = 0; index < large.points.size(); ++index)
        large.points[index].position = {static_cast<float>(index), 0, 0};
    const auto* sourcePoints = large.points.data();
    auto plan = MotionPlan::buildGround(std::move(large), 0.3F, 1.8F);
    const auto sourceBytes = pathOwnedStorageBytes(plan.path());
    ok &= require(
        plan.status() == MotionPlanStatus::missingCorridor && controller.setMotionPlan(plan)
            && controller.path().points.data() == sourcePoints && !controller.setMotionPlan({})
            && controller.path().points.data() == sourcePoints,
        "large discrete fallback plans must share source storage and preserve failed replacement");
    plan = {};
    ok &=
        require(controller.path().points.size() == 10'000
                    && controller.update(MovementState{}, 0.05F).valid,
                "discrete controller source must remain alive after its plan facade is destroyed");
    std::cout << "shared_motion_source_bytes=" << sourceBytes << '\n';
    controller.clear();
    ok &= require(!controller.hasPath(), "clearing a shared plan must leave the controller empty");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
