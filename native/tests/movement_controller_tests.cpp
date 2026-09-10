#include <beyond_the_stars/motion/trajectory/motion_plan.h>
#include <beyond_the_stars/navigation/navigation.h>
#include <beyond_the_stars/planning/core/navigation_path.h>

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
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
