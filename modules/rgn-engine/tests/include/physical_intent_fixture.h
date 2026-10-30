#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/avoidance/avoidance_motion.h>
#include <rgn/motion/avoidance/intents/motion_intent_cache.h>
#include <rgn/motion/avoidance/intents/motion_intent_runtime.h>
#include <rgn/motion/avoidance/physical_avoidance_intents.h>
#include <rgn/motion/constraints/kinematic_velocity_bounds.h>
#include <rgn/motion/control/kinematic_position.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test/motion_plan_fixture.h>
#include <rgn/world/geometry/trajectory_constraint.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>

using namespace rgn;
using namespace rgn::avoidance_detail;
namespace physical_intent_test {
inline void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
using test::requiredMotionPlan;
class Support final : public TrajectoryConstraint {
public:
    std::uint64_t revision{};
    bool allowed{true};
    std::optional<Vec3> slabNormal;
    float slabHalfWidth{};
    TrajectoryConstraintStamp stamp() const override {
        return {navigation_domains::volume, 67, revision};
    }
    bool contains(Vec3 p) const override {
        return p.finite() && allowed
               && (!slabNormal || std::abs(dot(p, *slabNormal)) <= slabHalfWidth);
    }
    bool permitsSegment(Vec3 a, Vec3 b, float radius) const override {
        return contains(a) && contains(b) && radius >= 0;
    }
};
/// A host adapter that deliberately opposes the requested acceleration. The test
/// exercises the common admission, not ORCA's independent plane construction.
class Runtime final : public IntentRuntime {
public:
    std::array<IntentObservation, 2> agents;
    std::size_t count{1}, commits{};
    std::array<std::uint64_t, 2> identities{1, 2};
    bool rejectPublication{};
    int publicationException{};
    bool reactiveAccepted{true};
    bool forecastPrepared{};
    std::array<Vec3, 2> prepared{};
    std::optional<std::array<Vec3, 2>> reactiveCommands;
    std::shared_ptr<std::atomic_bool> cancelDuringCertificate;
    std::size_t size() const noexcept override {
        return count;
    }
    float timeStep() const noexcept override {
        return 1.F / 60.F;
    }
    bool observe(std::uint64_t id, IntentObservation& value) const override {
        for (std::size_t i = 0; i < count; ++i)
            if (identities[i] == id) {
                value = agents[i];
                return true;
            }
        return false;
    }
    AvoidanceStepResult prepareReactive() override {
        forecastPrepared = false;
        return {reactiveAccepted ? AvoidanceStepStatus::success
                                 : AvoidanceStepStatus::collisionRejected};
    }
    Vec3 proposed(std::size_t index) const override {
        if (forecastPrepared)
            return prepared[index];
        if (reactiveCommands)
            return (*reactiveCommands)[index];
        for (std::size_t i = 0; i < count; ++i)
            if (agents[i].index == index)
                return agents[i].state.velocity;
        return {};
    }
    void commitReactive() noexcept override {
        if (forecastPrepared || reactiveCommands)
            for (std::size_t i = 0; i < count; ++i) {
                auto& state = agents[i].state;
                const auto velocity = forecastPrepared ? prepared[agents[i].index]
                                                       : (*reactiveCommands)[agents[i].index];
                state.position = integrateKinematicPosition(state.position, velocity, timeStep());
                state.acceleration = (velocity - state.velocity) / timeStep();
                state.velocity = velocity;
            }
        ++commits;
    }
    AvoidanceStepResult prepareForecast(std::span<const Vec3> velocities) override {
        if (rejectPublication)
            return {AvoidanceStepStatus::collisionRejected, 1};
        for (std::size_t i = 0; i < count; ++i) {
            auto& a = agents[i];
            const auto& p = a.profile;
            require(motion_detail::permitsKinematicVelocity(velocities[a.index],
                                                            a.state.velocity,
                                                            a.state.acceleration,
                                                            a.effectiveMaximumSpeed,
                                                            p[3],
                                                            p[4],
                                                            p[5],
                                                            timeStep()),
                    "host recertifies published physical command");
            prepared[a.index] = velocities[a.index];
        }
        forecastPrepared = true;
        if (publicationException == 1)
            throw std::bad_alloc{};
        if (publicationException == 2)
            throw std::length_error("host certificate");
        if (publicationException == 3)
            throw std::runtime_error("host certificate");
        if (cancelDuringCertificate)
            cancelDuringCertificate->store(true);
        return {};
    }
};
struct Fixture {
    std::shared_ptr<Support> support{std::make_shared<Support>()};
    NavigationAgentProfile profile;
    MovementController controller;
    Runtime runtime;
    std::array<AvoidanceMotionIntent, 1> sources;
    Fixture() : profile(makeProfile()), controller(profile), sources{{{1, &controller, 1}}} {
        Path path;
        path.points = {{{0, 0, 0}}, {{3, 0, 0}}};
        require(
            controller.setMotionPlan(MotionPlan::buildConstrained(path, support, profile.radius)),
            "continuous intent fixture");
        auto& a = runtime.agents[0];
        a.profile = intentKinematicProfile(profile);
        a.effectiveMaximumSpeed = profile.maximumSpeed;
        a.radius = profile.radius;
        a.clearanceRadius = profile.radius;
        a.support = support;
        a.stamp = support->stamp();
        prefer();
    }
    static NavigationAgentProfile makeProfile() {
        NavigationAgentProfile p;
        p.radius = .2F;
        p.height = .4F;
        p.maximumSpeed = 2;
        p.maximumAcceleration = 8;
        p.maximumDeceleration = 8;
        p.maximumJerk = 64;
        return p;
    }
    void prefer() {
        const auto command = controller.update(runtime.agents[0].state, runtime.timeStep());
        require(command.valid, "controller supplies a real next command");
        runtime.agents[0].preferred = command.desiredVelocity;
    }
};
} // namespace physical_intent_test
