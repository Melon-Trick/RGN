#include <BeyondTheStars/BeyondTheStars.h>

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <limits>
#include <memory>
#include <vector>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}
}

int main() {
    using namespace beyond_the_stars;
    bool ok = true;
    LocalAvoidanceSystem avoidance;
    ILocalAvoidance& interface = avoidance;
    const auto first = avoidance.addAgent({-1.0F,0.0F,0.0F});
    const auto second = avoidance.addAgent({1.0F,0.0F,0.0F});
    if (!first || !second) return EXIT_FAILURE;
    ok &= require(interface.setPreferredVelocity(*first, {1.0F,0.0F,0.0F}) &&
                      interface.setPreferredVelocity(*second, {-1.0F,0.0F,0.0F}) &&
                      interface.step(),
                  "head-on agents must run through the local-avoidance interface");
    const auto firstVelocity = avoidance.velocity(*first);
    const auto secondVelocity = avoidance.velocity(*second);
    ok &= require(firstVelocity && secondVelocity && firstVelocity->finite() &&
                      secondVelocity->finite(),
                  "head-on ORCA velocities must remain finite");
    ok &= require(avoidance.removeAgent(*first) && !avoidance.position(*first) &&
                      avoidance.position(*second).has_value() && avoidance.agentCount() == 1,
                  "public agent IDs must remain stable when the avoidance backend compacts its indices");

    AvoidanceAgentSettings invalid;
    invalid.maximumSpeed = std::numeric_limits<float>::infinity();
    ok &= require(!avoidance.addAgent({}, invalid),
                  "invalid per-agent settings must fail explicitly");
    AvoidanceSettings invalidGlobal;
    invalidGlobal.timeStep = 0.0F;
    ok &= require(!LocalAvoidanceSystem(invalidGlobal).valid(),
                  "invalid global settings must leave the backend inert");

    AvoidanceSettings crowdSettings;
    crowdSettings.timeStep = 0.05F;
    crowdSettings.defaultRadius = 0.2F;
    crowdSettings.defaultMaximumSpeed = 1.5F;
    crowdSettings.neighbourDistance = 4.0F;
    crowdSettings.maximumNeighbours = 24;
    LocalAvoidanceSystem crowd(crowdSettings);
    std::vector<AgentId> crowdIds;
    for (std::size_t index = 0; index < 100; ++index) {
        const float angle = 6.28318530718F * static_cast<float>(index) / 100.0F;
        const Vec3 position{std::cos(angle) * 8.0F, std::sin(angle) * 8.0F,
                            static_cast<float>(index % 5) * 0.5F};
        const auto id = crowd.addAgent(position);
        if (id) {
            crowdIds.push_back(*id);
            crowd.setPreferredVelocity(*id, (-position).normalized() * 1.5F);
        }
    }
    ok &= require(crowdIds.size() == 100 && crowd.step(),
                  "the integrated backend must simulate the planned 100-agent swarm fixture");
    for (const AgentId id : crowdIds)
        ok &= require(crowd.position(id).has_value() && crowd.velocity(id).has_value() &&
                          crowd.position(id)->finite() && crowd.velocity(id)->finite(),
                      "all swarm states must remain finite after ORCA");

    const auto volume = Volume::empty(
        {{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1'024});
    ok &= require(static_cast<bool>(volume), "navigation-boundary fixture must build");
    if (volume) {
        AvoidanceSettings boundarySettings;
        boundarySettings.timeStep = 1.0F;
        boundarySettings.defaultMaximumSpeed = 4.0F;
        LocalAvoidanceSystem bounded(boundarySettings);
        const auto agent = bounded.addAgent({3.0F, 0.0F, 0.0F});
        ok &= require(agent && bounded.setPreferredVelocity(*agent, {4.0F, 0.0F, 0.0F}) &&
                          bounded.step(*volume.volume),
                      "ORCA must support a navigation-constrained simulation step");
        const auto constrainedPosition = agent ? bounded.position(*agent) : std::nullopt;
        const auto constrainedVelocity = agent ? bounded.velocity(*agent) : std::nullopt;
        ok &= require(constrainedPosition && volume.volume->contains(*constrainedPosition) &&
                          constrainedPosition->x < 3.0F,
                      "navigation-constrained ORCA must not leave the SVO boundary");
        ok &= require(constrainedVelocity && constrainedVelocity->x < 0.0F,
                      "the distance gradient must proactively steer ORCA away from walls");

        Path path;
        path.points = {{{-3.0F, 0.0F, 0.0F}}, {{3.0F, 0.0F, 0.0F}}};
        NavigationPathFollower follower;
        ok &= require(follower.setPath(path),
                      "avoidance integration path must be accepted");
        const auto desired = follower.follow({-3.0F, 0.0F, 0.0F}, {}, 0.1F);
        LocalAvoidanceSystem integrated;
        const auto followedAgent = integrated.addAgent({-3.0F, 0.0F, 0.0F});
        ok &= require(desired.valid && followedAgent &&
                          integrated.setPreferredVelocity(*followedAgent, desired.velocity) &&
                          integrated.preferredVelocity(*followedAgent) == desired.velocity &&
                          integrated.step(*volume.volume),
                      "path-following motion must feed the unified ORCA backend directly");
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
