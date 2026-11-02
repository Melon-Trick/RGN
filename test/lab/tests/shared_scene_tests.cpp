#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/test_runtime/jolt_runtime.h>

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
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>

#include "../src/physics/application.h"
#include "../src/physics/context.h"
#include "../src/physics/jolt_branch.h"
#include "../src/physics/jolt_context.h"
#include "../src/physics/jolt_scene_capture.h"
#include "../src/physics/observation/capture.h"
#include "../src/physics/observation/cohort.h"
#include "../src/physics/observation/jolt.h"
#include "../src/physics/step_preparation.h"
#include "support/cohort_capture_contract.h"
#include "support/cohort_observation_contract.h"
#include "support/jolt_cohort_observation_contract.h"
#include "support/jolt_context_access.h"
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
constexpr std::size_t bodyCount = 3;
constexpr std::size_t ticks = 64;
constexpr float interval = 1.F / 32;

Vec3 fromJolt(const auto& value) {
    return {static_cast<float>(value.GetX()),
            static_cast<float>(value.GetZ()),
            static_cast<float>(value.GetY())};
}
JPH::Vec3 toJolt(Vec3 value) {
    return {value.x, value.z, value.y};
}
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
// Before-step callback facts only: no body writes, locks, navigation or reentry.
// The owning fixture removes this borrowed listener before destroying it.
struct StepCounter final : JPH::PhysicsStepListener {
    const JPH::PhysicsSystem* expected{};
    std::atomic_size_t calls;
    std::atomic_bool invalid;
    void OnStep(const JPH::PhysicsStepListenerContext& context) override {
        calls.fetch_add(1, std::memory_order_relaxed);
        if (context.mPhysicsSystem != expected || context.mDeltaTime != interval
            || !context.mIsFirstStep || !context.mIsLastStep)
            invalid.store(true, std::memory_order_relaxed);
    }
};
struct Result {
    std::array<Vec3, bodyCount> positions, velocities;
    std::size_t contacts{}, callbacks{}, terrainContacts{};
    float minimumSeparation{std::numeric_limits<float>::max()};
};
struct JourneyInputs {
    std::array<Vec3, bodyCount> desired;
    std::array<float, bodyCount> masses;
    float maximumAcceleration;
};
// The same immediate physical command path drives source and captured worker.
// This fixture adapter owns no body, permission, navigation or additional Update.
struct SceneJourney {
    JourneyInputs input_;
    JoltPhysicsContext& context_;
    const std::array<JPH::BodyID, bodyCount>& ids_;
    std::array<PreparedPhysicsStep, bodyCount> prepare(float time) const {
        std::array<PreparedPhysicsStep, bodyCount> commands;
        const auto primary = context_.actuationObservation();
        requireInputs(primary.has_value(), "primary actuator observed before staging");
        const auto prepared = context_.prepareStep(*primary, input_.desired[0], time, interval);
        const auto* command = std::get_if<PreparedPhysicsStep>(&prepared);
        requireInputs(command != nullptr, "primary command admitted before any staging");
        commands[0] = *command;
        const auto& physics = JoltPhysicsContextTestAccess::backend(context_);
        for (std::size_t i = 1; i < bodyCount; ++i) {
            const JPH::BodyLockRead lock(physics.GetBodyLockInterface(), ids_[i]);
            requireInputs(lock.Succeeded(), "extra actuator observed before staging");
            requireInputs(lock.GetBody().GetMotionProperties()->GetInverseMass()
                              == 1.F / input_.masses[i],
                          "extra body has its requested physical mass");
            const auto servo =
                prepareVelocityServo(fromJolt(lock.GetBody().GetLinearVelocity()),
                                     input_.desired[i],
                                     lock.GetBody().GetMotionProperties()->GetLinearDamping(),
                                     input_.maximumAcceleration,
                                     input_.masses[i],
                                     interval);
            requireInputs(servo.prepared(), "same pure servo proposes the extra agent force");
            commands[i] = {servo.force, {}, input_.desired[i] != Vec3{}, interval};
        }
        return commands;
    }
    PhysicsStepResult step(float time) {
        const auto commands = prepare(time);
        JoltPhysicsContextTestAccess::editBackend(context_, [&](JPH::PhysicsSystem& physics) {
            auto& bodies = physics.GetBodyInterface();
            for (std::size_t i = 1; i < bodyCount; ++i)
                bodies.AddForce(ids_[i],
                                toJolt(commands[i].force),
                                commands[i].activate ? JPH::EActivation::Activate
                                                     : JPH::EActivation::DontActivate);
        });
        const auto receipt = context_.applyStep(commands[0]);
        requireInputs(
            receipt.succeeded() && receipt.observation.finite()
                && receipt.elapsedSeconds == static_cast<double>(interval),
            "production primary step advances all staged bodies once and returns actual facts");
        return receipt;
    }
    void sample(Result& result) const {
        const auto& physics = JoltPhysicsContextTestAccess::backend(context_);
        const auto& bodies = physics.GetBodyInterface();
        for (std::size_t i = 0; i < bodyCount; ++i) {
            result.positions[i] = fromJolt(bodies.GetPosition(ids_[i]));
            result.velocities[i] = fromJolt(bodies.GetLinearVelocity(ids_[i]));
            requireInputs(result.positions[i].finite() && result.velocities[i].finite(),
                          "all physical observations finite after joined Update");
            for (std::size_t j = 0; j < i; ++j) {
                result.contacts += physics.WereBodiesInContact(ids_[i], ids_[j]) ? 1U : 0U;
                const auto separation = distance(result.positions[i], result.positions[j]);
                if (separation < result.minimumSeparation)
                    result.minimumSeparation = separation;
            }
        }
    }
};
using CapturedFrame = test::cohort_observation::CapturedFrame<bodyCount>;
using test::cohort_observation::capturedFrame;
using test::cohort_observation::sameCapturedFrame;
// Test owner of the same body/state adapter used by JoltPhysicsBranch. A real
// reservation precedes metadata/payload/worker allocation. No source reference
// escapes capture; inputs, IDs, sidecars and comparison frames are owned values.
class CapturedScene final {
public:
    static std::unique_ptr<CapturedScene> capture(const JoltPhysicsContext& source,
                                                  const std::array<JPH::BodyID, bodyCount>& agents,
                                                  JourneyInputs input,
                                                  float sourceTime,
                                                  PhysicsBranchWork& work) {
        requireInputs(work.admit(), "captured owner attempt charged before allocation");
        const auto demand = joltWorkerRequirements(source, 0);
        auto memory =
            std::make_shared<RetainedMemoryBudget>(demand.bytes + sizeof(CapturedScene) + capacity);
        PhysicsWorkerBudget workers{memory, 1, 0};
        auto storage = memory->tryReserve(sizeof(CapturedScene) + capacity);
        requireInputs(storage.has_value(), "shared capture metadata/payload pre-admitted");
        auto worker = prepareJoltWorker(source, workers, work, 0);
        auto result = std::unique_ptr<CapturedScene>(
            new CapturedScene{std::move(memory), std::move(*storage), std::move(worker), work});
        result->captureSource(source, agents, input, sourceTime);
        return result;
    }
    ~CapturedScene() {
        JoltPhysicsContextTestAccess::editBackend(*worker_, [&](JPH::PhysicsSystem& physics) {
            if (listening_)
                physics.RemoveStepListener(&counter_);
            auto& bodies = physics.GetBodyInterface();
            for (const auto id : created_)
                if (!id.IsInvalid()) {
                    bodies.RemoveBody(id);
                    bodies.DestroyBody(id);
                }
        });
        JoltPhysicsContextTestAccess::installCapturedRoles(*worker_, {}, {});
    }
    CapturedScene(const CapturedScene&) = delete;
    CapturedScene& operator=(const CapturedScene&) = delete;
    CapturedScene(CapturedScene&&) = delete;
    CapturedScene& operator=(CapturedScene&&) = delete;
    void record(std::size_t index, const JoltPhysicsContext& source) {
        requireInputs(index < expected_.size(), "bounded source comparison frame");
        expected_[index] = capturedFrame(source, agents_);
    }
    void replay() {
        requireInputs(!invoked_, "closed worker has one explicit replay operation");
        invoked_ = true;
        requireInputs(work_.admit(), "restore charged before worker writes");
        JoltPhysicsContextTestAccess::editBackend(*worker_, [&](JPH::PhysicsSystem& physics) {
            for (std::size_t i = 0; i < bodies_.size(); ++i)
                requireInputs(createCapturedJoltBody(physics, bodies_[i], created_[i]),
                              "owned body settings/IDs restored into the admitted empty worker");
            physics.OptimizeBroadPhase();
            requireInputs(restoreJoltSceneState(physics, {snapshot_.get(), snapshotBytes_}),
                          "whole source solver/contact state restored from bounded bytes");
            counter_.expected = &physics;
            physics.AddStepListener(&counter_);
            listening_ = true;
        });
        JoltPhysicsContextTestAccess::installCapturedRoles(*worker_, roles_, observation_);
        requireInputs(sameCapturedFrame(capturedFrame(*worker_, agents_), initial_),
                      "complete captured observation and contact pairs restored before any Update");
        SceneJourney journey{input_, *worker_, agents_};
        for (std::size_t i = 0; i < expected_.size(); ++i) {
            requireInputs(work_.admit(), "each detached step charged before physical work");
            journey.step(sourceTime_ + static_cast<float>(i) * interval);
            const auto actual = capturedFrame(*worker_, agents_);
            const auto& expected = expected_[i];
            requireInputs(
                sameCapturedFrame(actual, expected),
                "detached replay retains all agent observations/contact pairs and primary sidecars "
                "exactly");
        }
        requireInputs(counter_.calls.load(std::memory_order_relaxed) == expected_.size()
                          && !counter_.invalid.load(std::memory_order_relaxed),
                      "one real worker Update per detached frame, no hidden retry");
    }
    [[nodiscard]] std::size_t snapshotBytes() const noexcept {
        return snapshotBytes_;
    }
    [[nodiscard]] std::shared_ptr<const RetainedMemoryBudget> memoryBudget() const {
        return memory_;
    }
    [[nodiscard]] PhysicsApplicationResult<PhysicsStepResult>
    applySource(JoltPhysicsContext& source, float time, PhysicsApplicationPermission permission) {
        // Owned bindings/commands stay immutable; every participating backend
        // body is revalidated before SceneJourney stages any physical force.
        return applyPhysicsAttempt(
            applicationConsumed_,
            work_,
            permission,
            [&] {
                return validatePhysicsCohort(JoltCohortObservationSource{source, bindings_},
                                             time,
                                             captured_,
                                             observations_,
                                             work_);
            },
            [&] { return SceneJourney{input_, source, agents_}.step(time); });
    }

private:
    static constexpr std::size_t capacity = 16384;
    CapturedScene(std::shared_ptr<RetainedMemoryBudget> memory,
                  RetainedMemoryBudget::Reservation storage,
                  std::unique_ptr<JoltPhysicsContext> worker,
                  PhysicsBranchWork& work)
        : work_(work), memory_(std::move(memory)), storage_(std::move(storage)),
          worker_(std::move(worker)), snapshot_(std::make_unique<std::byte[]>(capacity)) {}
    void captureSource(const JoltPhysicsContext& source,
                       const std::array<JPH::BodyID, bodyCount>& agents,
                       JourneyInputs input,
                       float sourceTime) {
        for (std::size_t i = 0; i < bindings_.size(); ++i)
            bindings_[i] = {agents[i], input.masses[i], input.maximumAcceleration};
        test::cohort_observation::order(bindings_);
        captured_ = preparePhysicsCohortCapture(
            JoltCohortObservationSource{source, bindings_}, sourceTime, observations_, work_, [&] {
                saveSource(source, agents, input, sourceTime);
                return PhysicsBranchFailure::none;
            });
        requireInputs(captured_.captured() && captured_.bodies == agents.size(),
                      "closed snapshot certified against one unchanged physical read-set");
    }
    void saveSource(const JoltPhysicsContext& source,
                    const std::array<JPH::BodyID, bodyCount>& agents,
                    JourneyInputs input,
                    float sourceTime) {
        requireInputs(std::isfinite(sourceTime),
                      "source clock captured as an explicit finite fact");
        const auto& physics = JoltPhysicsContextTestAccess::backend(source);
        const auto& worker = JoltPhysicsContextTestAccess::backend(*worker_);
        roles_ = JoltPhysicsContextTestAccess::roles(source);
        const std::array ids{roles_[0], roles_[1], roles_[2], agents[1], agents[2]};
        requireInputs(
            physics.GetNumBodies() == ids.size() && physics.GetConstraints().empty(),
            "complete known source topology captured, with no omitted bodies/constraints");
        const auto stamp = source.sourceStamp();
        for (std::size_t i = 0; i < ids.size(); ++i) {
            const auto motion = i == 0   ? JPH::EMotionType::Static
                                : i == 2 ? JPH::EMotionType::Kinematic
                                         : JPH::EMotionType::Dynamic;
            const auto mass = input.masses[i < 3 ? 0 : i - 2];
            requireInputs(
                captureJoltBody(physics, {ids[i], motion, mass}, worker.GetMaxBodies(), bodies_[i]),
                "same body capture contract used by the legacy branch");
        }
        const auto saved = captureJoltSceneState(physics, {snapshot_.get(), capacity});
        requireInputs(saved.has_value() && source.currentSource(stamp),
                      "bounded complete snapshot retains the unchanged source epoch");
        snapshotBytes_ = *saved;
        agents_ = agents;
        input_ = input;
        sourceTime_ = sourceTime;
        observation_ = source.state;
        initial_ = capturedFrame(source, agents);
    }
    test_runtime::JoltRuntimeLease runtime_;
    PhysicsBranchWork& work_;
    std::shared_ptr<RetainedMemoryBudget> memory_;
    RetainedMemoryBudget::Reservation storage_;
    std::unique_ptr<JoltPhysicsContext> worker_;
    std::array<CapturedJoltBody, 5> bodies_;
    std::array<JPH::BodyID, 5> created_;
    std::array<JPH::BodyID, 3> roles_, agents_;
    std::array<CapturedFrame, ticks / 2> expected_;
    CapturedFrame initial_;
    PhysicsCohortObservation captured_;
    std::array<PhysicsBodyObservation, bodyCount> observations_;
    std::array<JoltBodyObservationBinding, bodyCount> bindings_;
    std::unique_ptr<std::byte[]> snapshot_;
    std::size_t snapshotBytes_{};
    PhysicsState observation_;
    JourneyInputs input_;
    float sourceTime_{};
    StepCounter counter_;
    bool listening_{}, invoked_{}, applicationConsumed_{};
};

// Test-only host fixture, not a second navigation/World implementation. It owns
// two additional physical bodies in the real Context's scene, stages their
// existing pure servo proposals, then calls the production primary applyStep.
// No native collective candidate or contact certificate is fabricated here.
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
        }
        std::cout << "shared_scene_summary category=" << category
                  << " pairs=24 bodies=3 updates=3072 unsupported_capture=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
