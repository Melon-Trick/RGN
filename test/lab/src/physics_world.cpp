#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>

// Jolt requires its prelude before every narrower Jolt header.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on

#include <Jolt/Core/Core.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/IssueReporting.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/Memory.h>
#include <Jolt/Core/Reference.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Geometry/Triangle.h>
#include <Jolt/Math/Quat.h>
#include <Jolt/Math/Real.h>
#include <Jolt/Physics/Body/AllowedDOFs.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/Body/MotionQuality.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/RegisterTypes.h>

namespace rgn::test_lab {
namespace {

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

    [[nodiscard]] JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override {
        JPH_ASSERT(layer < object_layers::count);
        if (layer >= object_layers::count)
            return broad_phase_layers::stationary;
        return mapping_[layer];
    }

private:
    JPH::BroadPhaseLayer mapping_[object_layers::count];
};

class ObjectPairFilter final : public JPH::ObjectLayerPairFilter {
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer first,
                                     JPH::ObjectLayer second) const override {
        if (first == object_layers::stationary) {
            return second == object_layers::moving;
        }
        return first == object_layers::moving;
    }
};

class ObjectBroadPhaseFilter final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer objectLayer,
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
    return {static_cast<float>(value.GetX()),
            static_cast<float>(value.GetZ()),
            static_cast<float>(value.GetY())};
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
    std::atomic_size_t obstacleContacts;
    std::atomic_size_t terrainContacts;
    std::string error;
    bool registered{};
    bool initialized{};

    // Only the serialized world owner calls this after initialization or after
    // Update has joined its jobs and released its locks. Capture actual bodies,
    // never the commanded kinematic target. A failed update may already have
    // advanced them; observation is not a collision certificate or rollback.
    void observe() {
        auto& bodies = physics.GetBodyInterface();
        PhysicsState observed;
        observed.position = fromPhysics(bodies.GetPosition(agentBody));
        observed.velocity = fromPhysics(bodies.GetLinearVelocity(agentBody));
        observed.active = bodies.IsActive(agentBody);
        observed.obstaclePosition = fromPhysics(bodies.GetPosition(obstacleBody));
        observed.obstacleContacts = obstacleContacts.load(std::memory_order_relaxed);
        observed.terrainContacts = terrainContacts.load(std::memory_order_relaxed);
        state = observed;
    }

    Implementation() {
        JPH::RegisterDefaultAllocator();
        if (JPH::Factory::sInstance == nullptr) {
            JPH::Factory::sInstance = new JPH::Factory();
            JPH::RegisterTypes();
            registered = true;
        }
    }

    Implementation(const Implementation&) = delete;
    Implementation& operator=(const Implementation&) = delete;
    Implementation(Implementation&&) = delete;
    Implementation& operator=(Implementation&&) = delete;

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

    void OnContactAdded(const JPH::Body& first,
                        const JPH::Body& second,
                        const JPH::ContactManifold&,
                        JPH::ContactSettings&) override {
        const auto firstTag = first.GetUserData();
        const auto secondTag = second.GetUserData();
        if ((firstTag == agentTag && secondTag == obstacleTag)
            || (firstTag == obstacleTag && secondTag == agentTag)) {
            obstacleContacts.fetch_add(1, std::memory_order_relaxed);
        }
        if ((first.GetID() == agentBody && second.GetID() == terrainBody)
            || (first.GetID() == terrainBody && second.GetID() == agentBody)) {
            terrainContacts.fetch_add(1, std::memory_order_relaxed);
        }
    }
};

bool PhysicsState::finite() const noexcept {
    return position.finite() && velocity.finite() && obstaclePosition.finite();
}

PhysicsWorld::PhysicsWorld() : implementation_(std::make_unique<Implementation>()) {}

PhysicsWorld::~PhysicsWorld() = default;
PhysicsWorld::PhysicsWorld(PhysicsWorld&&) noexcept = default;
PhysicsWorld& PhysicsWorld::operator=(PhysicsWorld&&) noexcept = default;

