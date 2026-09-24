#include <beyond_the_stars/motion/control/navigation_motion_schedule.h>
#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/planning/core/navigation_path.h>
#include <beyond_the_stars/world/geometry/trajectory_constraint.h>
#include <beyond_the_stars/world/volume/volume.h>

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

bool tinyResidualStop() {
    using namespace beyond_the_stars;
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
    using namespace beyond_the_stars;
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

bool preciseArrival() {
    using namespace beyond_the_stars;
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

bool translatedMotion() {
    using namespace beyond_the_stars;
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

} // namespace

int main() {
    if (!require(tinyResidualStop(),
                 "tiny residual velocity must reach exact rest within dynamics"))
        return EXIT_FAILURE;
    using namespace beyond_the_stars;
    bool ok = true;
    ok &= require(translatedMotion(), "rounding must not consume the controller's steering budget");
    ok &=
        require(preciseArrival(),
                "precise takeoff approach must not spend a second creeping, with bounded dynamics");
    ok &= require(
        terminalCurve(),
        "a sharp terminal curve must arrive without creep, overshoot stall or invalid commands");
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
