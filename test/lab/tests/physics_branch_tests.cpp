#include <rgn/engine/navigation_engine.h>
#include <rgn/engine/navigation_engine_settings.h>
#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/agent/agent_profile.h>
#include <rgn/motion/control/controller_step_transaction.h>
#include <rgn/motion/control/preparation/driven_step.h>
#include <rgn/motion/control/movement_controller.h>
#include <rgn/motion/control/navigation_driven_motion.h>
#include <rgn/motion/control/navigation_driven_step_receipt.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/motion_driver_target.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/planning/core/navigation_pathing_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/world/geometry/triangle_soup.h>
#include <rgn/world/volume/volume_build_settings.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

#include "../src/physics/context.h"
#include "../src/physics/jolt_branch.h"
#include "../src/physics/jolt_context.h"
#include "../src/physics/motion_driver_rollout.h"
#include "../src/physics/velocity_control_map.h"
#include "../src/physics/world_attempt.h"
#include "support/current_source_contract.h"
#include "support/jolt_context_access.h"
#include "support/physical_control_proposal_contract.h"
#include "support/physical_prediction_contract.h"
#include "support/source_readset_contract.h"
#include "support/worker_admission_contract.h"
#include "support/world_inputs_contract.h"

#if defined(RGN_HAS_GROUND)
    #include "support/applied_motion_observation_contract.h"
    #include "support/driver_selection_observation_contract.h"
    #include "support/ground_attempt_journey.h"
    #include "support/ground_continuation_contract.h"
    #include "support/ground_goal_contract.h"
    #include "support/ground_journey_cli.h"
    #include "support/ground_terminal_contract.h"
    #include "support/ground_terminal_journey_contract.h"
    #include "support/ground_world_fixture_contract.h"
    #include "support/physical_preparation_contract.h"
    #include "support/reserved_physical_journey_contract.h"
    #include "support/service_applied_source_contract.h"
    #include "support/service_capture_contract.h"
    #include "support/service_completion_contract.h"
    #include "support/service_deferred_arrival_contract.h"
    #include "support/service_owned_terminal_contract.h"
    #include "support/service_terminal_contract.h"
    #include "support/service_tracking_stop_contract.h"
    #include "support/terminal_prepared_contract.h"
    #include "support/tracking_prepared_stop_contract.h"
#endif

// Jolt's prelude precedes its narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Math/Quat.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/StateRecorderImpl.h>