bool PhysicsWorld::initialize(const Terrain& terrain, const Scenario& scenario, Vec3 start) {
    auto& implementation = *implementation_;
    if (!terrain.valid() || !scenario.valid() || !start.finite()) {
        implementation.error = "invalid physics-world inputs";
        return false;
    }

    // The public scenario permits a zero cylindrical half-height. Jolt's direct
    // CapsuleShape constructor requires a positive one; its settings factory owns
    // the valid compact-body conversion to a sphere. Retain its checked result
    // before touching the current world, instead of constructing a degenerate
    // capsule or duplicating the backend's shape selection here.
    const JPH::CapsuleShapeSettings agentShapeSettings(scenario.agent.halfHeight,
                                                       scenario.agent.radius);
    const auto agentShape = agentShapeSettings.Create();
    if (agentShape.HasError()) {
        implementation.error = agentShape.GetError();
        return false;
    }

    implementation.terrain = &terrain;
    implementation.scenario = &scenario;
    implementation.allocator = std::make_unique<JPH::TempAllocatorImpl>(16U * 1024U * 1024U);
    const auto hardwareThreads = std::thread::hardware_concurrency();
    const auto workerThreads = static_cast<int>(hardwareThreads > 1U ? hardwareThreads - 1U : 1U);
    implementation.jobs = std::make_unique<JPH::JobSystemThreadPool>(
        JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, workerThreads);
    implementation.physics.Init(1024,
                                0,
                                2048,
                                2048,
                                implementation.broadPhaseLayerMap,
                                implementation.objectBroadPhaseFilter,
                                implementation.objectPairFilter);
    implementation.physics.SetContactListener(&implementation);
    implementation.physics.SetGravity({0.0F, -9.81F, 0.0F});
    implementation.initialized = true;

    auto& bodies = implementation.physics.GetBodyInterface();
    JPH::TriangleList physicsTriangles;
    physicsTriangles.reserve(terrain.geometry().triangles().size());
    for (const auto& triangle : terrain.geometry().triangles()) {
        const auto point = [](Vec3 value) { return JPH::Vec3{value.x, value.z, value.y}; };
        // Swapping navigation Y/Z changes handedness, so reverse each
        // triangle to preserve its outward-facing normal in Jolt.
        physicsTriangles.emplace_back(point(triangle.a), point(triangle.c), point(triangle.b));
    }
    JPH::MeshShapeSettings terrainMesh(physicsTriangles);
    const auto meshResult = terrainMesh.Create();
    if (meshResult.HasError()) {
        implementation.error = meshResult.GetError();
        return false;
    }
    const JPH::BodyCreationSettings terrainSettings(meshResult.Get(),
                                                    JPH::RVec3::sZero(),
                                                    JPH::Quat::sIdentity(),
                                                    JPH::EMotionType::Static,
                                                    object_layers::stationary);
    implementation.terrainBody =
        bodies.CreateAndAddBody(terrainSettings, JPH::EActivation::DontActivate);
    if (implementation.terrainBody.IsInvalid()) {
        implementation.error = "Jolt rejected the terrain body";
        return false;
    }

    JPH::BodyCreationSettings agentSettings(agentShape.Get(),
                                            toPhysics(start),
                                            JPH::Quat::sIdentity(),
                                            JPH::EMotionType::Dynamic,
                                            object_layers::moving);
    agentSettings.mUserData = Implementation::agentTag;
    constexpr auto translationBits = static_cast<JPH::uint8>(JPH::EAllowedDOFs::TranslationX)
                                     | static_cast<JPH::uint8>(JPH::EAllowedDOFs::TranslationY)
                                     | static_cast<JPH::uint8>(JPH::EAllowedDOFs::TranslationZ);
    // Jolt intentionally models this enum as a bit mask although not every combination is an
    // enumerator. The conversion is its documented representation-level API.
    // NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
    agentSettings.mAllowedDOFs = static_cast<JPH::EAllowedDOFs>(translationBits);
    agentSettings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
    agentSettings.mMassPropertiesOverride.mMass = scenario.agent.mass;
    // The capsule is driven by a velocity servo. Surface friction would create
    // an unmodelled static-friction dead zone at low controller outputs; ground
    // traction belongs in an explicit motion model, not in this neutral oracle.
    agentSettings.mFriction = 0.0F;
    agentSettings.mLinearDamping = 0.2F;
    agentSettings.mAllowSleeping = false;
    agentSettings.mMotionQuality = JPH::EMotionQuality::LinearCast;
    agentSettings.mGravityFactor = scenario.agent.gravityFactor;
    implementation.agentBody = bodies.CreateAndAddBody(agentSettings, JPH::EActivation::Activate);
    if (implementation.agentBody.IsInvalid()) {
        implementation.error = "Jolt rejected the agent body";
        return false;
    }

    const auto obstacleStart = sampleObstaclePosition(terrain, scenario.obstacle, 0.0F);
    const auto halfExtents = scenario.obstacle.halfExtents;
    const JPH::RefConst<JPH::Shape> box =
        new JPH::BoxShape({halfExtents.x, halfExtents.z, halfExtents.y});
    JPH::BodyCreationSettings obstacleSettings(box,
                                               toPhysics(obstacleStart),
                                               JPH::Quat::sIdentity(),
                                               JPH::EMotionType::Kinematic,
                                               object_layers::moving);
    obstacleSettings.mUserData = Implementation::obstacleTag;
    obstacleSettings.mFriction = 0.4F;
    implementation.obstacleBody =
        bodies.CreateAndAddBody(obstacleSettings, JPH::EActivation::Activate);
    if (implementation.obstacleBody.IsInvalid()) {
        implementation.error = "Jolt rejected the moving obstacle body";
        return false;
    }

    implementation.physics.OptimizeBroadPhase();
    implementation.observe();
    return true;
}

bool PhysicsWorld::allowSleeping(bool allowed) {
    auto& implementation = *implementation_;
    if (!implementation.initialized || implementation.agentBody.IsInvalid()) {
        implementation.error = "sleep permission requires an initialized agent body";
        return false;
    }
    const JPH::BodyLockWrite lock(implementation.physics.GetBodyLockInterface(),
                                  implementation.agentBody);
    if (!lock.Succeeded()) {
        implementation.error = "cannot acquire the agent body for sleep permission";
        return false;
    }
    lock.GetBody().SetAllowSleeping(allowed);
    return true;
}

