#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/models/motion_driver_rollout.h>
#include <rgn/motion/models/navigation_motion_driver.h>
#include <rgn/motion/models/navigation_motion_model.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <atomic>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <variant>

#include "../src/physics/application.h"
#include "../src/physics/context.h"
#include "../src/physics/jolt_branch.h"
#include "../src/physics/jolt_cohort_branch.h"
#include "../src/physics/jolt_cohort_dynamics.h"
#include "../src/physics/jolt_context.h"
#include "../src/physics/jolt_scene_capture.h"
#include "../src/physics/motion_cohort_driver_rollout.h"
#include "../src/physics/observation/cohort.h"
#include "../src/physics/observation/jolt.h"
#include "../src/physics/velocity_control_map.h"
#include "support/closed_replay_contract.h"
#include "support/cohort_capture_contract.h"
#include "support/cohort_observation_contract.h"
#include "support/jolt_cohort_observation_contract.h"
#include "support/jolt_context_access.h"
#include "support/shared_scene/capture.h"
#include "support/shared_scene/journey.h"
#include "support/shared_scene/mixed_service_capability_contract.h"
#include "support/shared_scene/native.h"
#include "support/shared_scene/providers.h"
#include "support/shared_scene/service.h"
#include "support/shared_scene/service_attempt_contract.h"
#include "support/world_inputs_contract.h"

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Core/Reference.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Collision/CollisionGroup.h>
#include <Jolt/Physics/Collision/GroupFilterTable.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/PhysicsStepListener.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace {
using namespace rgn;
using namespace rgn::test_lab;
using namespace rgn::test_lab::physics_detail;
using test::requireInputs;
using namespace test::shared_scene;
Vec3 turned(Vec3 value, bool turn) {
    return turn ? Vec3{-value.y, value.x, value.z} : value;
}
struct Fixture {
    Scenario scenario;
    std::array<Vec3, bodyCount> starts, desired;
    std::array<float, bodyCount> masses{2, 4, 1};
    bool reverse;
    float scale;
};
Fixture fixture(int category, std::size_t variant) {
    const auto scale = std::array{.5F, 1.F, 2.F}[variant % 3];
    const auto bits = variant / 3;
    auto scenario = test::inputFixture(scale);
    scenario.agent.halfHeight = (bits & 1U) ? .5F * scale : 0;
    scenario.agent.mass = 2;
    scenario.gravity = {0, 0, category == 4 ? -9.81F : 0.F};
    scenario.obstacle.center = Vec3{6, 6, 0} * scale;
    // A distant moving role exercises the captured absolute clock without
    // changing the agent/contact geometry of the historical paired cases.
    scenario.obstacle.travelDistance = scale;
    const auto height =
        category == 4 ? scenario.agent.halfHeight + scenario.agent.radius : 3 * scale;
    Fixture result{scenario,
                   {{{-1, 0, 0}, {1, 0, 0}, {0, 3, 0}}},
                   {{{1, 0, 0}, {-1, 0, 0}, {}}},
                   {2, 4, 1},
                   (bits & 4U) != 0,
                   scale};
    if (category == 1) {
        result.starts[1] = {0, -1, 0};
        result.desired[1] = {0, 1, 0};
    } else if (category == 2 || category == 3) {
        result.starts[1] = {};
        result.desired[0] = {category == 2 ? 2.F : 1.F, 0, 0};
        result.desired[1] = {category == 2 ? .25F : 0.F, 0, 0};
    }
    for (std::size_t i = 0; i < bodyCount; ++i) {
        result.starts[i] =
            turned(result.starts[i], (bits & 2U) != 0) * scale + Vec3{.75F, -.5F, 0} * scale;
        result.starts[i].z = height;
        result.desired[i] = turned(result.desired[i], (bits & 2U) != 0) * scale;
    }
    return result;
}
// Test-only host fixture, not a second navigation/World implementation. It owns
// two additional physical bodies in the real Context's scene, stages their
// existing pure servo proposals, then calls the production primary applyStep.
// No native collective candidate or contact certificate is fabricated here.
using SingleNativeCohort = JoltCohortBranch<JoltCohortDynamics<1>>;
struct ObservedCohortSource {
    // One serialized initialization/registration owner for these native probes.
    // Counter precedes the backend and therefore outlives it, including during
    // constructor unwinding. Every completed object owns exactly one listener.
    ObservedCohortSource(const Terrain& terrain, const Scenario& scenario, Vec3 start) {
        requireInputs(source.prepare(terrain, scenario, start),
                      "observed physical source prepared");
        JoltPhysicsContextTestAccess::editBackend(source, [&](JPH::PhysicsSystem& physics) {
            counter.expected = &physics;
            physics.AddStepListener(&counter);
        });
    }
    ObservedCohortSource(const ObservedCohortSource&) = delete;
    ObservedCohortSource& operator=(const ObservedCohortSource&) = delete;
    ObservedCohortSource(ObservedCohortSource&&) = delete;
    ObservedCohortSource& operator=(ObservedCohortSource&&) = delete;
    StepCounter counter;
    JoltPhysicsContext source;
    ~ObservedCohortSource() {
        JoltPhysicsContextTestAccess::editBackend(
            source, [&](JPH::PhysicsSystem& physics) { physics.RemoveStepListener(&counter); });
    }
};
class SharedScene final {
public:
    explicit SharedScene(const Fixture& input) : input_(input), terrain_(input.scenario) {
        requireInputs(context_.prepare(terrain_, input.scenario, input.starts[0]),
                      "shared scene initialized through the production Context");
        ids_[0] = JoltPhysicsContextTestAccess::agent(context_);
    }
    ~SharedScene() {
        JoltPhysicsContextTestAccess::editBackend(context_, [&](JPH::PhysicsSystem& physics) {
            if (listening_)
                physics.RemoveStepListener(&counter_);
            auto& bodies = physics.GetBodyInterface();
            for (std::size_t i = 1; i < bodyCount; ++i)
                if (!ids_[i].IsInvalid()) {
                    bodies.RemoveBody(ids_[i]);
                    bodies.DestroyBody(ids_[i]);
                }
        });
    }
    SharedScene(const SharedScene&) = delete;
    SharedScene& operator=(const SharedScene&) = delete;
    SharedScene(SharedScene&&) = delete;
    SharedScene& operator=(SharedScene&&) = delete;
    void initialize(bool coupled) {
        JPH::Ref<JPH::GroupFilterTable> filter = new JPH::GroupFilterTable(bodyCount);
        if (!coupled)
            for (std::size_t i = 1; i < bodyCount; ++i)
                for (std::size_t j = 0; j < i; ++j)
                    filter->DisableCollision(static_cast<JPH::uint32>(i),
                                             static_cast<JPH::uint32>(j));
        JPH::BodyCreationSettings settings;
        {
            const JPH::BodyLockRead lock(
                JoltPhysicsContextTestAccess::backend(context_).GetBodyLockInterface(), ids_[0]);
            requireInputs(lock.Succeeded(), "source body copied under its read lock");
            settings = lock.GetBody().GetBodyCreationSettings();
        }
        JoltPhysicsContextTestAccess::editBackend(context_, [&](JPH::PhysicsSystem& physics) {
            auto& bodies = physics.GetBodyInterface();
            if (!coupled)
                bodies.SetCollisionGroup(ids_[0], {filter, 1, 0});
            for (const auto i : input_.reverse ? std::array<std::size_t, 2>{2, 1}
                                               : std::array<std::size_t, 2>{1, 2}) {
                const auto start = input_.starts[i];
                settings.mPosition = {start.x, start.z, start.y};
                settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
                settings.mMassPropertiesOverride.mMass = input_.masses[i];
                if (!coupled)
                    settings.mCollisionGroup = {filter, 1, static_cast<JPH::uint32>(i)};
                ids_[i] = bodies.CreateAndAddBody(settings, JPH::EActivation::Activate);
                requireInputs(!ids_[i].IsInvalid(), "extra physical agent admitted by Jolt");
            }
            counter_.expected = &physics;
            physics.AddStepListener(&counter_);
            listening_ = true;
        });
    }
    void captureOwnerContract(int category, std::size_t variant) {
        constexpr std::size_t capacity = 16384;
        const auto roles = context_.sceneBodyRoles();
        const std::array ids{roles[0], roles[1], roles[2], ids_[1], ids_[2]};
        std::array<JoltBodyCaptureRequest, 5> requests;
        for (std::size_t i = 0; i < ids.size(); ++i) {
            const auto motion = i == 0   ? JPH::EMotionType::Static
                                : i == 2 ? JPH::EMotionType::Kinematic
                                         : JPH::EMotionType::Dynamic;
            requests[i] = {ids[i], motion, input_.masses[i < 3 ? 0 : i - 2]};
        }
        const auto quote = joltWorkerRequirements(context_, 0);
        auto memory = std::make_shared<RetainedMemoryBudget>(quote.bytes);
        PhysicsWorkerBudget budget{memory, 1, 0};
        PhysicsBranchWork work{6};
        auto worker = prepareJoltWorker(context_, budget, work, 0);
        const auto stamp = context_.sourceStamp();
        const auto original = capturedFrame(context_, ids_);
        const auto updates = counter_.calls.load(std::memory_order_relaxed);
        std::array<CapturedJoltBody, 5> records;
        std::array<std::byte, capacity> payload;
        const auto attempt = [&](std::span<const JoltBodyCaptureRequest> source,
                                 std::span<CapturedJoltBody> output,
                                 std::span<std::byte> bytes,
                                 JoltSceneCaptureStatus expected) {
            requireInputs(work.admit(), "capture owner attempt admitted before backend reads");
            const auto result = context_.captureScene(*worker, source, output, bytes);
            requireInputs(result.status == expected,
                          "whole-scene owner retains its exact capture refusal cause");
            requireInputs(expected == JoltSceneCaptureStatus::captured
                              ? result.bytes > 0 && result.bytes <= bytes.size()
                              : result.bytes == 0,
                          "failed metadata/payload prefixes never become publishable snapshots");
            requireInputs(context_.currentSource(stamp)
                              && sameCapturedFrame(capturedFrame(context_, ids_), original)
                              && counter_.calls.load(std::memory_order_relaxed) == updates
                              && JoltPhysicsContextTestAccess::backend(*worker).GetNumBodies() == 0,
                          "capture/refusal never advances or mutates source or empty worker");
        };
        attempt(
            requests, std::span{records}.first(4), payload, JoltSceneCaptureStatus::invalidOutput);
        attempt(std::span{requests}.first(4),
                std::span{records}.first(4),
                payload,
                JoltSceneCaptureStatus::unsupportedTopology);
        requests.back().expectedMotion = JPH::EMotionType::Static;
        attempt(requests, records, payload, JoltSceneCaptureStatus::bodyCaptureFailed);
        requests.back().expectedMotion = JPH::EMotionType::Dynamic;
        attempt(
            requests, records, std::span{payload}.first(0), JoltSceneCaptureStatus::storageLimit);
        attempt(requests, records, payload, JoltSceneCaptureStatus::captured);
        worker.reset();
        requireInputs(work.used() == 6 && memory->used() == 0 && budget.usage().instances == 0,
                      "capture worker release frees storage without refunding work");
        std::cout << "scene_capture_owner category=" << category << " variant=" << variant
                  << " cases=5 work=" << work.used() << " source_updates=0 worker_bodies=0\n";
    }
    void nativeBranchContract(int category, std::size_t variant) {
        ObservedCohortSource scope{terrain_, input_.scenario, input_.starts[0]};
        auto& source = scope.source;
        auto& counter = scope.counter;
        const std::array ids{source.sceneBodyRoles()[1]};
        const auto original = source.sceneFrame(ids);
        const auto stamp = source.sourceStamp();
        PhysicsBranchWork work{category == 2 ? 4U : 32U};
        JoltCohortInputs<1> input{
            {input_.desired[0]}, {input_.masses[0]}, input_.scenario.agent.maximumAcceleration};
        auto branch =
            SingleNativeCohort::capture(source, ids, input, 0, {16384, interval, 0}, work);
        if (category == 1) {
            const auto a = branch->evaluate(input.desired);
            auto changed = input.desired;
            changed[0] = changed[0] * -1.F;
            const auto b = branch->evaluate(changed);
            const auto again = branch->evaluate(input.desired);
            requireInputs(samePhysicsCohortFrame(a, again) && !samePhysicsCohortFrame(a, b),
                          "one-body native fitting restores the same A after B exactly");
        } else if (category == 2) {
            bool refused{};
            try {
                static_cast<void>(branch->evaluate(input.desired));
            } catch (const std::runtime_error&) {
                refused = true;
            }
            requireInputs(refused && work.used() == 4 && !branch->fittingAvailable(),
                          "one-body native fitting retains exhausted work and poisoned phase");
        } else {
            const auto predicted = branch->predict();
            requireInputs(source.currentSource(stamp)
                              && samePhysicsCohortFrame(source.sceneFrame(ids), original),
                          "one-body native prediction leaves the source unchanged");
            if (category == 4)
                requireInputs(source.allowSleeping(false), "explicit source epoch change");
            const auto result =
                branch->applySource(source,
                                    0,
                                    category == 3 ? PhysicsApplicationPermission::denied
                                                  : PhysicsApplicationPermission::permitted);
            if (category == 0)
                requireInputs(
                    std::holds_alternative<PhysicsStepResult>(result)
                        && std::get<PhysicsStepResult>(result).succeeded()
                        && samePhysicsCohortFrame(source.sceneFrame(ids), predicted),
                    "one-body native source applies its single selected prediction exactly");
            else if (category == 3)
                requireInputs(std::get<PhysicsApplicationRefusal>(result)
                                  == PhysicsApplicationRefusal::permissionDenied,
                              "one-body native permission refusal stays terminal");
            else
                requireInputs(std::get<PhysicsBranchFailure>(result)
                                  == PhysicsBranchFailure::staleSource,
                              "one-body native source mutation refuses before application");
        }
        const std::array<std::size_t, 5> expectedWork{7, 9, 4, 6, 7};
        const auto updates = counter.calls.load(std::memory_order_relaxed);
        requireInputs(
            work.used() == expectedWork[static_cast<std::size_t>(category)]
                && updates == (category == 0 ? 1U : 0U)
                && !counter.invalid.load(std::memory_order_relaxed),
            "native one-body phase/source/permission cases preserve exact credits and Updates");
        const auto memory = branch->memoryBudget();
        branch.reset();
        requireInputs(memory->used() == 0, "native one-body branch releases all admitted storage");
        std::cout << "native_cohort_branch category=" << category << " variant=" << variant
                  << " agents=1 work=" << work.used() << " source_updates=" << updates
                  << " released=1\n";
    }
    void nativeDriverContract(int category, std::size_t variant) {
        ObservedCohortSource scope{terrain_, input_.scenario, input_.starts[0]};
        auto& source = scope.source;
        const std::array ids{source.sceneBodyRoles()[1]};
        const auto original = source.sceneFrame(ids);
        const auto stamp = source.sourceStamp();
        PhysicsBranchWork parent{category == 4 ? 6U : 32U};
        JoltCohortInputs<1> input{
            {input_.desired[0]}, {input_.masses[0]}, input_.scenario.agent.maximumAcceleration};
        auto branch =
            SingleNativeCohort::capture(source, ids, input, 0, {16384, interval, 0}, parent);
        const auto actuator = source.actuationObservation();
        requireInputs(actuator.has_value(), "native driver gravity is an observed physical fact");
        const Vec3 offset{0, 0, input_.scenario.agent.radius + input_.scenario.agent.halfHeight};
        NavigationMotionStep sourceStep;
        sourceStep.state.transform.translation = original.positions[0] - offset;
        sourceStep.state.linearVelocity = original.velocities[0];
        const CohortMotionDriverSource closed{sourceStep, actuator->worldGravity, interval};
        NavigationMotionDriverSettings settings;
        settings.predictionSteps = 1;
        settings.horizon = interval;
        NavigationMotionEnvironment environment;
        environment.gravity = actuator->worldGravity;
        const motion_detail::MotionDriverRolloutInput request{
            settings, environment, sourceStep.state, interval};
        const VelocityControlMap map{
            {{input_.desired[0], input_.desired[0] * -1.F, {}, {}, {}, {}, {}}}};
        NavigationMotionControl a, b;
        a.throttle = 1;
        b.brake = 1;
        std::size_t modelWork{}, evaluations{}, reused{};
        const auto rejects = [](auto&& operation) {
            bool refused{};
            try {
                operation();
            } catch (const std::runtime_error&) {
                refused = true;
            }
            requireInputs(refused, "native driver refusal is explicit before reuse/publication");
        };
        {
            PhysicsCohortMotionDriverRollout<1, SingleNativeCohort> rollout{
                *branch, input.desired, map, closed, 0, offset};
            requireInputs(rollout.valid(),
                          "native driver binds the existing Motion rollout contract");
            if (category == 2) {
                auto bad = settings;
                bad.horizon = 2 * interval;
                rejects([&] {
                    static_cast<void>(rollout.immediate(
                        {bad, environment, sourceStep.state, interval}, a, modelWork));
                });
                auto changed = sourceStep.state;
                changed.linearVelocity.x += input_.scale;
                rejects([&] {
                    static_cast<void>(rollout.immediate(
                        {settings, environment, changed, interval}, a, modelWork));
                });
                auto gravity = environment;
                gravity.gravity.x += input_.scale;
                rejects([&] {
                    static_cast<void>(rollout.immediate(
                        {settings, gravity, sourceStep.state, interval}, a, modelWork));
                });
                auto exhausted = std::numeric_limits<std::size_t>::max();
                rejects([&] { static_cast<void>(rollout.immediate(request, a, exhausted)); });
                requireInputs(exhausted == std::numeric_limits<std::size_t>::max(),
                              "integration credit overflow never wraps/refunds");
                rejects([&] { static_cast<void>(rollout.lastFrame()); });
            } else if (category == 3) {
                static_cast<void>(rollout.immediate(request, a, modelWork));
                const auto first = rollout.lastFrame();
                static_cast<void>(rollout.immediate(request, b, modelWork));
                const auto other = rollout.lastFrame();
                static_cast<void>(rollout.immediate(request, a, modelWork));
                requireInputs(samePhysicsCohortFrame(first, rollout.lastFrame())
                                  && !samePhysicsCohortFrame(first, other),
                              "native driver A/B/A uses the same frozen root");
            } else if (category == 4) {
                static_cast<void>(rollout.immediate(request, a, modelWork));
                rejects([&] { static_cast<void>(rollout.immediate(request, b, modelWork)); });
                rejects([&] { static_cast<void>(rollout.immediate(request, a, modelWork)); });
                rejects([&] { static_cast<void>(rollout.lastFrame()); });
                requireInputs(!rollout.valid(),
                              "failed branch cannot reuse its older successful key");
            } else {
                const auto first = rollout.evaluate(request, a, modelWork);
                auto same = a;
                if (category == 1)
                    same.yaw = .5F;
                const auto immediate = rollout.immediate(request, same, modelWork);
                const auto sameState = [](const NavigationMotionState& x,
                                          const NavigationMotionState& y) {
                    return x.transform == y.transform && x.linearVelocity == y.linearVelocity
                           && x.angularVelocity == y.angularVelocity
                           && x.engineSpeedRadians == y.engineSpeedRadians && x.gear == y.gear;
                };
                requireInputs(
                    sameState(first.horizon, immediate.state)
                        && sameState(first.immediate.state, immediate.state),
                    "one-period horizon and identical decoded controls share the actual response");
                if (category == 0) {
                    const auto predicted = rollout.lastFrame();
                    const auto result =
                        branch->applySource(source, 0, PhysicsApplicationPermission::permitted);
                    requireInputs(
                        std::holds_alternative<PhysicsStepResult>(result)
                            && std::get<PhysicsStepResult>(result).succeeded()
                            && samePhysicsCohortFrame(source.sceneFrame(ids), predicted),
                        "native driver candidate applies once through the original source gate");
                }
            }
            evaluations = rollout.evaluationCount();
            reused = rollout.reuseCount();
        }
        const std::array<std::size_t, 5> parents{7, 5, 3, 9, 6}, models{1, 1, 0, 3, 2},
            counts{1, 1, 0, 3, 1}, reuse{1, 1, 0, 0, 0};
        const auto group = static_cast<std::size_t>(category);
        requireInputs(
            parent.used() == parents[group] && modelWork == models[group]
                && evaluations == counts[group] && reused == reuse[group],
            "native driver reports successful evaluations, reuse and all spent attempts exactly");
        const auto updates = scope.counter.calls.load(std::memory_order_relaxed);
        requireInputs(updates == (category == 0 ? 1U : 0U),
                      "native calculation/refusal never advances the source");
        if (category != 0)
            requireInputs(source.currentSource(stamp)
                              && samePhysicsCohortFrame(source.sceneFrame(ids), original),
                          "native driver keeps the captured source unchanged");
        const auto memory = branch->memoryBudget();
        branch.reset();
        requireInputs(memory->used() == 0,
                      "native driver leaves no branch storage after scope release");
        std::cout << "native_cohort_driver category=" << category << " variant=" << variant
                  << " model_work=" << modelWork << " parent_work=" << parent.used()
                  << " evaluations=" << evaluations << " reused=" << reused
                  << " source_updates=" << updates << " released=1\n";
    }
    void nativeServiceAttemptContract(int category, std::size_t variant) {
        ObservedCohortSource scope{terrain_, input_.scenario, input_.starts[0]};
        serviceAttemptContract(
            scope.source, scope.counter, input_.scenario.agent, input_.scale, category, variant);
    }
    void nativeServiceCapabilityContract(int category, std::size_t variant) {
        ObservedCohortSource scope{terrain_, input_.scenario, input_.starts[0]};
        serviceCapabilityContract(
            scope.source, scope.counter, input_.scenario.agent, input_.scale, category, variant);
    }
    void mixedCapabilityContract(int category, std::size_t variant) {
        MixedServiceCapabilityFixture contract{context_,
                                               counter_,
                                               ids_,
                                               input_.masses,
                                               input_.scenario.agent,
                                               input_.scale,
                                               category,
                                               variant};
        contract.probe();
    }
    void unsupportedCapture() {
        const auto quote = joltWorkerRequirements(context_, 0);
        auto memory =
            std::make_shared<RetainedMemoryBudget>(quote.bytes + sizeof(JoltPhysicsBranch) + 16384);
        PhysicsWorkerBudget budget{memory, 1, 0};
        PhysicsBranchWork work{4};
        {
            JoltPhysicsBranch branch{
                prepareJoltWorker(context_, budget, work, 0), 16384, *memory, work};
            requireInputs(branch.capture(context_, 0) == PhysicsBranchFailure::unsupportedSource
                              && work.used() == 2,
                          "legacy branch refuses extra bodies, retaining charged work");
        }
        requireInputs(memory->used() == 0 && budget.usage().instances == 0 && work.used() == 2,
                      "real storage released without refund or hidden source retry");
    }
    void observationContract(int category, std::size_t variant) {
        PhysicsBranchWork work{8};
        auto captured = CapturedScene::capture(
            context_,
            ids_,
            {input_.desired, input_.masses, input_.scenario.agent.maximumAcceleration},
            0,
            work);
        test::cohort_capture::applicationCase(
            *captured, context_, work, category, variant, [&] { return counter_.calls.load(); });
        std::array<JoltBodyObservationBinding, bodyCount> bindings;
        for (std::size_t i = 0; i < bindings.size(); ++i)
            bindings[i] = {ids_[i], input_.masses[i], input_.scenario.agent.maximumAcceleration};
        test::cohort_capture::realCase(context_, bindings, category, variant);
        test::cohort_observation::realCase(context_,
                                           ids_,
                                           input_.masses,
                                           input_.scenario.agent.maximumAcceleration,
                                           category,
                                           variant);
    }
    template <class Consumer>
    void withCapture(Consumer&& consume) {
        const JourneyInputs input{
            input_.desired, input_.masses, input_.scenario.agent.maximumAcceleration};
        SceneJourney journey{input, context_, ids_};
        std::array<Vec3, bodyCount> previous;
        for (std::size_t i = 0; i < ticks / 2; ++i) {
            previous = capturedFrame(context_, ids_).velocities;
            journey.step(static_cast<float>(i) * interval);
        }
        const auto time = static_cast<float>(ticks) * interval / 2;
        PhysicsBranchWork work{8};
        auto capture = CapturedScene::capture(context_, ids_, input, time, work);
        consume(*capture, previous, input, time, work);
    }
    void nativeContract(int category, std::size_t variant) {
        withCapture([&](CapturedScene& capture,
                        const auto& previous,
                        const JourneyInputs& input,
                        float time,
                        PhysicsBranchWork&) {
            test::shared_scene::nativeContract(
                capture, context_, ids_, previous, input, time, input_.scale, category, variant);
        });
    }
    void serviceContract(int category, std::size_t variant) {
        withCapture([&](CapturedScene& capture,
                        const auto& previous,
                        const JourneyInputs& input,
                        float time,
                        PhysicsBranchWork& work) {
            test::shared_scene::serviceContract(capture,
                                                context_,
                                                ids_,
                                                previous,
                                                input,
                                                time,
                                                input_.scale,
                                                category,
                                                variant,
                                                work);
        });
    }
    void fittingContract(int category, std::size_t variant) {
        const auto source = capturedFrame(context_, ids_);
        const auto beforeUpdates = counter_.calls.load(std::memory_order_relaxed);
        const JourneyInputs input{
            input_.desired, input_.masses, input_.scenario.agent.maximumAcceleration};
        const std::size_t limit = category == 2 ? 4 : 32;
        PhysicsBranchWork work{limit};
        auto capture = CapturedScene::capture(context_, ids_, input, 0, work);
        const auto rejects = [](auto&& operation) {
            bool refused{};
            try {
                operation();
            } catch (const std::runtime_error&) {
                refused = true;
            }
            requireInputs(refused, "fitting phase/quota refusal is explicit");
        };
        std::size_t updates{};
        if (category == 1) {
            static_cast<void>(capture->predict());
            const auto spent = work.used();
            rejects([&] { static_cast<void>(capture->evaluate(input.desired)); });
            requireInputs(work.used() == spent,
                          "single prediction cannot silently become a fitting session");
        } else if (category == 2) {
            rejects([&] { static_cast<void>(capture->evaluate(input.desired)); });
            requireInputs(work.used() == limit && !capture->fittingAvailable(),
                          "failed fitting is closed without refunded or enlarged parent credits");
        } else {
            const auto first = test::verifyClosedReplay(
                input.desired,
                std::array<Vec3, bodyCount>{},
                [&](auto desired) { return capture->evaluate(desired); },
                [](const auto& a, const auto& b) { return sameCapturedFrame(a, b); },
                work,
                1,
                category,
                variant);
            requireInputs(sameCapturedFrame(capturedFrame(context_, ids_), source),
                          "joint closed replay never writes its live source");
            if (category == 0)
                test::singleClosedReplayContract(
                    terrain_, input_.scenario, input_.starts[0], input_.desired[0], variant);
            if (category == 4)
                requireInputs(context_.allowSleeping(false), "explicit source mutation after fits");
            const auto applied =
                capture->applySource(context_,
                                     0,
                                     category == 3 ? PhysicsApplicationPermission::denied
                                                   : PhysicsApplicationPermission::permitted);
            if (category == 0) {
                requireInputs(std::holds_alternative<PhysicsStepResult>(applied)
                                  && std::get<PhysicsStepResult>(applied).succeeded()
                                  && sameCapturedFrame(capturedFrame(context_, ids_), first),
                              "only the final selected command is applied once after fitting");
                updates = 1;
            } else if (category == 3) {
                requireInputs(std::get<PhysicsApplicationRefusal>(applied)
                                  == PhysicsApplicationRefusal::permissionDenied,
                              "fitting never grants source application permission");
            } else {
                requireInputs(std::get<PhysicsBranchFailure>(applied)
                                  == PhysicsBranchFailure::staleSource,
                              "fitting never renews an invalidated source");
            }
            const auto spent = work.used();
            rejects([&] { static_cast<void>(capture->evaluate(input.desired)); });
            requireInputs(work.used() == spent, "application attempt closes its fitting session");
        }
        requireInputs(counter_.calls.load(std::memory_order_relaxed) - beforeUpdates == updates,
                      "fitting never introduces an unadmitted live Update");
        if (!updates)
            requireInputs(sameCapturedFrame(capturedFrame(context_, ids_), source),
                          "refused or isolated fitting preserves all live physical facts");
        const auto spent = work.used();
        const auto memory = capture->memoryBudget();
        capture.reset();
        requireInputs(memory->used() == 0 && work.used() == spent,
                      "fitting storage release does not refund operation credits");
        std::cout << "shared_scene_fitting category=" << category << " variant=" << variant
                  << " updates=" << updates << " work=" << spent << '\n';
    }
    JourneyResult groundServiceJourney(const JourneyNavigation& navigation,
                                       const std::array<Vec3, bodyCount>& previous,
                                       float time,
                                       bool turn,
                                       bool reverse,
                                       int category,
                                       std::size_t variant) {
        const auto fault = category == 2   ? JourneyFault::permission
                           : category == 3 ? JourneyFault::source
                                           : JourneyFault::none;
        const auto run = [&]<std::size_t Count>() {
            ServiceJourney<Count> journey{
                context_,
                ids_,
                input_.masses,
                previous,
                time,
                input_.scale,
                turned({0, category == 4 || Count == 3 ? -2.F : 2.F, 0}, turn) * input_.scale,
                fault,
                reverse,
                navigation};
            return completeJourney(journey, category + 5, variant, fault);
        };
        const auto result = category == 0   ? run.template operator()<1>()
                            : category == 1 ? run.template operator()<3>()
                                            : run.template operator()<2>();
        requireInputs(
            result.finish == JourneyFinish::arrived && result.speed == 0,
            "same original Ground journeys must arrive at real rest after native fitting");
        return result;
    }
    void serviceJourney(int category, std::size_t variant, bool ground = false) {
        if (!ground)
            speedPreferenceContract(input_.scale, category, variant);
        const auto navigation =
            ground ? groundJourneyNavigation(input_.scale, input_.scenario.agent, terrain_)
                   : volumeJourneyNavigation(input_.scale, input_.scenario.agent);
        const JourneyInputs input{
            input_.desired, input_.masses, input_.scenario.agent.maximumAcceleration};
        SceneJourney warm{input, context_, ids_};
        auto previous = capturedFrame(context_, ids_).velocities;
        const std::size_t warmSteps = category == 0 && !ground ? 0 : ticks / 2;
        for (std::size_t i = 0; i < warmSteps; ++i) {
            previous = capturedFrame(context_, ids_).velocities;
            warm.step(static_cast<float>(i) * interval);
        }
        const auto before = counter_.calls.load(std::memory_order_relaxed);
        const bool turn = ((variant / 3) & 2U) != 0;
        const bool reverse = ((variant / 3) & 4U) != 0;
        const auto time = static_cast<float>(warmSteps) * interval;
        JourneyResult result;
        if (ground) {
            result =
                groundServiceJourney(navigation, previous, time, turn, reverse, category, variant);
        } else if (category == 0) {
            ServiceJourney<1> journey{context_,
                                      ids_,
                                      input_.masses,
                                      previous,
                                      time,
                                      input_.scale,
                                      turned({0, 4, 0}, turn) * input_.scale,
                                      JourneyFault::none,
                                      reverse,
                                      navigation};
            result = journey.run(category, variant);
        } else if (category == 4) {
            ServiceJourney<2> journey{context_,
                                      ids_,
                                      input_.masses,
                                      previous,
                                      time,
                                      input_.scale,
                                      turned({2, 0, 0}, turn) * input_.scale,
                                      JourneyFault::none,
                                      reverse,
                                      navigation};
            result = journey.run(category, variant);
        } else {
            const auto fault = category == 2   ? JourneyFault::permission
                               : category == 3 ? JourneyFault::source
                                               : JourneyFault::none;
            ServiceJourney<3> journey{context_,
                                      ids_,
                                      input_.masses,
                                      previous,
                                      time,
                                      input_.scale,
                                      Vec3{0, 0, 4} * input_.scale,
                                      fault,
                                      reverse,
                                      navigation};
            result = completeJourney(journey, category, variant, fault);
        }
        requireInputs(
            (result.finish == JourneyFinish::arrived && result.speed == 0)
                || (ground && result.finish == JourneyFinish::nativeRefused
                    && result.velocityRefused),
            "journey arrives at rest or retains its measured Ground velocity-contract refusal");
        requireInputs(counter_.calls.load(std::memory_order_relaxed) - before == result.applied
                          && !counter_.invalid.load(std::memory_order_relaxed),
                      "each published journey step has exactly one actual live solver Update");
    }
    Result run(PhysicsBranchWork& work, std::unique_ptr<CapturedScene>* captured) {
        Result result;
        SceneJourney journey{
            {input_.desired, input_.masses, input_.scenario.agent.maximumAcceleration},
            context_,
            ids_};
        for (std::size_t tick = 0; tick < ticks; ++tick) {
            journey.step(static_cast<float>(tick) * interval);
            journey.sample(result);
            if (captured && tick + 1 == ticks / 2)
                *captured = CapturedScene::capture(
                    context_, ids_, journey.input_, static_cast<float>(tick + 1) * interval, work);
            else if (captured && tick >= ticks / 2)
                (*captured)->record(tick - ticks / 2, context_);
        }
        result.callbacks = counter_.calls.load(std::memory_order_relaxed);
        result.terrainContacts = context_.state.terrainContacts;
        requireInputs(
            result.callbacks == ticks && !counter_.invalid.load(std::memory_order_relaxed),
            "one first/last collision step per production Update, same scene and interval");
        return result;
    }

private:
    const Fixture& input_;
    Terrain terrain_;
    JoltPhysicsContext context_;
    std::array<JPH::BodyID, bodyCount> ids_;
    StepCounter counter_;
    bool listening_{};
};
Result simulate(const Fixture& input,
                bool coupled,
                bool checkCapture,
                PhysicsBranchWork& work,
                std::unique_ptr<CapturedScene>* captured) {
    SharedScene scene{input};
    scene.initialize(coupled);
    if (checkCapture)
        scene.unsupportedCapture();
    return scene.run(work, captured);
}
void pairedCase(int category, std::size_t variant) {
    const auto input = fixture(category, variant);
    PhysicsBranchWork work{ticks / 2 + 4};
    std::unique_ptr<CapturedScene> captured;
    const auto coupled = simulate(input, true, variant == 0, work, &captured);
    // simulate returned: every source body/backend/listener has been destroyed.
    captured->replay();
    const auto bytes = captured->snapshotBytes();
    const auto memory = captured->memoryBudget();
    captured.reset();
    requireInputs(memory->used() == 0 && work.used() == ticks / 2 + 4,
                  "captured bodies/backend/payload released without work refund");
    const auto control = simulate(input, false, false, work, nullptr);
    float difference{};
    for (std::size_t i = 0; i < bodyCount; ++i)
        difference += distance(coupled.positions[i], control.positions[i]);
    requireInputs(
        coupled.contacts > 0 && control.contacts == 0 && difference > .01F * input.scale,
        "shared contact changes the actual response; uncoupled control cannot qualify contacts");
    requireInputs(category != 4 || (coupled.terrainContacts > 0 && control.terrainContacts > 0),
                  "grounded category physically contacts the shared terrain in both controls");
    std::cout << "shared_scene category=" << category << " variant=" << variant
              << " scale=" << input.scale << " contacts=" << coupled.contacts
              << " control_contacts=" << control.contacts << " response_delta=" << difference
              << " min_separation=" << coupled.minimumSeparation
              << " control_min=" << control.minimumSeparation << " updates=" << coupled.callbacks
              << " control_updates=" << control.callbacks
              << " terrain_contacts=" << coupled.terrainContacts << '\n';
    std::cout << "shared_scene_capture category=" << category << " variant=" << variant
              << " bodies=5 frames=" << ticks / 2 << " snapshot_bytes=" << bytes
              << " work=" << work.used() << " metadata_bytes=" << sizeof(CapturedScene)
              << " detached=1 exact=1 initial_exact=1 clock_exercised=1\n";
}
void observationCase(int category, std::size_t variant) {
    const auto input = fixture(category, variant);
    SharedScene scene{input};
    scene.initialize(true);
    scene.observationContract(category, variant);
}
void nativeCase(int category, std::size_t variant) {
    const auto input = fixture(category, variant);
    SharedScene scene{input};
    scene.initialize(true);
    scene.nativeContract(category, variant);
}
void serviceCase(int category, std::size_t variant) {
    const auto input = fixture(category, variant);
    SharedScene scene{input};
    scene.initialize(true);
    scene.serviceContract(category, variant);
}
void journeyCase(int category, std::size_t variant) {
    const auto input = fixture(category, variant);
    SharedScene scene{input};
    scene.initialize(true);
    scene.serviceJourney(category, variant);
}
} // namespace
int main(int argc, char** argv) {
    try {
        requireInputs(argc == 2, "one explicit shared-scene category required");
        const std::string_view value{argv[1]};
        int category{};
        const auto parsed = std::from_chars(value.data(), value.data() + value.size(), category);
        requireInputs(parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size()
                          && category >= 0 && category < 5,
                      "shared-scene category must be between zero and four");
        const JoltPhysicsContext identity;
        test::cohort_observation::run(category, identity.sourceStamp());
        test::cohort_capture::run(category, identity.sourceStamp());
        test::cohort_capture::applicationScript(category, identity.sourceStamp());
        for (std::size_t variant = 0; variant < 24; ++variant) {
            pairedCase(category, variant);
            observationCase(category, variant);
            nativeCase(category, variant);
            serviceCase(category, variant);
            if (variant % 4 == 0) {
                journeyCase(category, variant);
                {
                    const auto groundInput = fixture(4, variant);
                    SharedScene groundScene{groundInput};
                    groundScene.initialize(true);
                    groundScene.serviceJourney(category, variant, true);
                }
                {
                    const auto fitInput = fixture(category, variant);
                    SharedScene fitScene{fitInput};
                    fitScene.initialize(true);
                    fitScene.captureOwnerContract(category, variant);
                    fitScene.nativeBranchContract(category, variant);
                    fitScene.nativeDriverContract(category, variant);
                    fitScene.fittingContract(category, variant);
                    fitScene.nativeServiceAttemptContract(category, variant);
                    fitScene.nativeServiceCapabilityContract(category, variant);
                }
                {
                    const auto mixedInput = fixture(category, variant);
                    SharedScene mixed{mixedInput};
                    mixed.initialize(true);
                    mixed.mixedCapabilityContract(category, variant);
                }
            }
        }
        std::cout << "shared_scene_summary category=" << category
                  << " pairs=24 bodies=3 updates=3072 unsupported_capture=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