namespace {
using namespace rgn;
using namespace rgn::test_lab;
using namespace rgn::test_lab::physics_detail;
using test::requireInputs;
using test::sameInputState;
enum class Category {
    free,
    terrain,
    sleeping,
    obstacle,
    nonplanar
};
constexpr std::array categories{
    Category::free, Category::terrain, Category::sleeping, Category::obstacle, Category::nonplanar};
constexpr std::size_t payloadCapacity = 16384;
struct Counts {
    std::size_t cases{}, sourceSteps{}, predictedSteps{}, detachedSteps{}, contacts{}, slept{},
        warmupSteps{};
    std::size_t minimumBytes{std::numeric_limits<std::size_t>::max()}, maximumBytes{};
};

std::string solverState(const JoltPhysicsContext& source) {
    JPH::StateRecorderImpl recorder;
    JoltPhysicsContextTestAccess::backend(source).SaveState(recorder);
    return recorder.GetData();
}
bool sameReceipt(const PhysicsStepResult& a, const PhysicsStepResult& b) {
    return a.phase == b.phase && a.failure == b.failure && a.elapsedSeconds == b.elapsedSeconds
           && a.backendErrorBits == b.backendErrorBits
           && sameInputState(a.observation, b.observation);
}
PhysicsWorkerBudget workerBudget(const JoltPhysicsContext& source) {
    const auto required = joltWorkerRequirements(source, 0);
    return PhysicsWorkerBudget{std::make_shared<RetainedMemoryBudget>(required.bytes), 1, 0};
}
std::unique_ptr<JoltPhysicsContext>
worker(const JoltPhysicsContext& source, PhysicsWorkerBudget& resources, PhysicsBranchWork& work) {
    auto result =
        prepareJoltWorker(source, resources, work, 0); // Explicit caller-only worker choice.
    requireInputs(
        result->admittedWorker()
            && JoltPhysicsContextTestAccess::backend(*result).GetNumBodies() == 0
            && JoltPhysicsContextTestAccess::concurrency(*result) == 1
            && JoltPhysicsContextTestAccess::inputs(*result).terrain.samples().data()
                   == JoltPhysicsContextTestAccess::inputs(source).terrain.samples().data(),
        "worker admitted before body construction and shares immutable geometry");
    JoltPhysicsContextTestAccess::editInputs(
        *result, [](JoltPhysicsContextTestAccess::MutableInputs& inputs) {
            inputs.agent.mass *= .5F;
            inputs.agent.maximumAcceleration *= .5F;
            inputs.obstacle.periodSeconds *= 1.25F;
        });
    return result;
}
Scenario scenarioFor(Category category, float scale, float halfHeight, float dt) {
    auto scenario = test::inputFixture(scale);
    scenario.timeStep = dt;
    scenario.agent.halfHeight = halfHeight * scale;
    scenario.agent.mass = 3.25F * scale;
    scenario.agent.gravityFactor = category == Category::free ? 0.F : 1.F;
    scenario.terrain.amplitude = category == Category::nonplanar ? .25F * scale : 0;
    scenario.obstacle.center = Vec3{.3125F, 0, 0} * scale;
    scenario.obstacle.travelDistance = category == Category::obstacle ? .125F * scale : 0;
    if (category != Category::obstacle)
        scenario.obstacle.center = Vec3{6, 6, 0} * scale;
    return scenario;
}
void configureSource(JoltPhysicsContext& source) {
    JoltPhysicsContextTestAccess::editBackend(source, [&](JPH::PhysicsSystem& physics) {
        auto& bodies = physics.GetBodyInterface();
        bodies.SetFriction(JoltPhysicsContextTestAccess::agent(source), .125F);
        bodies.SetRestitution(JoltPhysicsContextTestAccess::agent(source), .0625F);
        {
            const JPH::BodyLockWrite lock(physics.GetBodyLockInterface(),
                                          JoltPhysicsContextTestAccess::agent(source));
            requireInputs(lock.Succeeded(), "source body property writer serialized");
            auto* motion = lock.GetBody().GetMotionProperties();
            motion->SetLinearDamping(.125F);
            motion->SetInverseMass(
                std::nextafter(motion->GetInverseMass(), std::numeric_limits<float>::infinity()));
        }
        auto settings = physics.GetPhysicsSettings();
        ++settings.mNumPositionSteps;
        physics.SetPhysicsSettings(settings);
    });
}
bool warmupReady(const PhysicsState& observed, Category category) {
    if (category == Category::sleeping)
        return !observed.active;
    if (category == Category::obstacle)
        return observed.obstacleContacts > 0;
    return observed.terrainContacts > 0;
}
PhysicsState sourceState(const JoltPhysicsContext& source) {
    return source.state;
}
PhysicsState sourceState(const PhysicsWorld& source) {
    return source.state();
}
PhysicsStepResult
advanceSource(JoltPhysicsContext& source, Vec3 desired, float time, float interval) {
    return stepPhysicsContext(source, desired, time, interval);
}
PhysicsStepResult advanceSource(PhysicsWorld& source, Vec3 desired, float time, float interval) {
    return source.stepWithReceipt(desired, time, interval);
}
template <class Source>
float warmup(Source& source, Category category, float dt, Counts& count) {
    requireInputs(source.allowSleeping(category == Category::sleeping),
                  "explicit source sleep permission");
    float time{};
    const std::size_t steps = category == Category::free ? 0U : 4096U;
    for (std::size_t i = 0; i < steps; ++i) {
        requireInputs(advanceSource(source, {}, time, dt).succeeded(),
                      "source warmup is a real successful update");
        time += dt;
        ++count.warmupSteps;
        if (warmupReady(sourceState(source), category))
            break;
    }
    if (category != Category::free)
        requireInputs(sourceState(source).terrainContacts > 0
                          || sourceState(source).obstacleContacts > 0,
                      "contact source is actually observed");
    if (category == Category::sleeping) {
        requireInputs(!sourceState(source).active, "source really reaches solver-owned sleep");
        ++count.slept;
    }
    if (category == Category::obstacle)
        requireInputs(sourceState(source).obstacleContacts > 0,
                      "moving-obstacle source really touched the body");
    if (sourceState(source).terrainContacts > 0 || sourceState(source).obstacleContacts > 0)
        ++count.contacts;
    return time;
}
VelocityControlMap controlMap(float speed) {
    return {{{Vec3{speed, 0, 0}, {}, Vec3{0, speed, 0}, {}, {}, {}, Vec3{0, 0, speed}}}};
}
NavigationMotionDriverSettings driverSettings(float dt) {
    NavigationMotionDriverSettings settings;
    settings.predictionSteps = 3;
    settings.horizon = 3 * dt;
    settings.sweeps = 1;
    settings.orientationWeight = 0;
    settings.angularVelocityWeight = 0;
    return settings;
}
void driverBranchContract(JoltPhysicsBranch& branch, float scale, float dt) {
    const auto map = controlMap(scale);
    const PhysicsMotionDriverRollout rollout{branch, map, Vec3{}};
    NavigationMotionEnvironment environment;
    environment.gravity = branch.linearSource()->gravity;
    const auto settings = driverSettings(dt);
    const motion_detail::MotionDriverRolloutInput input{
        settings, environment, rollout.sourceState(), dt};
    const NavigationMotionControl control{.throttle = .125F, .steering = -.25F};
    std::size_t work{};
    const auto predicted = rollout.evaluate(input, control, work);
    const auto immediate = rollout.immediate(input, control, work);
    const std::array held{map.request(control), map.request(control), map.request(control)};
    std::array<PhysicsStepResult, 3> actual;
    requireInputs(replayPhysicsBranch(branch, held, dt, actual).succeeded && work == 5,
                  "driver horizon and independent immediate charge actual integration attempts");
    requireInputs(predicted.horizon.transform.translation == actual.back().observation.position
                      && predicted.horizon.linearVelocity == actual.back().observation.velocity
                      && predicted.immediate.state.transform == immediate.state.transform
                      && predicted.immediate.state.linearVelocity == immediate.state.linearVelocity
                      && immediate.state.transform.translation
                             == actual.front().observation.position
                      && immediate.state.linearVelocity == actual.front().observation.velocity,
                  "driver forecasts preserve closed source clock and independent immediate branch");
}
void replayCase(Category category, float scale, float halfHeight, float dt, Counts& count) {
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{64};
    std::unique_ptr<JoltPhysicsBranch> branch;
    std::optional<PhysicsActuationObservation> capturedActuator;
    const std::array controls{
        Vec3{}, Vec3{scale, 0, 0}, Vec3{scale, 0, 0}, Vec3{0, -scale, 0}, Vec3{}, Vec3{}};
    std::array<PhysicsStepResult, controls.size()> predicted{};
    float captureTime{};
    {
        const auto scenario = scenarioFor(category, scale, halfHeight, dt);
        const Terrain terrain{scenario};
        JoltPhysicsContext source;
        const auto height = category == Category::free
                                ? 3 * scale
                                : terrain.height(0, 0) + scenario.agent.radius
                                      + scenario.agent.halfHeight + .25F * scale;
        requireInputs(source.prepare(terrain, scenario, {0, 0, height}),
                      "source context initialized");
        auto resources = workerBudget(source);
        configureSource(source);
        captureTime = warmup(source, category, dt, count);
        const auto before = solverState(source);
        const auto observed = source.state;
        branch = std::make_unique<JoltPhysicsBranch>(
            worker(source, resources, work), payloadCapacity, memory, work);
        requireInputs(branch->capture(source, captureTime) == PhysicsBranchFailure::none,
                      "bounded complete source capture");
        capturedActuator = source.actuationObservation();
        requireInputs(bool(capturedActuator), "real source actuator observed");
        test::physical_proposal::sameActuator(*capturedActuator, branch->linearSource());
        count.minimumBytes = std::min(count.minimumBytes, branch->snapshotBytes());
        count.maximumBytes = std::max(count.maximumBytes, branch->snapshotBytes());
        driverBranchContract(*branch, scale, dt);
        for (std::size_t repeat = 0; repeat < 2; ++repeat) {
            std::array<PhysicsStepResult, controls.size()> repeated{};
            auto& output = repeat == 0 ? predicted : repeated;
            const auto replay = replayPhysicsBranch(*branch, controls, dt, output);
            requireInputs(replay.succeeded && replay.written == controls.size(),
                          "shared replay uses only the owned worker");
            if (repeat != 0)
                for (std::size_t i = 0; i < controls.size(); ++i)
                    requireInputs(sameReceipt(predicted[i], repeated[i]),
                                  "repeated branch has exact source clock/state/contact facts");
            count.predictedSteps += replay.written;
        }
        requireInputs(solverState(source) == before && sameInputState(observed, source.state),
                      "capture and rollouts never advance or restore live source");
        float time = captureTime;
        for (std::size_t i = 0; i < controls.size(); ++i) {
            const auto actual = stepPhysicsContext(source, controls[i], time, dt);
            requireInputs(sameReceipt(actual, predicted[i]),
                          "complete forecast equals later actual physics values");
            time += dt;
            ++count.sourceSteps;
        }
    }
    std::array<PhysicsStepResult, controls.size()> detached{};
    test::physical_proposal::sameActuator(*capturedActuator, branch->linearSource());
    const auto replay = replayPhysicsBranch(*branch, controls, dt, detached);
    requireInputs(replay.succeeded && replay.written == controls.size(),
                  "snapshot survives source bodies/terrain/scenario destruction");
    for (std::size_t i = 0; i < controls.size(); ++i)
        requireInputs(sameReceipt(predicted[i], detached[i]),
                      "detached source replays complete owned state");
    count.detachedSteps += replay.written;
    requireInputs(work.used() == 35 && memory.used() == sizeof(JoltPhysicsBranch) + payloadCapacity,
                  "restart never resets work or grows fixed capture storage");
    test::current_source::replay(*branch, controls, dt, predicted, work, sameReceipt);
    branch.reset();
    requireInputs(work.used() == 63 && memory.used() == 0,
                  "storage release refunds memory only, never work");
    ++count.cases;
}
enum class ReplayMode {
    ready,
    restartRefusal,
    stepRefusal,
    physicsRefusal,
    throws
};
struct ReplayProbe {
    ReplayMode mode;
    std::size_t restarts{}, steps{};
    PhysicsBranchFailure restart() {
        ++restarts;
        return mode == ReplayMode::restartRefusal ? PhysicsBranchFailure::workLimit
                                                  : PhysicsBranchFailure::none;
    }
    PhysicsBranchStep step(Vec3, float dt) {
        ++steps;
        if (steps == 2 && mode == ReplayMode::throws)
            throw std::runtime_error("replay fixture callback");
        if (steps == 2 && mode == ReplayMode::stepRefusal)
            return {PhysicsBranchFailure::workLimit, std::nullopt, 0};
        PhysicsStepResult result;
        result.phase = PhysicsStepPhase::completed;
        result.elapsedSeconds = static_cast<double>(dt);
        if (steps == 2 && mode == ReplayMode::physicsRefusal)
            result.failure = PhysicsStepFailure::backendUpdate;
        return {PhysicsBranchFailure::none, result, 0};
    }
};
struct LinearReplayProbe : ReplayProbe {
    std::optional<PhysicsLinearBranchSource> linearSource() const {
        return PhysicsLinearBranchSource{};
    }
};
void driverTerminalCase(ReplayMode mode, const motion_detail::MotionDriverRolloutInput& input) {
    LinearReplayProbe probe{{mode}};
    const PhysicsMotionDriverRollout rollout{probe, controlMap(1), Vec3{}};
    std::size_t work{};
    bool refused{};
    try {
        (void)rollout.evaluate(input, {}, work);
    } catch (const PhysicsRolloutError& failure) {
        refused = true;
        requireInputs(failure.cause
                          == (mode == ReplayMode::physicsRefusal ? PhysicsBranchFailure::none
                                                                 : PhysicsBranchFailure::workLimit),
                      "original branch refusal preserved");
        if (mode == ReplayMode::physicsRefusal)
            requireInputs(failure.receipt && failure.receipt->completed()
                              && failure.receipt->failure == PhysicsStepFailure::backendUpdate,
                          "completed failing receipt survives driver exception");
    } catch (const std::runtime_error&) {
        refused = true;
        requireInputs(mode == ReplayMode::throws, "original backend exception propagated");
    }
    const auto expected = mode == ReplayMode::ready            ? 4U
                          : mode == ReplayMode::restartRefusal ? 0U
                                                               : 2U;
    requireInputs(work == expected && probe.steps == expected
                      && refused == (mode != ReplayMode::ready),
                  "failed driver attempt has no retry or integration refund");
}
void driverRefusals() {
    auto settings = driverSettings(1.F / 64);
    NavigationMotionEnvironment environment;
    environment.gravity = {};
    NavigationMotionState state;
    const motion_detail::MotionDriverRolloutInput input{settings, environment, state, 1.F / 64};
    for (auto mode : {ReplayMode::ready,
                      ReplayMode::restartRefusal,
                      ReplayMode::stepRefusal,
                      ReplayMode::physicsRefusal,
                      ReplayMode::throws}) {
        driverTerminalCase(mode, input);
    }
    LinearReplayProbe probe{{ReplayMode::ready}};
    const PhysicsMotionDriverRollout rollout{probe, controlMap(1), Vec3{}};
    for (int axis = 0; axis < 4; ++axis) {
        auto invalid = state;
        auto wrongEnvironment = environment;
        if (axis == 0)
            invalid.transform.translation.x = 1;
        if (axis == 1)
            invalid.gear = 1;
        if (axis == 2)
            invalid.angularVelocity.x = 1;
        if (axis == 3)
            wrongEnvironment.gravity.z = 1;
        std::size_t work{};
        bool refused{};
        try {
            (void)rollout.immediate(
                {settings, wrongEnvironment, invalid, input.deltaTime}, {}, work);
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        requireInputs(refused && work == 0 && probe.steps == 0 && probe.restarts == 0,
                      "source binding mismatch refuses before backend work");
    }
    std::cout << "driver_refusals terminal_paths=5 binding_refusals=4\n";
}
void linearCapabilityContracts() {
    const auto scenario = scenarioFor(Category::free, 1, .5F, 1.F / 64);
    const Terrain terrain{scenario};
    for (bool rotated : {false, true}) {
        JoltPhysicsContext source;
        requireInputs(source.prepare(terrain, scenario, {0, 0, 3}), "capability source prepared");
        auto resources = workerBudget(source);
        // Actual backend gravity may differ from the retained initialized input.
        JoltPhysicsContextTestAccess::editBackend(source, [&](JPH::PhysicsSystem& physics) {
            physics.SetGravity({1, -2, 3});
            if (rotated)
                physics.GetBodyInterface().SetRotation(
                    JoltPhysicsContextTestAccess::agent(source),
                    JPH::Quat::sRotation(JPH::Vec3::sAxisY(), .25F),
                    JPH::EActivation::DontActivate);
        });
        RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
        PhysicsBranchWork work{8};
        JoltPhysicsBranch branch{worker(source, resources, work), payloadCapacity, memory, work};
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                      "general branch still captures compatible rotated body");
        if (rotated) {
            requireInputs(!branch.linearSource(),
                          "linear adapter capability refuses rotated source");
            bool refused{};
            try {
                const PhysicsMotionDriverRollout unsupported{branch, controlMap(1), Vec3{}};
            } catch (const PhysicsRolloutError& error) {
                refused = error.cause == PhysicsBranchFailure::unsupportedSource;
            }
            requireInputs(refused && work.used() == 2, "unsupported adapter never restarts worker");
            requireInputs(branch.restart() == PhysicsBranchFailure::none,
                          "unsupported source bound");
            test::current_source::unavailableOrUnsupported(branch,
                                                           PhysicsBranchFailure::unsupportedSource);
            continue;
        }
        const PhysicsMotionDriverRollout rollout{branch, controlMap(1), Vec3{}};
        NavigationMotionEnvironment environment;
        environment.gravity = {1, 3, -2};
        const auto settings = driverSettings(scenario.timeStep);
        std::size_t steps{};
        const auto prediction = rollout.immediate(
            {settings, environment, rollout.sourceState(), scenario.timeStep}, {}, steps);
        const auto actual = stepPhysicsContext(source, {}, 0, scenario.timeStep);
        requireInputs(actual.succeeded() && steps == 1
                          && actual.observation.velocity == prediction.state.linearVelocity
                          && actual.observation.position == prediction.state.transform.translation,
                      "captured actual backend gravity survives source input mismatch and restore");
    }
    std::cout << "driver_capability rotated_refusals=1 actual_gravity=1\n";
}
static_assert(PhysicsBranchReplay<JoltPhysicsBranch> && PhysicsBranchReplay<ReplayProbe>);
void replayContracts() {
    const std::array controls{Vec3{}, Vec3{1, 0, 0}, Vec3{}};
    std::array<PhysicsStepResult, controls.size()> output{};
    ReplayProbe limited{ReplayMode::ready};
    const auto insufficient = replayPhysicsBranch(
        limited, controls, 1.F / 64, std::span<PhysicsStepResult>{output}.first(2));
    requireInputs(insufficient.failure == PhysicsBranchFailure::insufficientOutput
                      && limited.restarts == 0 && limited.steps == 0,
                  "caller output bound validated before any branch operation");
    for (auto mode : {ReplayMode::ready,
                      ReplayMode::restartRefusal,
                      ReplayMode::stepRefusal,
                      ReplayMode::physicsRefusal}) {
        ReplayProbe probe{mode};
        const auto result = replayPhysicsBranch(probe, controls, 1.F / 64, output);
        const auto expected =
            mode == ReplayMode::ready ? 3U : (mode == ReplayMode::restartRefusal ? 0U : 2U);
        requireInputs(probe.restarts == 1 && probe.steps == expected
                          && result.succeeded == (mode == ReplayMode::ready),
                      "shared replay stops once without retry or extra step");
        if (mode == ReplayMode::physicsRefusal)
            requireInputs(result.written == 2
                              && output[1].failure == PhysicsStepFailure::backendUpdate
                              && output[1].elapsedSeconds == 1.0 / 64,
                          "failed completed update remains an explicit consumed receipt");
    }
    ReplayProbe throwing{ReplayMode::throws};
    bool propagated{};
    try {
        (void)replayPhysicsBranch(throwing, controls, 1.F / 64, output);
    } catch (const std::runtime_error&) {
        propagated = true;
    }
    requireInputs(propagated && throwing.restarts == 1 && throwing.steps == 2,
                  "replay exception propagates once");
    std::cout << "branch_replay output_refusals=1 terminal_paths=4 exceptions=1\n";
}
void resourceContracts() {
    const auto scenario = scenarioFor(Category::free, 1, .5F, 1.F / 64);
    const Terrain terrain{scenario};
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3}), "quota source initialized");
    auto resources = workerBudget(source);
    const auto before = solverState(source);
    std::size_t bytes{};
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{64};
    {
        JoltPhysicsBranch branch{worker(source, resources, work), payloadCapacity, memory, work};
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                      "size reference captured");
        bytes = branch.snapshotBytes();
    }
    for (auto capacity : {std::size_t{0}, bytes - 1, bytes}) {
        const auto used = work.used();
        JoltPhysicsBranch branch{worker(source, resources, work), capacity, memory, work};
        const auto result = branch.capture(source, 0);
        requireInputs(result
                              == (capacity < bytes ? PhysicsBranchFailure::storageLimit
                                                   : PhysicsBranchFailure::none)
                          && work.used() == used + 2 && solverState(source) == before,
                      "zero/below/exact byte cap refuses without truncation or source mutation");
        if (capacity == bytes)
            test::current_source::storage(branch);
        if (capacity < bytes) {
            const auto charged = work.used();
            requireInputs(branch.restart() == PhysicsBranchFailure::poisoned
                              && branch.step({}, 1.F / 64).failure == PhysicsBranchFailure::poisoned
                              && branch.capture(source, 0) == PhysicsBranchFailure::poisoned
                              && work.used() == charged + 3,
                          "poisoned worker cannot masquerade as a restartable or captured source");
        }
    }
    test::current_source::quota(source, resources, memory, payloadCapacity, worker);
    bool memoryRefused{};
    try {
        RetainedMemoryBudget denied{sizeof(JoltPhysicsBranch) - 1};
        JoltPhysicsBranch branch{worker(source, resources, work), 0, denied, work};
    } catch (const foundation_detail::MemoryBudgetExceeded&) {
        memoryRefused = true;
    }
    requireInputs(memoryRefused && memory.used() == 0,
                  "capture metadata admission is distinct from upstream allocation failure");
    {
        RetainedMemoryBudget denied{sizeof(JoltPhysicsBranch) - 1};
        auto underfunded = denied.tryReserve(sizeof(JoltPhysicsBranch) - 1);
        bool refused{};
        try {
            JoltPhysicsBranch branch{
                worker(source, resources, work), payloadCapacity, std::move(*underfunded), work};
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        requireInputs(refused && denied.used() == 0,
                      "transferred capture lease cannot bypass storage admission");
    }
    {
        PhysicsBranchWork single{1};
        JoltPhysicsBranch branch{worker(source, resources, work), payloadCapacity, memory, single};
        requireInputs(branch.capture(source, std::numeric_limits<float>::quiet_NaN())
                              == PhysicsBranchFailure::invalidClock
                          && single.used() == 1
                          && branch.capture(source, 0) == PhysicsBranchFailure::workLimit
                          && single.used() == 1,
                      "invalid attempt charged, no renewed operation quota");
    }
    {
        JoltPhysicsBranch branch{worker(source, resources, work), payloadCapacity, memory, work};
        requireInputs(branch.step({}, 1.F / 64).failure == PhysicsBranchFailure::unavailableSnapshot
                          && branch.capture(source, 0) == PhysicsBranchFailure::none
                          && branch.capture(source, 0) == PhysicsBranchFailure::alreadyCaptured
                          && branch.restart() == PhysicsBranchFailure::none,
                      "one source per attempt, explicit restart required");
        const auto refused = branch.step({}, 0);
        requireInputs(
            refused.physics && refused.physics->failure == PhysicsStepFailure::invalidRequest
                && refused.physics->elapsedSeconds == 0
                && branch.step({}, 1.F / 64).failure == PhysicsBranchFailure::requiresRestart
                && branch.restart() == PhysicsBranchFailure::none,
            "actual refusal preserves its cause and requires explicit branch restart");
    }
    {
        JoltPhysicsBranch branch{worker(source, resources, work), payloadCapacity, memory, work};
        requireInputs(branch.capture(source, std::numeric_limits<float>::max())
                              == PhysicsBranchFailure::none
                          && branch.restart() == PhysicsBranchFailure::none
                          && branch.step({}, 1).failure == PhysicsBranchFailure::invalidClock,
                      "unrepresentable clock advancement refuses without hidden clamping");
    }
    requireInputs(solverState(source) == before && memory.used() == 0,
                  "all rejected attempts leave source and released capture memory unchanged");
    std::cout << "branch_resources byte_caps=3 memory_refusals=1 work_caps=1 restart_paths=1 "
                 "clock_limits=1\n";
}
void maximumMassContract() {
    auto scenario = scenarioFor(Category::free, 1, .5F, 1.F / 64);
    const Terrain terrain{scenario};
    scenario.agent.mass = std::numeric_limits<float>::max();
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3}),
                  "maximum finite configured actuator mass remains representable");
    auto resources = workerBudget(source);
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{8};
    auto provided = worker(source, resources, work);
    JoltPhysicsBranch branch{std::move(provided), payloadCapacity, memory, work};
    requireInputs(
        branch.capture(source, 0) == PhysicsBranchFailure::none
            && branch.restart() == PhysicsBranchFailure::none,
        "configured mass seed avoids overflowing reciprocal reconstruction during body recreation");
    const auto predicted = branch.step({}, scenario.timeStep);
    const auto actual = stepPhysicsContext(source, {}, 0, scenario.timeStep);
    requireInputs(
        predicted.physics && sameReceipt(*predicted.physics, actual)
            && actual.failure == PhysicsStepFailure::unrepresentableForce
            && actual.elapsedSeconds == 0,
        "exact actual inverse mass and original physical refusal preserved at finite mass limit");
    std::cout << "branch_mass finite_max=1 original_refusals=1\n";
}
void sourceContracts() {
    const auto scenario = scenarioFor(Category::free, 1, .5F, 1.F / 64);
    const Terrain terrain{scenario};
    JoltPhysicsContext source;
    requireInputs(source.prepare(terrain, scenario, {0, 0, 3}),
                  "source identity fixture initialized");
    auto resources = workerBudget(source);
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{32};
    {
        auto owned = worker(source, resources, work);
        const auto* alias = owned.get();
        JoltPhysicsBranch branch{std::move(owned), payloadCapacity, memory, work};
        requireInputs(branch.capture(*alias, 0) == PhysicsBranchFailure::sourceIsWorker,
                      "live source can never be this worker");
    }
    {
        JoltPhysicsBranch branch{worker(source, resources, work), payloadCapacity, memory, work};
        JoltPhysicsContextTestAccess::editBackend(source, [&](JPH::PhysicsSystem& physics) {
            physics.GetBodyInterface().SetPosition(JoltPhysicsContextTestAccess::agent(source),
                                                   {0, 4, 0},
                                                   JPH::EActivation::DontActivate);
        });
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::staleObservation,
                      "unpublished changed body is not a valid observed source");
        source.observe();
        requireInputs(branch.capture(source, 0) == PhysicsBranchFailure::none,
                      "explicit current observation admits the actual changed source");
    }
    requireInputs(memory.used() == 0, "source validity checks retain no hidden storage");
    std::cout << "branch_source alias_refusals=1 stale_refusals=1 refreshed=1\n";
}
void driverFitCase(Category category, float scale, std::size_t& fits, std::size_t& wrongServo) {
    const auto dt = 1.F / 64;
    const auto scenario = scenarioFor(category, scale, .5F, dt);
    const Terrain terrain{scenario};
    JoltPhysicsContext source;
    const auto height = category == Category::free ? 3 * scale
                                                   : terrain.height(0, 0) + scenario.agent.radius
                                                         + scenario.agent.halfHeight + .25F * scale;
    requireInputs(source.prepare(terrain, scenario, {0, 0, height}), "driver fit source prepared");
    auto resources = workerBudget(source);
    Counts counts;
    const auto time = warmup(source, category, dt, counts);
    const auto before = solverState(source);
    const auto observed = source.state;
    RetainedMemoryBudget memory{sizeof(JoltPhysicsBranch) + payloadCapacity};
    PhysicsBranchWork work{20000};
    JoltPhysicsBranch branch{worker(source, resources, work), payloadCapacity, memory, work};
    requireInputs(branch.capture(source, time) == PhysicsBranchFailure::none,
                  "fit source captured");
    const auto map = controlMap(scale);
    const PhysicsMotionDriverRollout rollout{branch, map, Vec3{}};
    auto settings = driverSettings(dt);
    settings.predictionSteps = 1;
    settings.horizon = dt;
    NavigationMotionEnvironment environment;
    environment.gravity = scenario.gravity;
    const motion_detail::MotionDriverTarget target{
        Vec3{.25F, -.125F, 0} * scale, rollout.sourceState().transform.forward, {}};
    const auto fit = motion_detail::driveMotionTarget(
        rollout, settings, environment, rollout.sourceState(), {}, target, dt);
    requireInputs(
        fit.admissible && work.used() == 2 * fit.result.modelSteps + 2
            && solverState(source) == before && sameInputState(source.state, observed),
        "actual driver uses one captured branch and leaves source untouched while fitting");
    const auto applied = stepPhysicsContext(source, map.request(fit.result.control), time, dt);
    requireInputs(applied.succeeded()
                      && applied.observation.position
                             == fit.result.motion.state.transform.translation
                      && applied.observation.velocity == fit.result.motion.state.linearVelocity,
                  "selected controls applied once equal driver's complete physical response");
    requireInputs(branch.restart() == PhysicsBranchFailure::none, "explicit diagnostic restart");
    const auto doubled = branch.step(fit.result.motion.state.linearVelocity, dt);
    if (doubled.physics && doubled.physics->observation.velocity != applied.observation.velocity)
        ++wrongServo;
    ++fits;
}
enum class AdmissionCase {
    accepted,
    denied,
    stale,
    quota
};
struct AdmissionCounts {
    std::size_t accepted{}, denied{}, stale{}, quota{}, anchor{}, published{}, applied{};
};
MovementController controllerFor(
    NavigationEngine& engine, Vec3 start, float scale, float sign, const Scenario& source) {
    VolumeBuildSettings build;
    build.voxelSize = scale;
    requireInputs(bool(engine.buildVolume(
                      TriangleSoup{}, {Vec3{-8, -8, -8} * scale, Vec3{8, 8, 8} * scale}, build)),
                  "retained free-volume corridor");
    NavigationAgentSettings settings;
    static_cast<void>(settings.domains.allow(navigation_domains::volume));
    settings.body = {source.agent.radius, 2 * (source.agent.halfHeight + source.agent.radius)};
    settings.motion.maximumSpeed = source.agent.maximumSpeed;
    settings.motion.maximumAcceleration = source.agent.maximumAcceleration;
    settings.motion.maximumDeceleration = source.agent.maximumAcceleration;
    settings.motion.maximumJerk = 2048 * scale;
    settings.tracking.maximumPredictionSteps =
        0; // Explicit one-step host suite;no hidden fallback.
    const auto agent = engine.createAgent(settings);
    requireInputs(
        agent.has_value()
            && engine.navigate(*agent, start, start + Vec3{sign * scale * 2, 0, 0}).pathStatus
                   == PathStatus::success,
        "native route from the actual offset observation");
    NavigationAgentProfile profile;
    static_cast<void>(profile.domains.allow(navigation_domains::volume));
    profile.radius = settings.body.radius;
    profile.height = settings.body.height;
    profile.maximumSpeed = settings.motion.maximumSpeed;
    profile.maximumAcceleration = settings.motion.maximumAcceleration;
    profile.maximumDeceleration = settings.motion.maximumDeceleration;
    profile.maximumJerk = settings.motion.maximumJerk;
    MovementController controller(profile, settings.tracking);
    const auto plan = engine.motionPlan(*agent);
    requireInputs(plan && plan->segment(0) && controller.setMotionPlan(*plan->segment(0)),
                  "same owned route support");
    return controller;
}
void sameProgress(const MovementController& a, const MovementController& b) {
    const auto x = a.progress(), y = b.progress();
    requireInputs(x.status == y.status && x.pathPointIndex == y.pathPointIndex
                      && x.secondsWithoutProgress == y.secondsWithoutProgress
                      && x.referenceRemainingDistance == y.referenceRemainingDistance,
                  "outer admission rolls back tracking only");
}
void physicalAdmissionCase(
    float scale, float sign, bool sleeping, AdmissionCase mode, AdmissionCounts& count) {
    const float dt = 1.F / 64;
    const auto category = sleeping ? Category::sleeping : Category::free;
    const auto scenario = scenarioFor(category, scale, .5F, dt);
    const Terrain terrain{scenario};
    PhysicsWorld source;
    const auto height =
        sleeping ? scenario.agent.radius + scenario.agent.halfHeight + .25F * scale : 3.F * scale;
    requireInputs(source.initialize(terrain, scenario, {0, 0, height}), "host source prepared");
    Counts setup;
    auto time = warmup(source, category, dt, setup);
    // One extra measured tick after sleep gives a real zero derivative, rather
    // than inventing acceleration at the tick where the solver first sleeps.
    const auto previous = source.state().velocity;
    requireInputs(source.stepWithReceipt({}, time, dt).succeeded(),
                  "actual derivative observation");
    time += dt;
    const auto acceleration = (source.state().velocity - previous) / dt;
    const Vec3 offset{0, 0, scenario.agent.radius + scenario.agent.halfHeight};
    const auto requirements = PhysicsWorldAttempt::requirements(source, payloadCapacity, 0);
    auto memory = std::make_shared<RetainedMemoryBudget>(requirements.totalBytes);
    PhysicsWorkerBudget resources{memory, 1, 0};
    PhysicsBranchWork work{mode == AdmissionCase::quota ? 3U : 20000U};
    PhysicsWorldAttempt attempt{source, resources, *memory, work, payloadCapacity, 0, time};
    auto& branch = attempt.preview();
    const auto map = controlMap(scale);
    const PhysicsMotionDriverRollout rollout{branch, map, offset};
    NavigationDrivenState observed;
    observed.motion.state = rollout.sourceState();
    observed.observedAcceleration = acceleration;
    NavigationEngine engine;
    auto controller =
        controllerFor(engine, observed.motion.state.transform.translation, scale, sign, scenario);
    const auto before = snapshotMotionController(controller);
    requireInputs(before.has_value(), "outer admission checkpoint");
    const auto physicalBefore = source.state();
    NavigationDrivenSettings settings;
    settings.parkingEnabled = false; // No unqualified host hold promise.
    settings.environment.gravity = scenario.gravity;
    settings.driver = driverSettings(dt);
    settings.driver.predictionSteps = 1;
    settings.driver.horizon = dt;
    std::optional<NavigationDrivenStepOrigin> origin = NavigationDrivenStepOrigin::hostParking;
    bool quota{};
    std::size_t consumed{};
    {
        motion_detail::ControllerStepTransaction admission(controller);
        try {
            const auto candidate = motion_detail::driveMovementStep(
                controller, rollout, settings, observed, dt, false, &origin);
            requireInputs(
                candidate.movement.valid && origin == NavigationDrivenStepOrigin::model
                    && work.used() > 1,
                "native intent,fitting,support and provenance compose on one closed source");
            requireInputs(sameInputState(source.state(), physicalBefore),
                          "candidate never advances live host");
            if (mode == AdmissionCase::stale)
                requireInputs(source.stepWithReceipt({0, scale, 0}, time, dt).succeeded(),
                              "external host observation genuinely advances");
            const auto permission = mode == AdmissionCase::denied
                                        ? PhysicsApplicationPermission::denied
                                        : PhysicsApplicationPermission::permitted;
            const auto application =
                attempt.apply(source, map.request(candidate.next.control), time, dt, permission);
            if (const auto* applied = std::get_if<PhysicsStepResult>(&application)) {
                requireInputs(
                    applied->succeeded()
                        && applied->observation.position - offset
                               == candidate.next.motion.state.transform.translation
                        && applied->observation.velocity
                               == candidate.next.motion.state.linearVelocity
                        && (applied->observation.velocity - observed.motion.state.linearVelocity)
                                   / dt
                               == candidate.next.observedAcceleration,
                    "single World application acknowledges actual offset response and derivative");
                // World retains its existing authority. Publish the private cursor
                // only after its factual acknowledgement;never rewind physics.
                admission.commit();
                ++count.published;
                ++count.accepted;
                ++count.applied;
                ++count.anchor;
            } else if (const auto* refused = std::get_if<PhysicsApplicationRefusal>(&application)) {
                requireInputs(*refused == PhysicsApplicationRefusal::permissionDenied,
                              "explicit permission refuses before World application");
                ++count.denied;
            } else {
                requireInputs(std::get<PhysicsBranchFailure>(application)
                                  == PhysicsBranchFailure::staleSource,
                              "owned source refusal governs publication without restoring host");
                ++count.stale;
            }
        } catch (const PhysicsRolloutError& error) {
            quota = mode == AdmissionCase::quota && error.cause == PhysicsBranchFailure::workLimit;
            requireInputs(quota && work.used() == 3 && !origin,
                          "quota refuses without renewing work or leaking provenance");
            ++count.quota;
        }
        consumed = work.used();
    }
    requireInputs(work.used() == consumed && consumed > 1,
                  "outer rollback cannot refund cumulative branch work");
    if (mode != AdmissionCase::accepted) {
        sameProgress(controller, *before);
        if (mode != AdmissionCase::stale)
            requireInputs(sameInputState(source.state(), physicalBefore),
                          "rejected attempt leaves host intact");
    }
    requireInputs(quota == (mode == AdmissionCase::quota), "original attempt outcome preserved");
}
void physicalAdmissionContracts() {
    AdmissionCounts count;
    for (float scale : {.5F, 1.F, 2.F})
        for (float sign : {-1.F, 1.F})
            for (bool sleeping : {false, true})
                for (auto mode : {AdmissionCase::accepted,
                                  AdmissionCase::denied,
                                  AdmissionCase::stale,
                                  AdmissionCase::quota})
                    physicalAdmissionCase(scale, sign, sleeping, mode, count);
    requireInputs(count.accepted == 12 && count.denied == 12 && count.stale == 12
                      && count.quota == 12 && count.published == count.applied
                      && count.anchor == count.applied,
                  "complete four-category admission suite");
    std::cout << "physical_admission accepted=" << count.accepted << " denied=" << count.denied
              << " stale=" << count.stale << " quota=" << count.quota << " anchors=" << count.anchor
              << " published=" << count.published << " applied=" << count.applied << '\n';
}
} // namespace

