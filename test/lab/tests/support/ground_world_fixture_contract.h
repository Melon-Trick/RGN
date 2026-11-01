#pragma once

#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/motion/trajectory/smoothing_mode.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>

#include <cstddef>
#include <iostream>
#include <stdexcept>

#include "ground_world_fixture.h"

namespace rgn::test_lab::test::ground {
namespace fixture_contract_detail {
struct SphereSetup {
    void operator()(Scenario& value) const {
        value.agent.halfHeight = 0;
    }
};
struct MaterialSetup {
    void operator()(Scenario& value) const {
        value.agent.mass = 37;
        value.agent.linearDamping = .125F;
        value.gravity.x = .5F;
    }
};
struct SetupFailure final : std::runtime_error {
    SetupFailure() : std::runtime_error("original fixture callback failure") {}
};
struct WrongResult {
    bool operator()(Scenario&) const;
};
static_assert(GroundFixtureSetup<SphereSetup> && GroundFixtureSetup<MaterialSetup>);
static_assert(!GroundFixtureSetup<WrongResult>);

template <GroundFixtureSetup Setup>
void configuredCase(float scale, const Setup& setup) {
    std::size_t setups{}, consumers{};
    Scenario expected;
    expected.agent.radius = .25F * scale;
    expected.agent.halfHeight = .5F * scale;
    setup(expected);
    const auto result = withConfiguredFixture(
        scale,
        false,
        false,
        false,
        SmoothingMode::linear,
        [&](Scenario& value) {
            ++setups;
            setup(value);
        },
        [&](const Scenario& value,
            const NavigationAgentSettings& settings,
            auto&,
            auto,
            PhysicsWorld& world,
            Vec3 offset) {
            ++consumers;
            const auto packet = world.actuationObservation();
            require(setups == 1 && value.agent.radius == expected.agent.radius
                        && value.agent.halfHeight == expected.agent.halfHeight
                        && settings.body.radius == value.agent.radius
                        && settings.body.height == 2 * (value.agent.radius + value.agent.halfHeight)
                        && offset == Vec3{0, 0, value.agent.radius + value.agent.halfHeight}
                        && world.state().position == value.agent.start + offset,
                    "one setup feeds the same native body and initial World pose");
            require(packet && packet->actuatorMass == expected.agent.mass
                        && packet->linearDamping == expected.agent.linearDamping
                        && packet->worldGravity == expected.gravity,
                    "World captures explicit configured material/gravity before consumption");
            return std::size_t{1};
        });
    require(setups == 1 && consumers == 1 && result == 1,
            "synchronous fixture returns an owned consumer result once");
}

inline void invalidCase(float scale) {
    std::size_t consumers{};
    bool refused{};
    try {
        withConfiguredFixture(
            scale,
            false,
            false,
            false,
            SmoothingMode::linear,
            [](Scenario& value) { value.agent.mass = 0; },
            [&](const auto&...) { ++consumers; });
    } catch (const std::runtime_error&) {
        refused = true;
    }
    require(refused && consumers == 0, "invalid setup is rejected before the consumer");
}

inline void exceptionCase(float scale, bool failSetup) {
    std::size_t setups{}, consumers{};
    bool propagated{};
    try {
        withConfiguredFixture(
            scale,
            false,
            false,
            false,
            SmoothingMode::linear,
            [&](Scenario&) {
                ++setups;
                if (failSetup)
                    throw SetupFailure{};
            },
            [&](const auto&...) {
                ++consumers;
                throw SetupFailure{};
            });
    } catch (const SetupFailure&) {
        propagated = true;
    }
    require(propagated && setups == 1 && consumers == (failSetup ? 0U : 1U),
            "original setup/consumer exception propagates without retry");
}
} // namespace fixture_contract_detail

inline void groundWorldFixtureContracts() {
    using namespace fixture_contract_detail;
    for (float scale : {.5F, 1.F, 2.F}) {
        configuredCase(scale, [](Scenario&) noexcept {});
        configuredCase(scale, SphereSetup{});
        configuredCase(scale, MaterialSetup{});
        invalidCase(scale);
        exceptionCase(scale, true);
        exceptionCase(scale, false);
    }
    std::cout << "ground_fixture_contract categories=5 identity=3 sphere=3 material=3 invalid=3 "
                 "setup_failure=3 consumer_failure=3\n";
}
} // namespace rgn::test_lab::test::ground
