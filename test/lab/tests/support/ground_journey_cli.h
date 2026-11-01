#pragma once

#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/engine/navigation_engine_types.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

#include "../../src/physics/context.h"
#include "../../src/physics/world_attempt.h"
#include "ground_attempt_journey.h"
#include "ground_world_fixture.h"

namespace rgn::test_lab::test::ground {
// Explicit CLI diagnostics consume certificate facts; never replay, renew, fit
// or apply a body to explain a refusal. O(1) scalar/value work and storage;
// stream formatting/allocation/IO excluded. No runtime SDK writer is introduced.
inline void reportTerminalWitness(const AttemptJourney& journey) {
    if (!journey.terminalFailure || !journey.terminalFailure->certificate.refusedStep)
        return;
    const auto& certificate = journey.terminalFailure->certificate;
    const auto& witness = *certificate.refusedStep;
    const auto& after = witness.receipt.observation;
    const auto dt = journey.scenario.timeStep;
    const auto acceleration = (after.velocity - witness.before.velocity) / dt;
    const auto jerk = (acceleration - witness.acceleration) / dt;
    const auto magnitude = [](Vec3 value) {
        return std::hypot(double(value.x), double(value.y), double(value.z));
    };
    const auto& limits = journey.settings.motion;
    const auto precision = std::cout.precision();
    std::cout << std::setprecision(std::numeric_limits<double>::max_digits10)
              << "ground_terminal_witness relative_step=" << witness.index
              << " failure=" << int(certificate.failure) << " sx=" << witness.before.position.x
              << " sy=" << witness.before.position.y << " sz=" << witness.before.position.z
              << " nx=" << after.position.x << " ny=" << after.position.y
              << " nz=" << after.position.z << " svx=" << witness.before.velocity.x
              << " svy=" << witness.before.velocity.y << " svz=" << witness.before.velocity.z
              << " nvx=" << after.velocity.x << " nvy=" << after.velocity.y
              << " nvz=" << after.velocity.z << " sax=" << witness.acceleration.x
              << " say=" << witness.acceleration.y << " saz=" << witness.acceleration.z
              << " speed=" << magnitude(after.velocity)
              << " acceleration=" << magnitude(acceleration) << " jerk=" << magnitude(jerk)
              << " maximum_speed=" << limits.maximumSpeed
              << " maximum_acceleration=" << limits.maximumAcceleration
              << " maximum_deceleration=" << limits.maximumDeceleration
              << " maximum_jerk=" << limits.maximumJerk << " violation="
              << motion_detail::drivenVelocityViolation(journey.settings.profile(),
                                                        witness.before.velocity,
                                                        witness.acceleration,
                                                        after.velocity,
                                                        dt)
              << '\n';
    std::cout.precision(precision);
}
// Explicit fixture entry points own their files/formatting. No runtime writer or
// new navigation mode; the historical entries keep their exact execution policy.
inline int runAttemptJourney(int argc, char** argv) {
    const bool inspect = argc > 1 && std::string(argv[1]) == "--ground-progress-journey";
    const bool execute =
        inspect || (argc > 1 && std::string(argv[1]) == "--ground-terminal-journey");
    require(
        ((argc >= 6 && argc <= 8) && std::string(argv[1]) == "--ground-attempt")
            || (execute && argc == 8),
        "usage: --ground-attempt output-directory smoothing-id case-index barrier "
        "[neutral-preview-steps [terminal-approach-steps]]; "
        "--ground-terminal-journey/--ground-progress-journey require both explicit step counts");
    const auto identity = [](const char* argument) {
        std::size_t consumed{};
        const std::string text{argument};
        const auto value = std::stoul(text, &consumed);
        require(consumed == text.size(), "complete numeric fixture identity required");
        return value;
    };
    const auto mode = identity(argv[3]);
    const auto index = identity(argv[4]);
    const auto barrier = identity(argv[5]);
    const auto neutralSteps = argc >= 7 ? identity(argv[6]) : 0UL;
    const auto approachSteps = argc == 8 ? identity(argv[7]) : 0UL;
    require(mode <= static_cast<unsigned long>(SmoothingMode::gradientDescentNaturalSpline)
                && index < 12 && barrier <= 1,
            "explicit Ground fixture identities");
    const float scales[]{.5F, 1.F, 2.F};
    const float scale = scales[index / 4];
    const bool turn = (index % 4) / 2 != 0;
    const bool reverse = index % 2 != 0;
    std::filesystem::create_directories(argv[2]);
    std::ofstream trace(std::filesystem::path(argv[2]) / "journey.csv");
    require(bool(trace), "explicit journey trace owner");
    trace << std::setprecision(std::numeric_limits<float>::max_digits10);
    trace << "leg,tick,elapsed,px,py,pz,vx,vy,vz,status,valid,reached,work,contacts,distance\n";
    if (inspect)
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10);
    const bool complete =
        withFixture(scale,
                    turn,
                    reverse,
                    barrier != 0,
                    static_cast<SmoothingMode>(mode),
                    [&](const Scenario& scenario,
                        const NavigationAgentSettings& settings,
                        NavigationEngine& engine,
                        NavigationEngineAgentHandle agent,
                        PhysicsWorld& world,
                        Vec3 offset) {
                        // One cumulative episode ledger across both legs and all captures.
                        // The explicit episode ceiling quotes 20,000 operations per step slot
                        // across both 2,048-step legs. It is not a fresh per-attempt grant:
                        // teardown releases bytes, never work credits.
                        AttemptJourney journey{scenario,
                                               settings,
                                               engine,
                                               agent,
                                               world,
                                               offset,
                                               trace,
                                               PhysicsBranchWork{2 * scenario.maximumSteps * 20000},
                                               neutralSteps,
                                               approachSteps,
                                               execute};
                        journey.observeProgress = inspect;
                        require(neutralSteps <= scenario.maximumSteps,
                                "neutral preview stays within fixture horizon");
                        require(approachSteps == 0
                                    || (neutralSteps != 0
                                        && approachSteps <= scenario.maximumSteps - neutralSteps),
                                "explicit terminal sequence stays within fixture horizon");
                        require(!execute || (neutralSteps != 0 && approachSteps != 0),
                                "terminal execution requires an explicit positive sequence");
                        const bool outward = journey.travel(scenario.agent.goal, 0);
                        const bool returning = outward && journey.travel(scenario.agent.start, 1);
                        reportTerminalWitness(journey);
                        std::cout << "ground_attempt_result case=" << index << " smoothing=" << mode
                                  << " barrier=" << barrier << " outward=" << outward
                                  << " returning=" << returning << " updates=" << journey.elapsed
                                  << " work=" << journey.work.used() << " declared_bytes="
                                  << PhysicsWorldAttempt::requirements(world, 16384, 0).totalBytes
                                  << '\n';
                        return returning;
                    });
    trace.flush();
    require(bool(trace), "journey trace write completed");
    return complete ? 0 : 1; // Incomplete/refused journeys cannot report a pass.
}
} // namespace rgn::test_lab::test::ground
