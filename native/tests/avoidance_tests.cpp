#include <beyond_the_stars/navigation/navigation.h>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <optional>
#include <vector>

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
    {
        ContextSteeringSystem context;
        const ContextSteeringSystem& view = context;
        const auto firstId = context.addAgent({1, 0, 0});
        const auto middleId = context.addAgent({2, 0, 0});
        const auto lastId = context.addAgent({3, 0, 0});
        if (!firstId || !middleId || !lastId)
            return EXIT_FAILURE;
        ok &= require(context.removeAgent(*firstId) && !view.state(*firstId)
                          && !context.setPosition(*firstId, {7, 0, 0})
                          && context.setPosition(*lastId, {9, 0, 0}),
                      "context lookup must reject removed IDs and mutate the compacted last agent");
        const auto lastState = view.state(*lastId);
        const auto middleState = view.state(*middleId);
        ok &= require(lastState && lastState->position.x == 9 && middleState
                          && middleState->position.x == 2 && view.agentCount() == 2,
                      "const context observation must retain the surviving agents' identities");
    }
    LocalAvoidanceSystem avoidance;
    ILocalAvoidance& interface = avoidance;
    const auto first = avoidance.addAgent({-1.0F, 0.0F, 0.0F});
    const auto second = avoidance.addAgent({1.0F, 0.0F, 0.0F});
    if (!first || !second)
        return EXIT_FAILURE;
    ok &= require(interface.setPreferredVelocity(*first, {1.0F, 0.0F, 0.0F})
                      && interface.setPreferredVelocity(*second, {-1.0F, 0.0F, 0.0F})
                      && interface.step(),
                  "head-on agents must run through the local-avoidance interface");
    const auto firstVelocity = avoidance.velocity(*first);
    const auto secondVelocity = avoidance.velocity(*second);
    ok &= require(firstVelocity && secondVelocity && firstVelocity->finite()
                      && secondVelocity->finite(),
                  "head-on ORCA velocities must remain finite");
    ok &= require(
        avoidance.removeAgent(*first) && !avoidance.position(*first)
            && avoidance.position(*second).has_value() && avoidance.agentCount() == 1,
        "public agent IDs must remain stable when reciprocal avoidance compacts its indices");

    LocalAvoidanceSystem shapedAvoidance;
    AvoidanceAgentSettings shapedSettings;
    shapedSettings.shape = NavigationShape::orientedBox({0.8F, 0.1F, 0.1F});
    const auto shapedFirst = shapedAvoidance.addAgent({0.0F, -0.3F, 0.0F}, shapedSettings);
    const auto shapedSecond = shapedAvoidance.addAgent({0.0F, 0.3F, 0.0F}, shapedSettings);
    ok &= require(shapedFirst && shapedSecond
                      && shapedAvoidance.setShape(*shapedFirst, *shapedSettings.shape)
                      && shapedAvoidance.setPreferredVelocity(*shapedFirst, {1.0F, 0.0F, 0.0F})
                      && shapedAvoidance.setPreferredVelocity(*shapedSecond, {1.0F, 0.0F, 0.0F})
                      && shapedAvoidance.step() && shapedAvoidance.velocity(*shapedFirst)->x > 0.9F
                      && std::abs(shapedAvoidance.velocity(*shapedFirst)->y) < 0.05F,
                  "reciprocal avoidance must use directional support for oriented shapes");

    AvoidanceAgentSettings invalid;
    invalid.maximumSpeed = std::numeric_limits<float>::infinity();
    ok &= require(!avoidance.addAgent({}, invalid),
                  "invalid per-agent settings must fail explicitly");
    AvoidanceSettings invalidGlobal;
    invalidGlobal.timeStep = 0.0F;
    ok &= require(!LocalAvoidanceSystem(invalidGlobal).valid(),
                  "invalid global settings must leave avoidance inert");

    AvoidanceSettings crowdSettings;
    crowdSettings.timeStep = 0.05F;
    crowdSettings.defaultRadius = 0.2F;
    crowdSettings.defaultMaximumSpeed = 1.5F;
    crowdSettings.neighbourDistance = 4.0F;
    crowdSettings.maximumNeighbours = 24;
    LocalAvoidanceSystem crowd(crowdSettings);
    std::vector<AgentId> crowdIds;
    for (std::size_t index = 0; index < 100; ++index) {
        const float angle = math::tau * static_cast<float>(index) / 100.0F;
        const Vec3 position{
            std::cos(angle) * 8.0F, std::sin(angle) * 8.0F, static_cast<float>(index % 5) * 0.5F};
        const auto id = crowd.addAgent(position);
        if (id) {
            crowdIds.push_back(*id);
            crowd.setPreferredVelocity(*id, (-position).normalized() * 1.5F);
        }
    }
    ok &= require(crowdIds.size() == 100 && crowd.step(),
                  "the reciprocal module must simulate the planned 100-agent swarm fixture");
    for (const AgentId id : crowdIds)
        ok &= require(crowd.position(id).has_value() && crowd.velocity(id).has_value()
                          && crowd.position(id)->finite() && crowd.velocity(id)->finite(),
                      "all swarm states must remain finite after ORCA");

    const auto volume =
        Volume::empty({{-4.0F, -4.0F, -4.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 1'024});
    ok &= require(static_cast<bool>(volume), "navigation-boundary fixture must build");
    if (volume) {
        AvoidanceSettings boundarySettings;
        boundarySettings.timeStep = 1.0F;
        boundarySettings.defaultMaximumSpeed = 4.0F;
        LocalAvoidanceSystem bounded(boundarySettings);
        const auto agent = bounded.addAgent({3.0F, 0.0F, 0.0F});
        ok &= require(agent && bounded.setPreferredVelocity(*agent, {4.0F, 0.0F, 0.0F})
                          && bounded.step(*volume.volume),
                      "ORCA must support a navigation-constrained simulation step");
        const auto constrainedPosition = agent ? bounded.position(*agent) : std::nullopt;
        const auto constrainedVelocity = agent ? bounded.velocity(*agent) : std::nullopt;
        ok &= require(constrainedPosition && volume.volume->contains(*constrainedPosition)
                          && constrainedPosition->x < 3.0F,
                      "navigation-constrained ORCA must not leave the SVO boundary");
        ok &= require(constrainedVelocity && constrainedVelocity->x < 0.0F,
                      "the distance gradient must proactively steer ORCA away from walls");

        Path path;
        path.points = {{{-3.0F, 0.0F, 0.0F}}, {{3.0F, 0.0F, 0.0F}}};
        NavigationPathFollower follower;
        ok &= require(follower.setPath(path), "avoidance integration path must be accepted");
        const auto desired = follower.follow({-3.0F, 0.0F, 0.0F}, {}, 0.1F);
        LocalAvoidanceSystem integrated;
        const auto followedAgent = integrated.addAgent({-3.0F, 0.0F, 0.0F});
        ok &= require(desired.valid && followedAgent
                          && integrated.setPreferredVelocity(*followedAgent, desired.velocity)
                          && integrated.preferredVelocity(*followedAgent) == desired.velocity
                          && integrated.step(*volume.volume),
                      "path-following motion must feed reciprocal avoidance directly");

        ContextSteeringSettings contextSettings;
        contextSettings.timeStep = 0.05F;
        contextSettings.stuckDuration = 0.25F;
        ContextSteeringSystem contextual(contextSettings);
        ContextSteeringAgentSettings contextAgent;
        contextAgent.radius = 0.2F;
        contextAgent.maximumSpeed = 1.0F;
        const auto contextFirst = contextual.addAgent({-2.0F, 0.0F, 0.0F}, contextAgent);
        const auto contextSecond = contextual.addAgent({2.0F, 0.0F, 0.0F}, contextAgent);
        ok &= require(contextFirst && contextSecond
                          && contextual.setPreferredVelocity(*contextFirst, {1.0F, 0.0F, 0.0F})
                          && contextual.setPreferredVelocity(*contextSecond, {-1.0F, 0.0F, 0.0F}),
                      "context-steering agents must accept independent intents");
        for (int step = 0; step < 40; ++step)
            ok &= require(contextual.step(*volume.volume),
                          "context-steering crowd step must succeed");
        const auto contextFirstState = contextual.state(*contextFirst);
        const auto contextSecondState = contextual.state(*contextSecond);
        ok &= require(
            contextFirstState && contextSecondState && contextFirstState->position.finite()
                && contextSecondState->position.finite()
                && distance(contextFirstState->position, contextSecondState->position) >= 0.35F,
            "context steering must preserve dynamic-agent separation");

        ContextSteeringSettings cohesionSettings;
        cohesionSettings.defaultPair.repulsionDistance = 0.0F;
        cohesionSettings.defaultPair.cohesionDistance = 1.0F;
        cohesionSettings.defaultPair.cohesionWeight = 10.0F;
        ContextSteeringSystem cohesion(cohesionSettings);
        contextAgent.group = 1;
        const auto cohesionFirst = cohesion.addAgent({-2.5F, 1.0F, 0.0F}, contextAgent);
        const auto cohesionSecond = cohesion.addAgent({2.5F, 1.0F, 0.0F}, contextAgent);
        ok &= require(cohesionFirst && cohesionSecond && cohesion.step(*volume.volume),
                      "same-group context agents must evaluate cohesion");
        const auto cohesionFirstState = cohesion.state(*cohesionFirst);
        const auto cohesionSecondState = cohesion.state(*cohesionSecond);
        ok &= require(cohesionFirstState && cohesionSecondState
                          && cohesionFirstState->velocity.x > 0.0F
                          && cohesionSecondState->velocity.x < 0.0F,
                      "cohesion weights must influence selected velocities");

        ContextSteeringSettings repulsionSettings;
        repulsionSettings.defaultPair.avoidanceWeight = 0.0F;
        repulsionSettings.defaultPair.repulsionWeight = 100.0F;
        repulsionSettings.defaultPair.repulsionDistance = 2.0F;
        repulsionSettings.defaultPair.cohesionDistance = 2.0F;
        ContextSteeringSystem repulsion(repulsionSettings);
        contextAgent.group = 0;
        const auto repulsionFirst = repulsion.addAgent({-0.5F, -1.0F, 0.0F}, contextAgent);
        const auto repulsionSecond = repulsion.addAgent({0.5F, -1.0F, 0.0F}, contextAgent);
        ok &= require(repulsionFirst && repulsionSecond
                          && repulsion.setPreferredVelocity(*repulsionFirst, {1.0F, 0.0F, 0.0F})
                          && repulsion.setPreferredVelocity(*repulsionSecond, {-1.0F, 0.0F, 0.0F})
                          && repulsion.step(*volume.volume),
                      "close context agents must evaluate repulsion");
        const auto repulsionFirstState = repulsion.state(*repulsionFirst);
        const auto repulsionSecondState = repulsion.state(*repulsionSecond);
        ok &= require(repulsionFirstState && repulsionSecondState
                          && repulsionFirstState->velocity.x < 0.0F
                          && repulsionSecondState->velocity.x > 0.0F,
                      "repulsion weights must redirect approaching agents");

        const auto trappedVolume =
            Volume::empty({{0.0F, 0.0F, 0.0F}, {5.0F, 5.0F, 5.0F}}, {1.0F, 0.0F, 1'000});
        if (trappedVolume) {
            const Int3 center = *trappedVolume.volume->worldToVoxel({2.5F, 2.5F, 2.5F});
            for (int z = -1; z <= 1; ++z)
                for (int y = -1; y <= 1; ++y)
                    for (int x = -1; x <= 1; ++x)
                        if (x != 0 || y != 0 || z != 0)
                            trappedVolume.volume->setOccupied(center + Int3{x, y, z}, true);
            ContextSteeringAgentSettings trappedSettings;
            trappedSettings.radius = 0.1F;
            ContextSteeringSystem recovery(contextSettings);
            const auto trapped = recovery.addAgent({2.5F, 2.5F, 2.5F}, trappedSettings);
            ok &= require(trapped && recovery.setPreferredVelocity(*trapped, {1.0F, 0.0F, 0.0F}),
                          "blocked-agent recovery fixture must initialize");
            for (int step = 0; step < 24; ++step)
                ok &= require(recovery.step(*trappedVolume.volume),
                              "blocked-agent recovery step must succeed");
            const auto trappedState = recovery.state(*trapped);
            ok &= require(trappedState && trappedState->recovering,
                          "persistent lack of progress must enter deterministic recovery mode");
        }
    }

    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
