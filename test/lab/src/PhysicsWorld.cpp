#include <BeyondTheStars/TestLab/PhysicsWorld.h>

#include <BeyondTheStars/TestLab/Terrain.h>

#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <thread>

namespace beyond_the_stars::test_lab {
namespace {

constexpr float pi = 3.14159265358979323846F;

namespace object_layers {
constexpr JPH::ObjectLayer stationary = 0;
constexpr JPH::ObjectLayer moving = 1;
constexpr JPH::ObjectLayer count = 2;
} // namespace object_layers

namespace broad_phase_layers {
constexpr JPH::BroadPhaseLayer stationary{0};
constexpr JPH::BroadPhaseLayer moving{1};
constexpr JPH::uint count = 2;
} // namespace broad_phase_layers

class BroadPhaseLayerMap final : public JPH::BroadPhaseLayerInterface {
public:
    BroadPhaseLayerMap() {
        mapping_[object_layers::stationary] = broad_phase_layers::stationary;
        mapping_[object_layers::moving] = broad_phase_layers::moving;
    }

    [[nodiscard]] JPH::uint GetNumBroadPhaseLayers() const override {
        return broad_phase_layers::count;
    }

    [[nodiscard]] JPH::BroadPhaseLayer GetBroadPhaseLayer(
        JPH::ObjectLayer layer) const override {
        JPH_ASSERT(layer < object_layers::count);
        return mapping_[layer];
    }

private:
    JPH::BroadPhaseLayer mapping_[object_layers::count];
};

class ObjectPairFilter final : public JPH::ObjectLayerPairFilter {
public:
    [[nodiscard]] bool ShouldCollide(
        JPH::ObjectLayer first, JPH::ObjectLayer second) const override {
        if (first == object_layers::stationary) {
            return second == object_layers::moving;
        }
        return first == object_layers::moving;
    }
};

class ObjectBroadPhaseFilter final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    [[nodiscard]] bool ShouldCollide(
        JPH::ObjectLayer objectLayer,
        JPH::BroadPhaseLayer broadPhaseLayer) const override {
        if (objectLayer == object_layers::stationary) {
            return broadPhaseLayer == broad_phase_layers::moving;
        }
        return objectLayer == object_layers::moving;
    }
};

[[nodiscard]] JPH::RVec3 toPhysics(Vec3 value) noexcept {
    return {value.x, value.z, value.y};
}

[[nodiscard]] Vec3 fromPhysics(JPH::RVec3Arg value) noexcept {
    return {
        static_cast<float>(value.GetX()),
        static_cast<float>(value.GetZ()),
        static_cast<float>(value.GetY())};
}

[[nodiscard]] Vec3 obstaclePosition(
    const Terrain& terrain, const Scenario& scenario, float time) noexcept {
    const auto axis = scenario.obstacle.travelAxis.normalized();
    const auto phase = 2.0F * pi * time / scenario.obstacle.periodSeconds;
    auto position = scenario.obstacle.center +
        axis * (std::sin(phase) * scenario.obstacle.travelDistance);
    position.z = terrain.height(position.x, position.y) +
        scenario.obstacle.halfExtents.z;
    return position;
}

} // namespace

struct PhysicsWorld::Implementation final : JPH::ContactListener {
    static constexpr std::uint64_t agentTag = 1;
    static constexpr std::uint64_t obstacleTag = 2;

    BroadPhaseLayerMap broadPhaseLayerMap;
    ObjectPairFilter objectPairFilter;
    ObjectBroadPhaseFilter objectBroadPhaseFilter;
    std::unique_ptr<JPH::TempAllocatorImpl> allocator;
    std::unique_ptr<JPH::JobSystemThreadPool> jobs;
    JPH::PhysicsSystem physics;
    JPH::BodyID terrainBody;
    JPH::BodyID agentBody;
    JPH::BodyID obstacleBody;
    const Terrain* terrain{};
    const Scenario* scenario{};
    PhysicsState state;
    std::atomic_size_t obstacleContacts{};
    std::string error;
    bool registered{};
    bool initialized{};

    Implementation() {
        JPH::RegisterDefaultAllocator();
        if (JPH::Factory::sInstance == nullptr) {
            JPH::Factory::sInstance = new JPH::Factory();
            JPH::RegisterTypes();
            registered = true;
        }
    }

