#pragma once

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <cstddef>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <variant>

#include "../../src/physics/step_preparation.h"
#include "world_actuation_contract.h"
#include "world_inputs_contract.h"

namespace rgn::test_lab::test::step_context {
using namespace physics_detail;
enum class Stage {
    none,
    response,
    obstacle
};
class AdmissionFailure final : public std::runtime_error {
public:
    AdmissionFailure() : std::runtime_error("step admission witness") {}
};
struct Journal {
    std::array<Stage, 2> order{};
    std::size_t calls{};
    bool admitResponse{true};
    bool admitObstacle{true};
    Stage failAt{Stage::none};
    Vec3 force;
    Vec3 obstaclePosition;
    void record(Stage stage) {
        requireInputs(calls < order.size(), "no admission retry or hidden additional callback");
        order[calls++] = stage;
        if (failAt == stage)
            throw AdmissionFailure{};
    }
};
inline bool
responseWitness(Journal& journal, const PhysicsStepSource& source, Vec3 force, float dt) {
    journal.record(Stage::response);
    journal.force = force;
    return journal.admitResponse && source.position.finite() && force.finite() && dt > 0;
}
inline bool obstacleWitness(Journal& journal, Vec3 position) {
    journal.record(Stage::obstacle);
    journal.obstaclePosition = position;
    return journal.admitObstacle && position.finite();
}
struct DirectAdmission {
    Journal& journal;
    bool response(const PhysicsStepSource& source, Vec3 force, float dt) const {
        return responseWitness(journal, source, force, dt);
    }
    bool obstacle(Vec3 position) const {
        return obstacleWitness(journal, position);
    }
};
// A second adapter satisfies the same const contract through a typed callback
// table. Only fixture diagnostics mutate; neither adapter reads/advances a World.
struct TableAdmission {
    Journal& journal;
    bool (*responseCallback)(Journal&, const PhysicsStepSource&, Vec3, float){responseWitness};
    bool (*obstacleCallback)(Journal&, Vec3){obstacleWitness};
    bool response(const PhysicsStepSource& source, Vec3 force, float dt) const {
        return responseCallback(journal, source, force, dt);
    }
    bool obstacle(Vec3 position) const {
        return obstacleCallback(journal, position);
    }
};
static_assert(PhysicsStepAdmission<DirectAdmission> && PhysicsStepAdmission<TableAdmission>);
static_assert(!PhysicsStepAdmission<Journal>);

inline PhysicsActuationObservation actuator(float scale) {
    PhysicsActuationObservation result;
    result.velocity = {scale * .125F, -scale * .25F, 0};
    result.linearDamping = .05F;
    result.maximumAcceleration = 8 * scale;
    result.actuatorMass = 2;
    return result;
}

template <PhysicsStepAdmission Admission>
void preparedCase(float scale, float dt, float time, Vec3 desired, std::size_t& count) {
    const auto scenario = inputFixture(scale);
    const Terrain terrain{scenario};
    const auto observed = actuator(scale);
    const auto before = observed;
    const PhysicsStepSource source{observed, Vec3{0, 0, 2} * scale, terrain, scenario.obstacle};
    const PhysicsStepRequest request{desired, time, dt};
    Journal journal;
    const auto result = preparePhysicsStep(source, request, Admission{journal});
    const auto* command = std::get_if<PreparedPhysicsStep>(&result);
    const auto force = prepareVelocityServo(observed.velocity,
                                            desired,
                                            observed.linearDamping,
                                            observed.maximumAcceleration,
                                            observed.actuatorMass,
                                            dt);
    const auto expectedObstacle = sampleObstaclePosition(terrain, scenario.obstacle, time + dt);
    requireInputs(command && command->force == force.force && journal.force == force.force
                      && command->obstaclePosition == expectedObstacle
                      && journal.obstaclePosition == expectedObstacle && command->interval == dt
                      && command->activate == (desired != Vec3{}) && sameActuation(before, observed)
                      && journal.calls == 2 && journal.order[0] == Stage::response
                      && journal.order[1] == Stage::obstacle,
                  "source observation and explicit clock feed one ordered value-only command");
    ++count;
}

template <PhysicsStepAdmission Admission>
void refusalCase(float scale, Stage stage, std::size_t& count) {
    auto scenario = inputFixture(scale);
    const Terrain terrain{scenario};
    auto observed = actuator(scale);
    Journal journal;
    auto expected = PhysicsStepFailure::unrepresentableObstacle;
    std::size_t calls = 2;
    if (stage == Stage::none) {
        observed.linearDamping = 64;
        expected = PhysicsStepFailure::invalidDampingResponse;
        calls = 0;
    } else if (stage == Stage::response) {
        journal.admitResponse = false;
        expected = PhysicsStepFailure::unrepresentableResponse;
        calls = 1;
    } else {
        // Nonfinite moving proposal, not a fixture identity or magic backend flag.
        scenario.obstacle.periodSeconds = std::numeric_limits<float>::min();
    }
    const auto before = observed;
    const PhysicsStepSource source{observed, {0, 0, 2}, terrain, scenario.obstacle};
    const auto result =
        preparePhysicsStep(source, {{scale, 0, 0}, 1, 1.F / 64}, Admission{journal});
    const auto* refusal = std::get_if<PhysicsStepRefusal>(&result);
    requireInputs(refusal && refusal->cause == expected && refusal->message
                      && journal.calls == calls && sameActuation(before, observed),
                  "first refusal has no command, unchanged source and no later admission");
    ++count;
}

template <PhysicsStepAdmission Admission>
void exceptionCase(float scale, Stage stage, std::size_t& count) {
    const auto scenario = inputFixture(scale);
    const Terrain terrain{scenario};
    const auto observed = actuator(scale);
    const auto before = observed;
    Journal journal;
    journal.failAt = stage;
    const PhysicsStepSource source{observed, {0, 0, 2}, terrain, scenario.obstacle};
    bool propagated{};
    try {
        (void)preparePhysicsStep(source, {{scale, 0, 0}, 1, 1.F / 64}, Admission{journal});
    } catch (const AdmissionFailure&) {
        propagated = true;
    }
    requireInputs(propagated && journal.calls == (stage == Stage::response ? 1U : 2U)
                      && sameActuation(before, observed),
                  "admission exception propagates once without source mutation or retry");
    ++count;
}

template <PhysicsStepAdmission Admission>
void runAdapter(std::array<std::size_t, 5>& counts) {
    for (float scale : {.5F, 1.F, 2.F}) {
        for (float dt : {1.F / 128, 1.F / 64, 1.F / 32})
            for (float time : {0.F, .25F})
                for (auto desired : {Vec3{}, Vec3{scale, -scale, 0}})
                    preparedCase<Admission>(scale, dt, time, desired, counts[0]);
        refusalCase<Admission>(scale, Stage::none, counts[1]);
        refusalCase<Admission>(scale, Stage::response, counts[2]);
        refusalCase<Admission>(scale, Stage::obstacle, counts[3]);
        for (auto stage : {Stage::response, Stage::obstacle})
            exceptionCase<Admission>(scale, stage, counts[4]);
    }
}
inline void run() {
    std::array<std::size_t, 5> counts{};
    runAdapter<DirectAdmission>(counts);
    runAdapter<TableAdmission>(counts);
    requireInputs(counts == std::array<std::size_t, 5>{72, 6, 6, 6, 12},
                  "all five preparation categories executed");
    std::cout << "step_context prepared=" << counts[0] << " damping=" << counts[1]
              << " response=" << counts[2] << " obstacle=" << counts[3]
              << " exceptions=" << counts[4] << '\n';
}
} // namespace rgn::test_lab::test::step_context
