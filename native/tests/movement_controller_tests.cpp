#include <beyond_the_stars/navigation/navigation.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <utility>

namespace {

bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

} // namespace

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    constexpr NavDomain zeroGravity =
        NavDomain::fromName("test.zero-gravity");
    NavigationAgentProfile directionalAgent;
    directionalAgent.domains = NavigationDomainSet{zeroGravity};
    directionalAgent.maximumSpeed = 4.0F;
    directionalAgent.maximumAcceleration = 10.0F;
    directionalAgent.maximumTurnRateRadians =
        1.57079632679489661923F;
    directionalAgent.moveOnlyInFacingDirection = true;
    MovementController controller(directionalAgent);
    Path movementPath;
    movementPath.points = {
        {{0.0F, 0.0F, 0.0F}}, {{0.0F, 10.0F, 0.0F}}};
    ok &= require(controller.setPath(movementPath),
                  "valid paths must feed the vector movement controller");
    MovementState state;
    const auto command = controller.update(state, 0.5F);
    ok &= require(command.valid && command.desiredForward.x > 0.70F &&
                      command.desiredForward.y > 0.70F &&
                      command.desiredDirection.finite() &&
                      command.desiredVelocity.finite() &&
                      std::abs(dot(command.desiredForward,
                                   command.desiredUp)) < 0.001F &&
                      command.desiredAcceleration.length() <= 10.001F,
                  "forward-only movement must respect turn and acceleration limits");

    directionalAgent.moveOnlyInFacingDirection = false;
    MovementController omnidirectional(directionalAgent);
    ok &= require(omnidirectional.setPath(std::move(movementPath)),
                  "omnidirectional movement must accept the same path");
    const auto direct = omnidirectional.update(state, 0.5F);
    ok &= require(direct.valid && direct.desiredForward.y > 0.99F &&
                      std::abs(direct.desiredForward.x) < 0.01F,
                  "independent movement must use the path direction directly");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