    ~Implementation() override {
        if (initialized) {
            auto& bodies = physics.GetBodyInterface();
            for (const auto body : {agentBody, obstacleBody, terrainBody}) {
                if (!body.IsInvalid()) {
                    bodies.RemoveBody(body);
                    bodies.DestroyBody(body);
                }
            }
        }
        if (registered) {
            JPH::UnregisterTypes();
            delete JPH::Factory::sInstance;
            JPH::Factory::sInstance = nullptr;
        }
    }

    void OnContactAdded(
        const JPH::Body& first, const JPH::Body& second,
        const JPH::ContactManifold&, JPH::ContactSettings&) override {
        const auto firstTag = first.GetUserData();
        const auto secondTag = second.GetUserData();
        if ((firstTag == agentTag && secondTag == obstacleTag) ||
            (firstTag == obstacleTag && secondTag == agentTag)) {
            obstacleContacts.fetch_add(1, std::memory_order_relaxed);
        }
    }
};

bool PhysicsState::finite() const noexcept {
    return position.finite() && velocity.finite() && obstaclePosition.finite();
}

PhysicsWorld::PhysicsWorld()
    : implementation_(std::make_unique<Implementation>()) {}

PhysicsWorld::~PhysicsWorld() = default;
PhysicsWorld::PhysicsWorld(PhysicsWorld&&) noexcept = default;
PhysicsWorld& PhysicsWorld::operator=(PhysicsWorld&&) noexcept = default;

bool PhysicsWorld::initialize(
    const Terrain& terrain, const Scenario& scenario, Vec3 start) {
    auto& implementation = *implementation_;
    if (!terrain.valid() || !scenario.valid() || !start.finite()) {
        implementation.error = "invalid physics-world inputs";
        return false;
    }

    implementation.terrain = &terrain;
    implementation.scenario = &scenario;
    implementation.allocator =
        std::make_unique<JPH::TempAllocatorImpl>(16U * 1024U * 1024U);
    const auto hardwareThreads = std::thread::hardware_concurrency();
    const auto workerThreads = static_cast<int>(
        hardwareThreads > 1U ? hardwareThreads - 1U : 1U);
    implementation.jobs = std::make_unique<JPH::JobSystemThreadPool>(
        JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, workerThreads);
    implementation.physics.Init(
        1024, 0, 2048, 2048,
        implementation.broadPhaseLayerMap,
        implementation.objectBroadPhaseFilter,
        implementation.objectPairFilter);
    implementation.physics.SetContactListener(&implementation);
    implementation.physics.SetGravity({0.0F, -9.81F, 0.0F});
    implementation.initialized = true;

    auto& bodies = implementation.physics.GetBodyInterface();
    const auto extent = terrain.extent();
    JPH::HeightFieldShapeSettings heightField(
        terrain.samples().data(),
        {-0.5F * extent, 0.0F, -0.5F * extent},
        {terrain.cellSize(), 1.0F, terrain.cellSize()},
        static_cast<JPH::uint>(terrain.resolution()));
    const auto heightResult = heightField.Create();
    if (heightResult.HasError()) {
        implementation.error = heightResult.GetError();
        return false;
    }
    const JPH::BodyCreationSettings terrainSettings(
        heightResult.Get(), JPH::RVec3::sZero(), JPH::Quat::sIdentity(),
        JPH::EMotionType::Static, object_layers::stationary);
    implementation.terrainBody = bodies.CreateAndAddBody(
        terrainSettings, JPH::EActivation::DontActivate);
    if (implementation.terrainBody.IsInvalid()) {
        implementation.error = "Jolt rejected the terrain body";
        return false;
    }

    const JPH::RefConst<JPH::Shape> capsule = new JPH::CapsuleShape(
        scenario.agent.halfHeight, scenario.agent.radius);
    JPH::BodyCreationSettings agentSettings(
        capsule, toPhysics(start), JPH::Quat::sIdentity(),
        JPH::EMotionType::Dynamic, object_layers::moving);
    agentSettings.mUserData = Implementation::agentTag;
    agentSettings.mAllowedDOFs = JPH::EAllowedDOFs::TranslationX |
        JPH::EAllowedDOFs::TranslationY | JPH::EAllowedDOFs::TranslationZ;
    agentSettings.mOverrideMassProperties =
        JPH::EOverrideMassProperties::CalculateInertia;
    agentSettings.mMassPropertiesOverride.mMass = scenario.agent.mass;
    // The capsule is driven by a velocity servo. Surface friction would create
    // an unmodelled static-friction dead zone at low controller outputs; ground
    // traction belongs in an explicit motion model, not in this neutral oracle.
    agentSettings.mFriction = 0.0F;
    agentSettings.mLinearDamping = 0.2F;
    agentSettings.mAllowSleeping = false;
    agentSettings.mMotionQuality = JPH::EMotionQuality::LinearCast;
    agentSettings.mGravityFactor = scenario.agent.gravityFactor;
    implementation.agentBody = bodies.CreateAndAddBody(
        agentSettings, JPH::EActivation::Activate);
    if (implementation.agentBody.IsInvalid()) {
        implementation.error = "Jolt rejected the agent body";
        return false;
    }

    const auto obstacleStart = obstaclePosition(terrain, scenario, 0.0F);
    const auto halfExtents = scenario.obstacle.halfExtents;
    const JPH::RefConst<JPH::Shape> box = new JPH::BoxShape(
        {halfExtents.x, halfExtents.z, halfExtents.y});
    JPH::BodyCreationSettings obstacleSettings(
        box, toPhysics(obstacleStart), JPH::Quat::sIdentity(),
        JPH::EMotionType::Kinematic, object_layers::moving);
    obstacleSettings.mUserData = Implementation::obstacleTag;
    obstacleSettings.mFriction = 0.4F;
    implementation.obstacleBody = bodies.CreateAndAddBody(
        obstacleSettings, JPH::EActivation::Activate);
    if (implementation.obstacleBody.IsInvalid()) {
        implementation.error = "Jolt rejected the moving obstacle body";
        return false;
    }

    implementation.physics.OptimizeBroadPhase();
    implementation.state.position = start;
    implementation.state.obstaclePosition = obstacleStart;
    return true;
}