bool PhysicsWorld::step(Vec3 desiredVelocity, float simulationTime, float deltaTime) {
    return stepWithReceipt(desiredVelocity, simulationTime, deltaTime).succeeded();
}

PhysicsStepResult PhysicsWorld::stepWithReceipt(Vec3 desiredVelocity, float simulationTime, float deltaTime) {
    auto& implementation = *implementation_;
    const auto reject = [&](PhysicsStepFailure failure, const char* message) {
        implementation.error = message;
        return PhysicsStepResult{PhysicsStepPhase::rejected, failure, implementation.state, 0, 0};
    };
    if (!implementation.initialized || !desiredVelocity.finite() || !std::isfinite(simulationTime)
        || !std::isfinite(deltaTime) || deltaTime <= 0.0F) {
        return reject(PhysicsStepFailure::invalidRequest, "invalid physics step");
    }

    auto& bodies = implementation.physics.GetBodyInterface();
    Vec3 currentVelocity;
    float damping{};
    {
        const JPH::BodyLockRead lock(implementation.physics.GetBodyLockInterface(),
                                     implementation.agentBody);
        if (!lock.Succeeded()) {
            return reject(PhysicsStepFailure::unavailableBody, "cannot observe the agent velocity servo");
        }
        currentVelocity = fromPhysics(lock.GetBody().GetLinearVelocity());
        damping = lock.GetBody().GetMotionProperties()->GetLinearDamping();
    }
    // Jolt applies (v + dt * (force / mass + gravity)) * (1 - damping * dt).
    // Invert only its observed passive drag when forming the velocity target.
    // Otherwise even a representable request is attenuated back below a world ULP.
    // The same actuator-force cap still applies; gravity, contacts and solver clamps
    // remain physical disturbances. Nothing writes the observed pose or velocity.
    // Fixed-size O(1) arithmetic/stack, no allocation or retained state. Body locking,
    // Jolt jobs/contact callbacks/allocations and reclamation retain their own costs;
    // this is a servo correction, not a CPU or asymptotic improvement claim.
    const float attenuation = 1.F - damping * deltaTime;
    if (!std::isfinite(attenuation) || attenuation <= 0) {
        return reject(PhysicsStepFailure::invalidDampingResponse,
                      "velocity servo interval has no invertible damping response");
    }
    auto velocityDelta = desiredVelocity / attenuation - currentVelocity;
    if (!velocityDelta.finite()) {
        return reject(PhysicsStepFailure::unrepresentableVelocity, "velocity servo request is not representable");
    }
    const auto maximumDelta = implementation.scenario->agent.maximumAcceleration * deltaTime;
    const auto deltaLength = velocityDelta.length();
    if (deltaLength > maximumDelta && deltaLength > 0.0F) {
        velocityDelta *= maximumDelta / deltaLength;
    }
    const auto force = velocityDelta * (implementation.scenario->agent.mass / deltaTime);
    if (!force.finite()) {
        return reject(PhysicsStepFailure::unrepresentableForce, "velocity servo force is not representable");
    }
    const auto movingObstacle = sampleObstaclePosition(
        *implementation.terrain, implementation.scenario->obstacle, simulationTime + deltaTime);
    bodies.MoveKinematic(
        implementation.obstacleBody, toPhysics(movingObstacle), JPH::Quat::sIdentity(), deltaTime);
    // A zero target still brakes an active body through the same bounded force.
    // It must not reset Jolt's sleep timer on every servo tick, or a host that
    // explicitly permits sleeping can never observe solver-owned rest. A nonzero
    // target wakes the body; contacts retain Jolt's ordinary wake-up semantics.
    // No velocity, acceleration or position is rounded or overwritten here.
    bodies.AddForce(implementation.agentBody,
                    JPH::Vec3{force.x, force.z, force.y},
                    desiredVelocity == Vec3{} ? JPH::EActivation::DontActivate
                                              : JPH::EActivation::Activate);

    const auto updateError = implementation.physics.Update(
        deltaTime, 1, implementation.allocator.get(), implementation.jobs.get());
    implementation.observe();
    PhysicsStepResult result{PhysicsStepPhase::completed, PhysicsStepFailure::none, implementation.state,
                             static_cast<double>(deltaTime), static_cast<std::uint32_t>(updateError)};
    if (updateError != JPH::EPhysicsUpdateError::None) {
        implementation.error = "Jolt reported a physics update error";
        result.failure = PhysicsStepFailure::backendUpdate;
    } else if (!result.observation.finite()) {
        implementation.error = "physics observation is not finite";
        result.failure = PhysicsStepFailure::nonfiniteObservation;
    }
    return result;
}

PhysicsState PhysicsWorld::state() const noexcept {
    return implementation_->state;
}

const std::string& PhysicsWorld::error() const noexcept {
    return implementation_->error;
}

} // namespace rgn::test_lab
