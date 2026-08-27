#include <nav3d/nav3d.hpp>

#include <cstdlib>
#include <iostream>

int main() {
    using namespace nav3d;
    AvoidanceSystem avoidance;
    const auto first = avoidance.addAgent({-1.0F,0.0F,0.0F});
    const auto second = avoidance.addAgent({1.0F,0.0F,0.0F});
    if (!first || !second) return EXIT_FAILURE;
    if (!avoidance.setPreferredVelocity(*first, {1.0F,0.0F,0.0F}) ||
        !avoidance.setPreferredVelocity(*second, {-1.0F,0.0F,0.0F}) || !avoidance.step()) return EXIT_FAILURE;
    const auto firstVelocity = avoidance.velocity(*first);
    const auto secondVelocity = avoidance.velocity(*second);
    if (!firstVelocity || !secondVelocity || !firstVelocity->finite() || !secondVelocity->finite()) return EXIT_FAILURE;
    return avoidance.agentCount() == 2 ? EXIT_SUCCESS : EXIT_FAILURE;
}
