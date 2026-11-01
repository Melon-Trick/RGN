#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>

#include "../src/physics/context.h"
#include "support/ground_attempt_journey.h"
#include "support/ground_world_fixture.h"

namespace {
using namespace rgn;
using namespace rgn::test_lab;
using namespace rgn::test_lab::test::ground;

// Explicit test inputs only. The existing World owns the actual shape factory,
// mass, forces and integration; this setup never mutates a live/published body.
struct BodySetup {
    float radiusFactor{1};
    float halfHeightFactor{1};
    std::optional<float> mass;
    std::optional<float> damping;
    Vec3 gravityBias{};
    void operator()(Scenario& scenario) const {
        scenario.agent.radius *= radiusFactor;
        scenario.agent.halfHeight *= halfHeightFactor;
        if (mass)
            scenario.agent.mass = *mass;
        if (damping)
            scenario.agent.linearDamping = *damping;
        scenario.gravity += gravityBias;
    }
};
static_assert(GroundFixtureSetup<BodySetup>);

BodySetup setupFor(std::size_t category, std::size_t index, float scale, bool turn) {
    BodySetup setup;
    switch (category) {
        case 0:
            setup.halfHeightFactor = 0; // Existing checked factory converts to a sphere.
            break;
        case 1:
            setup.radiusFactor = .5F;
            setup.halfHeightFactor = 1.5F;
            break;
        case 2:
            setup.radiusFactor = 1.5F;
            setup.halfHeightFactor = .25F;
            break;
        case 3:
            setup.mass = std::array{3.F, 37.F, 320.F}[index];
            setup.damping = std::array{0.F, .125F, .5F}[index];
            break;
        case 4:
            setup.gravityBias = Vec3{turn ? .5F : .25F, turn ? .25F : .5F, 0} * scale;
            break;
        default:
            throw std::invalid_argument("unknown explicit body fixture category");
    }
    return setup;
}

bool bodyJourney(const std::filesystem::path& directory, std::size_t category, std::size_t index) {
    constexpr std::array scales{.5F, 1.F, 2.F};
    constexpr std::array modes{SmoothingMode::linear,
                               SmoothingMode::cubicHermite,
                               SmoothingMode::gradientDescentNaturalSpline};
    const float scale = scales[index];
    const bool turn = (category + index) % 2 != 0;
    const auto setup = setupFor(category, index, scale, turn);
    const auto name = std::to_string(category) + "-" + std::to_string(index);
    std::ofstream trace{directory / (name + ".csv")};
    require(bool(trace), "explicit body matrix trace owner");
    trace << std::setprecision(std::numeric_limits<float>::max_digits10)
          << "leg,tick,elapsed,px,py,pz,vx,vy,vz,status,valid,reached,work,contacts,distance\n";
    return withConfiguredFixture(
        scale,
        turn,
        category % 2 != 0,
        true,
        modes[index],
        setup,
        [&](const Scenario& scenario,
            const NavigationAgentSettings& settings,
            NavigationEngine& engine,
            NavigationEngineAgentHandle agent,
            PhysicsWorld& world,
            Vec3 offset) {
            const auto actuator = world.actuationObservation();
            require(actuator && actuator->actuatorMass == scenario.agent.mass
                        && actuator->linearDamping == scenario.agent.linearDamping
                        && actuator->worldGravity == scenario.gravity,
                    "body journey uses the real configured actuator packet");
            std::cout << "ground_body_input category=" << category << " index=" << index
                      << " scale=" << scale << " radius=" << scenario.agent.radius
                      << " half_height=" << scenario.agent.halfHeight
                      << " mass=" << actuator->actuatorMass
                      << " damping=" << actuator->linearDamping
                      << " gx=" << actuator->worldGravity.x << " gy=" << actuator->worldGravity.y
                      << " gz=" << actuator->worldGravity.z << '\n';
            // Same per-episode fixture ceiling as the historical terminal CLI;
            // no reset between legs or after a refused candidate.
            const auto ceiling = 2 * scenario.maximumSteps * 20000;
            AttemptJourney journey{scenario,
                                   settings,
                                   engine,
                                   agent,
                                   world,
                                   offset,
                                   trace,
                                   physics_detail::PhysicsBranchWork{ceiling},
                                   64,
                                   8,
                                   true};
            const bool outward = journey.travel(scenario.agent.goal, 0);
            const bool returning = outward && journey.travel(scenario.agent.start, 1);
            require(journey.elapsed <= 2 * scenario.maximumSteps && journey.work.used() <= ceiling,
                    "body variants keep the original physical deadline and cumulative work");
            require(bool(trace), "body matrix writer completed without hiding a disk error");
            std::cout << "ground_body_result category=" << category << " index=" << index
                      << " outward=" << outward << " returning=" << returning
                      << " updates=" << journey.elapsed << " work=" << journey.work.used() << '\n';
            return returning;
        });
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 3, "usage: ground-body-contracts output-directory category-index");
        std::size_t consumed{};
        const std::string argument{argv[2]};
        const auto category = std::stoul(argument, &consumed);
        require(consumed == argument.size() && category < 5,
                "five explicit body fixture categories");
        const std::filesystem::path output{argv[1]};
        std::filesystem::create_directories(output);
        std::size_t completed{};
        for (std::size_t index = 0; index < 3; ++index)
            completed += bodyJourney(output, category, index) ? 1U : 0U;
        std::cout << "ground_body_matrix category=" << category
                  << " cases=3 completed=" << completed << '\n';
        return completed == 3 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
