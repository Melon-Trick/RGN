#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <array>
#include <atomic>
#include <charconv>
#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <string_view>
#include <system_error>
#include <variant>

#include "../src/physics/context.h"
#include "../src/physics/jolt_branch.h"
#include "../src/physics/jolt_context.h"
#include "../src/physics/step_preparation.h"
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
    scenario.obstacle.travelDistance = 0;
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
            bodies.SetCollisionGroup(ids_[0], {filter, 1, 0});
            for (const auto i : input_.reverse ? std::array<std::size_t, 2>{2, 1}
                                               : std::array<std::size_t, 2>{1, 2}) {
                const auto start = input_.starts[i];
                settings.mPosition = {start.x, start.z, start.y};
                settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
                settings.mMassPropertiesOverride.mMass = input_.masses[i];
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
    Result run() {
        Result result;
        for (std::size_t tick = 0; tick < ticks; ++tick) {
            step(static_cast<float>(tick) * interval);
            sample(result);
        }
        result.callbacks = counter_.calls.load(std::memory_order_relaxed);
        result.terrainContacts = context_.state.terrainContacts;
        requireInputs(
            result.callbacks == ticks && !counter_.invalid.load(std::memory_order_relaxed),
            "one first/last collision step per production Update, same scene and interval");
        return result;
    }

private:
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
                                     input_.scenario.agent.maximumAcceleration,
                                     input_.masses[i],
                                     interval);
            requireInputs(servo.prepared(), "same pure servo proposes the extra agent force");
            commands[i] = {servo.force, {}, input_.desired[i] != Vec3{}, interval};
        }
        return commands;
    }
    void step(float time) {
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
    const Fixture& input_;
    Terrain terrain_;
    JoltPhysicsContext context_;
    std::array<JPH::BodyID, bodyCount> ids_;
    StepCounter counter_;
    bool listening_{};
};
Result simulate(const Fixture& input, bool coupled, bool checkCapture) {
    SharedScene scene{input};
    scene.initialize(coupled);
    if (checkCapture)
        scene.unsupportedCapture();
    return scene.run();
}
void pairedCase(int category, std::size_t variant) {
    const auto input = fixture(category, variant);
    const auto coupled = simulate(input, true, variant == 0);
    const auto control = simulate(input, false, false);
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
        for (std::size_t variant = 0; variant < 24; ++variant)
            pairedCase(category, variant);
        std::cout << "shared_scene_summary category=" << category
                  << " pairs=24 bodies=3 updates=3072 unsupported_capture=1\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