int main(int argc, char** argv) {
    try {
#if defined(RGN_HAS_GROUND)
        if (argc == 3 && std::string_view{argv[1]} == "--physical-cohort-completion")
            return test::service_applied_source::cohort::runCLI(argv[2]);
        if (argc > 1)
            return test::ground::runAttemptJourney(argc, argv);
#else
        requireInputs(argc == 1 && argv, "Ground journey needs a Ground-enabled build");
#endif
        test::worker_admission::run();
        test::source_readset::run(solverState);
        test::physical_proposal::run();
        test::physical_prediction::run();
        replayContracts();
        driverRefusals();
        linearCapabilityContracts();
        resourceContracts();
        sourceContracts();
        maximumMassContract();
        physicalAdmissionContracts();
        std::size_t fits{}, wrongServo{};
        for (auto category : categories) {
            Counts count;
            for (float scale : {.5F, 1.F, 2.F})
                for (float halfHeight : {0.F, .5F})
                    for (float dt : {1.F / 128, 1.F / 64, 1.F / 32})
                        replayCase(category, scale, halfHeight, dt, count);
            std::cout << "branch_category=" << static_cast<int>(category)
                      << " cases=" << count.cases << " actual=" << count.sourceSteps
                      << " predicted=" << count.predictedSteps
                      << " detached=" << count.detachedSteps << " contacts=" << count.contacts
                      << " slept=" << count.slept << " warmup=" << count.warmupSteps
                      << " snapshot_min=" << count.minimumBytes
                      << " snapshot_max=" << count.maximumBytes << '\n';
            requireInputs(count.cases == 18 && count.sourceSteps == 108
                              && count.predictedSteps == 216 && count.detachedSteps == 108,
                          "complete five-category physical campaign executed");
            for (float scale : {.5F, 1.F, 2.F})
                driverFitCase(category, scale, fits, wrongServo);
        }
        requireInputs(fits == 15 && wrongServo > 0,
                      "physical driver fit and double-servo counterexamples");
        std::cout << "driver_physics variants=90 fits=" << fits << " double_servo=" << wrongServo
                  << '\n';
        std::cout << "driver_layout branch_bytes=" << sizeof(JoltPhysicsBranch) << '\n';
        std::cout << "current_source variants=90 categories=5 preview_steps=1350 added_work=2520"
                     " storage_refusals=1 unavailable_refusals=2 quota_refusals=1 "
                     "unsupported_refusals=1\n";
#if defined(RGN_HAS_GROUND)
        test::ground::groundWorldFixtureContracts();
        test::ground::resolvedGoalContracts<test::ground::AttemptJourney>();
        test::ground::driverSelectionObservationContracts();
        test::ground::groundContinuationContracts();
        test::ground::groundTerminalContracts();
        test::ground::groundTerminalJourneyContracts();
        test::ground::groundJourneyObservationContracts();
        test::physical_preparation::run();
        test::reserved_journey::run();
        test::service_capture::run();
        test::terminal_prepared::run();
        test::service_terminal::run();
        test::service_owned_terminal::run();
        test::tracking_prepared_stop::run();
        test::service_tracking_stop::run();
        test::service_deferred_arrival::run();
        test::service_completion::run();
        test::service_applied_source::run();
        test::applied_motion_observation::run();
#endif
        std::cout << "jolt_context_layout bytes=" << sizeof(JoltPhysicsContext)
                  << " alignment=" << alignof(JoltPhysicsContext) << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
