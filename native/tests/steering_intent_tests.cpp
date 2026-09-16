#include <beyond_the_stars/motion/intent/steering_intent.h>

#include <exception>

#include "beyond_the_stars/motion/avoidance/avoidance_settings.h"
#include "beyond_the_stars/motion/avoidance/avoidance_setup.h"
#include "beyond_the_stars/motion/avoidance/local_avoidance.h"
#include "beyond_the_stars/motion/intent/steering_agents.h"
#include "beyond_the_stars/navigation/foundation/navigation_shape.h"
#include "beyond_the_stars/navigation/foundation/navigation_types.h"
#include "beyond_the_stars/world/volume/volume.h"
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
    #include <beyond_the_stars/motion/avoidance/context_steering.h>
#endif
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace beyond_the_stars;
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void policies() {
    SteeringObservation o;
    SteeringIntentSettings s;
    s.target = {4, 0, 0};
    for (unsigned mode = 0; mode < 8; ++mode) {
        s.mode = static_cast<SteeringMode>(mode);
        const auto value = SteeringIntent::evaluate(o, s);
        require(value && value->finite() && value->length() <= s.maximumSpeed + 1.e-5F,
                "mode violated finite/speed contract");
    }
    s.mode = SteeringMode::flee;
    require(SteeringIntent::evaluate(o, s)->x < 0, "flee approached threat");
    o.position = {-9, 0, 0};
    require(*SteeringIntent::evaluate(o, s) == Vec3{}, "flee ignored safe distance");
    o.position = s.target;
    require(SteeringIntent::evaluate(o, s)->x > 0, "coincident threat needs deterministic escape");
    o.position = {};
    s.mode = SteeringMode::pursue;
    s.targetVelocity = {0, 1, 0};
    require(SteeringIntent::evaluate(o, s)->y > 0, "pursuit ignored target velocity");
    s.mode = SteeringMode::evade;
    require(SteeringIntent::evaluate(o, s)->y < 0, "evade did not predict threat");
    s.mode = SteeringMode::matchVelocity;
    s.targetVelocity = {0, 1, 0};
    require(*SteeringIntent::evaluate(o, s) == s.targetVelocity, "velocity match ignored target");
    s.mode = SteeringMode::orbit;
    s.target = {};
    s.targetVelocity = {};
    o.position = {4, 0, 0};
    require(SteeringIntent::evaluate(o, s)->y > 0, "orbit orientation wrong");
    s.clockwise = true;
    require(SteeringIntent::evaluate(o, s)->y < 0, "clockwise option ignored");
    s.mode = SteeringMode::arrive;
    s.target = {4, 0, 0};
    o.position = {};
    for (unsigned step = 0; step < 1500; ++step) {
        auto velocity = SteeringIntent::evaluate(o, s);
        require(velocity.has_value(), "arrival policy failed");
        o.position += *velocity * .01F;
    }
    require(distance(o.position, s.target) <= s.stoppingDistance + .001F, "arrival did not settle");
    s.mode = static_cast<SteeringMode>(999);
    require(!SteeringIntent::evaluate(o, s), "unknown strategy accepted");
    s.mode = SteeringMode::arrive;
    s.responseSeconds = 0;
    require(!SteeringIntent::evaluate(o, s), "invalid response accepted");
    s.responseSeconds = 1;
    o.position.x = std::numeric_limits<float>::infinity();
    require(!SteeringIntent::evaluate(o, s), "nonfinite observation accepted");
    auto built = SteeringIntent::evaluate(SteeringObservation{}, [](SteeringSetup& setup) {
        setup.mode(SteeringMode::flee).target({1, 0, 0}).maximumSpeed(3).safeDistance(10);
    });
    require(built && built->x == -3, "fluent settings ignored");
}
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
template <class Solver, class Step>
void solverContract(Solver& solver, Step&& step) {
    ISteeringAgents& shared = solver;
    const auto agent = solver.addAgent({0, 0, 0});
    require(agent.has_value(), "solver agent missing");
    SteeringIntentSettings s;
    s.mode = SteeringMode::flee;
    s.target = {2, 0, 0};
    for (unsigned i = 0; i < 60; ++i) {
        require(shared.setIntent(*agent, s), "shared intent port failed");
        require(step(), "solver integration failed");
    }
    require(shared.position(*agent)->x < -1, "solver did not flee");
    require(solver.removeAgent(*agent), "agent removal failed");
    require(!shared.setIntent(*agent, s), "stale agent accepted");
}
template <class Factory, class Step>
void modeCampaign(const char* name, Factory factory, Step step, std::ostream* evidence) {
    for (unsigned mode = 0; mode < 8; ++mode) {
        auto solver = factory();
        ISteeringAgents& agents = solver;
        const Vec3 start = mode == 6 ? Vec3{4, 0, 4} : Vec3{0, 0, 4};
        auto agent = solver.addAgent(start);
        require(agent.has_value(), "campaign agent missing");
        SteeringIntentSettings intent;
        intent.mode = static_cast<SteeringMode>(mode);
        intent.target = mode == 6 ? Vec3{0, 0, 4} : Vec3{2, 0, 4};
        if (mode == 4 || mode == 5 || mode == 7)
            intent.targetVelocity = {.4F, .3F, .2F};
        for (unsigned frame = 0; frame < 240; ++frame) {
            require(agents.setIntent(*agent, intent), "campaign intent rejected");
            require(step(solver), "campaign solver step rejected");
            const auto position = agents.position(*agent), velocity = agents.velocity(*agent);
            require(position && velocity && position->finite() && velocity->length() <= 2.0001F,
                    "campaign invalid position/speed");
            if (evidence)
                *evidence << name << ',' << mode << ',' << frame << ',' << position->x << ','
                          << position->y << ',' << position->z << ',' << velocity->length() << '\n';
            intent.target += intent.targetVelocity * .05F;
        }
        const auto end = *agents.position(*agent);
        if (mode == 0)
            require(end == start, "stop mode moved");
        if (mode == 3 || mode == 5)
            require(end.x < start.x - 1, "escape campaign approached threat");
        if (mode == 6)
            require(std::abs(distance(end, intent.target) - intent.orbitRadius) < .5F,
                    "orbit failed to retain radius");
        if (mode == 7)
            require(end.x > start.x + 1 && end.z > start.z + 1, "velocity matching lost 3D motion");
    }
}
void velocityPlanes() {
    for (const Vec3 axis : {Vec3{0, 0, 1}, Vec3{1, 0, 0}, Vec3{1, 2, 3}.normalized()}) {
        auto tangent = cross(axis, Vec3{0, 1, 0}).normalized();
        LocalAvoidanceSystem solver([](OrcaSetup& setup) { setup.timeStep(.05F); });
        const auto configure = [&](OrcaAgentSetup& setup) {
            setup.maximumSpeed(2).radius(.3F).velocityPlaneNormal(axis * 3);
        };
        const auto first = solver.addAgent(tangent * -3, configure);
        const auto second = solver.addAgent(tangent * 3 + axis * .01F, configure);
        require(first && second, "planar participants rejected");
        for (int frame = 0; frame < 200; ++frame) {
            const float vertical = frame < 100 ? .2F : -.1F;
            require(solver.setPreferredVelocity(*first, tangent + axis * vertical)
                        && solver.setPreferredVelocity(*second, -tangent + axis * vertical)
                        && solver.step(),
                    "planar solver step rejected");
            for (const auto agent : {*first, *second}) {
                const auto velocity = *solver.velocity(agent);
                require(std::abs(dot(velocity, axis) - vertical) < .0001F
                            && velocity.length() <= 2.0001F,
                        "avoidance changed the host's normal velocity or speed cap");
            }
            require(distance(*solver.position(*first), *solver.position(*second)) >= .599F,
                    "planar reciprocal solution overlapped bodies");
        }
    }
}
void solvers(std::ostream* evidence) {
    velocityPlanes();
    auto space = Volume::empty({{-16, -16, -16}, {16, 16, 16}}, {1, 0, 32768});
    require(static_cast<bool>(space), "volume build failed");
    LocalAvoidanceSystem configured([](OrcaSetup& setup) {
        setup.timeStep(.05F).defaultMaximumSpeed(1).neighbourDistance(8).maximumNeighbours(12);
    });
    const auto configuredAgent = configured.addAgent({0, 0, 4}, [](OrcaAgentSetup& setup) {
        setup.maximumSpeed(.5F).shape(NavigationShape::sphere(.25F));
    });
    require(configuredAgent && configured.setPreferredVelocity(*configuredAgent, {2, 0, 0})
                && configured.step(),
            "native ORCA setup rejected");
    require(configured.velocity(*configuredAgent)->length() <= .50001F,
            "native ORCA setup lost speed cap");
    ContextSteeringSystem configuredContext(
        [](ContextSetup& setup) { setup.timeStep(.05F).maximumNeighbours(12); });
    const auto contextAgent = configuredContext.addAgent({0, 0, 4}, [](ContextAgentSetup& setup) {
        setup.maximumAcceleration(2).group(7).priority(2);
    });
    const auto obstacle = configuredContext.addObstacle({5, 0, 4}, NavigationShape::sphere(.5F));
    require(contextAgent && obstacle
                && configuredContext.setPairParameters(
                    *contextAgent,
                    *obstacle,
                    [](PairSetup& setup) { setup.repulsionDistance(3).repulsionWeight(2); })
                && configuredContext.setPreferredVelocity(*contextAgent, {1, 0, 0})
                && configuredContext.step(*space.volume),
            "native Context setup rejected");
    require(configuredContext.velocity(*contextAgent)->length() <= .10001F,
            "native Context setup lost acceleration cap");
    LocalAvoidanceSystem reciprocal;
    solverContract(reciprocal, [&] { return reciprocal.step(*space.volume); });
    ContextSteeringSystem context;
    solverContract(context, [&] { return context.step(*space.volume); });
    modeCampaign(
        "ORCA",
        [] {
            AvoidanceSettings settings;
            settings.timeStep = .05F;
            return LocalAvoidanceSystem(settings);
        },
        [&](LocalAvoidanceSystem& solver) { return solver.step(*space.volume); },
        evidence);
    modeCampaign(
        "Context",
        [] { return ContextSteeringSystem{}; },
        [&](ContextSteeringSystem& solver) { return solver.step(*space.volume); },
        evidence);
}
#endif
} // namespace
int main(int argc, char** argv) {
    static_cast<void>(argc);
    static_cast<void>(argv);
    try {
        policies();
#if defined(BEYONDTHESTARS_HAS_AVOIDANCE)
        std::ofstream evidence;
        if (argc > 1) {
            evidence.open(argv[1]);
            require(static_cast<bool>(evidence), "cannot write evidence");
            evidence << "solver,mode,frame,x,y,z,speed\n";
        }
        solvers(argc > 1 ? &evidence : nullptr);
#endif
        std::cout << "8 intent modes: direction, prediction, speed, arrival, invalid inputs and "
                     "shared solver port passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