bool PhysicsWorld::step(
    Vec3 desiredVelocity, float simulationTime, float deltaTime) {
    auto& implementation = *implementation_;
    if (!implementation.initialized || !desiredVelocity.finite() ||
        !std::isfinite(simulationTime) || !std::isfinite(deltaTime) ||
        deltaTime <= 0.0F) {
        implementation.error = "invalid physics step";
        return false;
    }

    auto& bodies = implementation.physics.GetBodyInterface();
    const auto movingObstacle = obstaclePosition(
        *implementation.terrain, *implementation.scenario,
        simulationTime + deltaTime);
    bodies.MoveKinematic(
        implementation.obstacleBody, toPhysics(movingObstacle),
        JPH::Quat::sIdentity(), deltaTime);

    const auto currentVelocity = fromPhysics(
        bodies.GetLinearVelocity(implementation.agentBody));
    auto velocityDelta = desiredVelocity - currentVelocity;
    const auto maximumDelta =
        implementation.scenario->agent.maximumAcceleration * deltaTime;
    const auto deltaLength = velocityDelta.length();
    if (deltaLength > maximumDelta && deltaLength > 0.0F) {
        velocityDelta *= maximumDelta / deltaLength;
    }
    const auto force = velocityDelta *
        (implementation.scenario->agent.mass / deltaTime);
    bodies.AddForce(implementation.agentBody, JPH::Vec3{
        force.x, force.z, force.y});

    const auto updateError = implementation.physics.Update(
        deltaTime, 1, implementation.allocator.get(),
        implementation.jobs.get());
    if (updateError != JPH::EPhysicsUpdateError::None) {
        implementation.error = "Jolt reported a physics update error";
        return false;
    }

    implementation.state.position = fromPhysics(
        bodies.GetPosition(implementation.agentBody));
    implementation.state.velocity = fromPhysics(
        bodies.GetLinearVelocity(implementation.agentBody));
    implementation.state.obstaclePosition = movingObstacle;
    implementation.state.obstacleContacts =
        implementation.obstacleContacts.load(std::memory_order_relaxed);
    return implementation.state.finite();
}

PhysicsState PhysicsWorld::state() const noexcept {
    return implementation_->state;
}

const std::string& PhysicsWorld::error() const noexcept {
    return implementation_->error;
}

} // namespace beyond_the_stars::test_lab
