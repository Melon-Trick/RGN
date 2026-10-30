#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/physics/velocity_servo.h>
#include <rgn/test_lab/physics_world.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>
#include <rgn/test_runtime/jolt_runtime.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <variant>

// Jolt requires its prelude before every narrower Jolt header.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on

#include <Jolt/Core/Core.h>
#include <Jolt/Core/IssueReporting.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/Reference.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Geometry/AABox.h>
#include <Jolt/Geometry/Triangle.h>
#include <Jolt/Math/Mat44.h>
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
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionCollector.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/Collision/TransformedShape.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/EPhysicsUpdateError.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>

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

[[nodiscard]] JPH::Vec3 toPhysicsVector(Vec3 value) noexcept {
    return {value.x, value.z, value.y};
}

[[nodiscard]] Vec3 fromPhysicsVector(JPH::Vec3Arg value) noexcept {
    return {value.GetX(), value.GetZ(), value.GetY()};
}

[[nodiscard]] Vec3 fromPhysics(JPH::RVec3Arg value) noexcept {
    return {static_cast<float>(value.GetX()),
            static_cast<float>(value.GetZ()),
            static_cast<float>(value.GetY())};
}

[[nodiscard]] bool finitePhysicsVector(JPH::Vec3Arg value) noexcept {
    return std::isfinite(value.GetX()) && std::isfinite(value.GetY()) && std::isfinite(value.GetZ());
}

[[nodiscard]] bool representableBounds(const JPH::AABox& bounds) noexcept {
    // AABox::IsValid only orders endpoints, including infinite ones. Jolt's
    // GetCenter/GetSize also require their binary32 sums/differences to remain
    // finite (see AABox::sBiggest). Validate those actual backend operations,
    // not an arbitrary coordinate or body-size threshold. This certificate
    // does not prove collision feasibility or all subsequent solver arithmetic.
    return bounds.IsValid() && finitePhysicsVector(bounds.mMin) && finitePhysicsVector(bounds.mMax)
           && finitePhysicsVector(bounds.GetCenter()) && finitePhysicsVector(bounds.GetSize());
}

[[nodiscard]] bool shapeBoundsRepresentable(const JPH::Shape& shape, Vec3 position) {
    if (!position.finite() || !representableBounds(shape.GetLocalBounds()))
        return false;
    return representableBounds(shape.GetWorldSpaceBounds(
        JPH::RMat44::sTranslation(toPhysics(position)), JPH::Vec3::sReplicate(1.0F)));
}

// One collector per query, behind Jolt's existing collision-collector contract.
// For H delivered hits, O(H) selection time and O(1) own stack/retained result;
// no all-hit vector, callbacks into World/user code, or retained shape/body.
// World locks/snapshot pins, backend BVH traversal/GJK/EPA work and temporary
// storage/reclamation are separate costs. Whole-query worst case remains O(T)
// in source triangles; this is not a measured CPU/asymptotic improvement.
class TerrainContactCollector final : public JPH::CollideShapeCollector {
public:
    TerrainContactCollector(Vec3 preference, JPH::RVec3Arg baseOffset)
        : preference_(preference), baseOffset_(baseOffset) {}

    void AddHit(const JPH::CollideShapeResult& hit) override {
        if (!std::isfinite(hit.mPenetrationDepth)) {
            invalid_ = true;
            return;
        }
        // Negative depth is a separated/speculative result, never an overlap.
        if (hit.mPenetrationDepth < 0)
            return;
        const auto axis = fromPhysics(hit.mPenetrationAxis);
        const auto normal = -axis.normalized();
        const auto position = fromPhysics(baseOffset_ + hit.mContactPointOn2);
        if (!axis.finite() || !normal.finite() || normal == Vec3{} || !position.finite()) {
            invalid_ = true;
            return;
        }
        const auto score = std::tuple{dot(normal, preference_), hit.mPenetrationDepth,
                                      normal.x, normal.y, normal.z, position.x, position.y, position.z};
        if (result_.status != PhysicsTerrainContactStatus::overlap || score > score_) {
            score_ = score;
            result_ = {PhysicsTerrainContactStatus::overlap, position, normal, hit.mPenetrationDepth};
        }
    }

    [[nodiscard]] PhysicsTerrainContactObservation observation() const noexcept {
        if (invalid_)
            return {PhysicsTerrainContactStatus::unrepresentableResult};
        return result_;
    }

private:
    Vec3 preference_;
    JPH::RVec3 baseOffset_;
    std::tuple<float, float, float, float, float, float, float, float> score_;
    PhysicsTerrainContactObservation result_{PhysicsTerrainContactStatus::noOverlap};
    bool invalid_{};
};

// Validate only the backend's force/drag/clamp stage and its unconstrained
// translation before mutation. This World locks rotation and owns all writes;
// observations are current between serialized steps. Match Jolt's operation
// order and include the body's already accumulated force. A finite requested
// velocity/force alone does not prove that gravity, integration or the squared
// velocity used by Jolt's clamp is representable. A zero clamp is not a pose
// lock: later contact impulses/corrections remain backend-owned and unpredicted.
// D=3: O(D) arithmetic and stack, zero allocation/retained state/callbacks.
// Shape bounds, body locking, Update and reclamation keep their separate costs;
// this is numerical admission, not a contact certificate or an optimization.
bool representableActuationResponse(const PhysicsActuationObservation& input,
                                   Vec3 force,
                                   Vec3 position,
                                   float deltaTime,
                                   const JPH::Shape& shape) {
    const auto totalForce = toPhysicsVector(input.accumulatedForce) + toPhysicsVector(force);
    const auto velocity = toPhysicsVector(input.velocity)
                          + deltaTime * (input.gravityFactor * toPhysicsVector(input.worldGravity)
                                         + input.inverseMass * totalForce);
    auto damped = velocity * (1 - input.linearDamping * deltaTime);
    const float squared = damped.LengthSq();
    if (!finitePhysicsVector(totalForce) || !finitePhysicsVector(velocity)
        || !finitePhysicsVector(damped) || !std::isfinite(squared))
        return false;
    if (squared > input.maximumLinearVelocity * input.maximumLinearVelocity)
        damped *= input.maximumLinearVelocity / std::sqrt(squared);
    const auto next = fromPhysics(toPhysics(position) + JPH::RVec3(deltaTime * damped));
    return next.finite() && shapeBoundsRepresentable(shape, next);
}

// Captured together after public validation; no borrowed mutable Scenario or
// height sampler can silently diverge from the initialized physical bodies.
struct InitializedPhysicsInputs {
    Terrain terrain;
    AgentSettings agent;
    ObstacleSettings obstacle;
    Vec3 gravity;
};

// Private one-call command, never a retained/public capability. Preparation and
// application run under the same serialized World operation, with no callback,
// reentry or mutation between them. Shapes/observations belong to that owner;
// no candidate or borrowed body can escape to another World or later tick.
// Store the actual backend inputs, not the expected velocity/pose response.
// This preserves the distinction needed by a model-driven host: applying a
// predicted velocity to another servo would prepare a different force.
struct PreparedPhysicsStep {
    JPH::Vec3 force;
    JPH::RVec3 obstaclePosition;
    JPH::EActivation activation;
    float interval;
};

struct PhysicsStepRefusal {
    PhysicsStepFailure cause;
    const char* message;
};

// A refusal has no applicable command. Diagnostic text is borrowed static
// storage; only the typed cause carries failure semantics.
using PhysicsStepPreparation = std::variant<PreparedPhysicsStep, PhysicsStepRefusal>;

} // namespace

struct PhysicsWorld::Implementation final : JPH::ContactListener {
    static constexpr std::uint64_t agentTag = 1;
    static constexpr std::uint64_t obstacleTag = 2;

    // Declared first, released last: physics, bodies, shapes, jobs and allocator
    // must all be destroyed before registration is eligible for teardown.
    test_runtime::JoltRuntimeLease runtime;
    std::optional<InitializedPhysicsInputs> inputs;
    BroadPhaseLayerMap broadPhaseLayerMap;
    ObjectPairFilter objectPairFilter;
    ObjectBroadPhaseFilter objectBroadPhaseFilter;
    std::unique_ptr<JPH::TempAllocatorImpl> allocator;
    std::unique_ptr<JPH::JobSystemThreadPool> jobs;
    JPH::PhysicsSystem physics;
    JPH::BodyID terrainBody;
    JPH::BodyID agentBody;
    JPH::BodyID obstacleBody;
    PhysicsState state;
    std::atomic_size_t obstacleContacts;
    std::atomic_size_t terrainContacts;
    std::string error;
    bool initialized{};

    // Only the serialized world owner calls this after initialization or after
    // Update has joined its jobs and released its locks. Capture actual bodies,
    // never the commanded kinematic target. A failed update may already have
    // advanced them; observation is not a collision certificate or rollback.
    void observe() {
        auto& bodies = physics.GetBodyInterface();
        PhysicsState observed;
        observed.position = fromPhysics(bodies.GetPosition(agentBody));
        observed.velocity = fromPhysicsVector(bodies.GetLinearVelocity(agentBody));
        observed.active = bodies.IsActive(agentBody);
        observed.obstaclePosition = fromPhysics(bodies.GetPosition(obstacleBody));
        observed.obstacleContacts = obstacleContacts.load(std::memory_order_relaxed);
        observed.terrainContacts = terrainContacts.load(std::memory_order_relaxed);
        state = observed;
    }

    // Candidate-only initialization; the public owner validates all source
    // arguments before construction and publishes only after observe() succeeds.
    [[nodiscard]] bool prepare(const Terrain& sourceTerrain, const Scenario& sourceScenario, Vec3 start);

    // Read-only preparation for an initialized, validated request and its fresh
    // actuation snapshot. Keeps the original servo/response/obstacle refusal
    // order. Numerical admission is not a contact or external-physics promise.
    [[nodiscard]] PhysicsStepPreparation prepareStep(const PhysicsActuationObservation& observed,
                                                     Vec3 desiredVelocity,
                                                     float simulationTime,
                                                     float deltaTime) const;
    // Consume only the command prepared within the current serialized call.
    // Exactly one Update, followed by actual observation even on backend error.
    [[nodiscard]] PhysicsStepResult applyStep(const PreparedPhysicsStep& command);

    Implementation() = default;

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
    if (!terrain.valid() || !scenario.valid() || !start.finite()) {
        implementation_->error = "invalid physics-world inputs";
        return false;
    }
    auto candidate = std::make_unique<Implementation>();
    if (!candidate->prepare(terrain, scenario, start)) {
        implementation_->error = std::move(candidate->error);
        return false;
    }
    implementation_.swap(candidate);
    return true;
}

bool PhysicsWorld::Implementation::prepare(const Terrain& sourceTerrain, const Scenario& sourceScenario, Vec3 start) {
    auto& implementation = *this;
    inputs.emplace(InitializedPhysicsInputs{sourceTerrain, sourceScenario.agent, sourceScenario.obstacle,
                                           sourceScenario.gravity});
    const auto& terrain = inputs->terrain;
    const auto& agent = inputs->agent;
    const auto& obstacle = inputs->obstacle;
    // Lab's scalar contract permits every finite positive mass. Jolt's
    // translational MotionProperties stores 1 / mass in binary32, so finitude
    // of the input alone does not certify that backend representation. Reject
    // this private candidate before creating bodies; do not clamp the user's
    // mass or constrain unused rotational inertia (this body locks rotation).
    if (!std::isfinite(1.0F / agent.mass)) {
        implementation.error = "agent inverse mass is not representable in Jolt";
        return false;
    }
    // Jolt's clamp compares squared binary32 speeds. A finite cap whose square
    // overflows cannot enforce that selected bound; reject this candidate before
    // replacing the live world. Zero caps linear velocity, not contact correction.
    if (!std::isfinite(agent.maximumLinearVelocity * agent.maximumLinearVelocity)) {
        implementation.error = "agent squared velocity limit is not representable in Jolt";
        return false;
    }
    // The public scenario permits a zero cylindrical half-height. Jolt's direct
    // CapsuleShape constructor requires a positive one; its settings factory owns
    // the valid compact-body conversion to a sphere. Retain its checked result
    // before touching the current world, instead of constructing a degenerate
    // capsule or duplicating the backend's shape selection here.
    const JPH::CapsuleShapeSettings agentShapeSettings(agent.halfHeight,
                                                       agent.radius);
    const auto agentShape = agentShapeSettings.Create();
    if (agentShape.HasError()) {
        implementation.error = agentShape.GetError();
        return false;
    }
    if (!shapeBoundsRepresentable(*agentShape.Get(), start)) {
        implementation.error = "agent bounds are not representable in Jolt";
        return false;
    }
    const auto obstacleStart = sampleObstaclePosition(terrain, obstacle, 0.0F);
    const auto halfExtents = obstacle.halfExtents;
    const JPH::RefConst<JPH::Shape> box =
        new JPH::BoxShape({halfExtents.x, halfExtents.z, halfExtents.y});
    if (!shapeBoundsRepresentable(*box, obstacleStart)) {
        implementation.error = "initial obstacle position or bounds are not representable in Jolt";
        return false;
    }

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
    implementation.physics.SetGravity(toPhysicsVector(inputs->gravity));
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
    agentSettings.mMassPropertiesOverride.mMass = agent.mass;
    // The capsule is driven by a velocity servo. Surface friction would create
    // an unmodelled static-friction dead zone at low controller outputs; ground
    // traction belongs in an explicit motion model, not in this neutral oracle.
    agentSettings.mFriction = 0.0F;
    agentSettings.mLinearDamping = agent.linearDamping;
    agentSettings.mMaxLinearVelocity = agent.maximumLinearVelocity;
    agentSettings.mAllowSleeping = false;
    agentSettings.mMotionQuality = JPH::EMotionQuality::LinearCast;
    agentSettings.mGravityFactor = agent.gravityFactor;
    implementation.agentBody = bodies.CreateAndAddBody(agentSettings, JPH::EActivation::Activate);
    if (implementation.agentBody.IsInvalid()) {
        implementation.error = "Jolt rejected the agent body";
        return false;
    }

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

    const auto observed = actuationObservation();
    if (!observed)
        return reject(PhysicsStepFailure::unavailableBody, "cannot observe the agent velocity servo");
    const auto preparation = implementation.prepareStep(*observed, desiredVelocity, simulationTime, deltaTime);
    if (const auto* refusal = std::get_if<PhysicsStepRefusal>(&preparation))
        return reject(refusal->cause, refusal->message);
    return implementation.applyStep(std::get<PreparedPhysicsStep>(preparation));
}

PhysicsStepPreparation PhysicsWorld::Implementation::prepareStep(const PhysicsActuationObservation& observed,
                                                                Vec3 desiredVelocity,
                                                                float simulationTime,
                                                                float deltaTime) const {
    const auto& bodies = physics.GetBodyInterface();
    const auto servo = prepareVelocityServo(observed.velocity, desiredVelocity, observed.linearDamping,
        observed.maximumAcceleration, observed.actuatorMass, deltaTime);
    if (!servo.prepared())
        return PhysicsStepRefusal{servo.failure, servo.message};
    if (!representableActuationResponse(observed, servo.force, state.position,
                                        deltaTime, *bodies.GetShape(agentBody)))
        return PhysicsStepRefusal{PhysicsStepFailure::unrepresentableResponse,
                                 "linear actuator response or free bounds are not representable in Jolt"};
    const auto movingObstacle = sampleObstaclePosition(
        inputs->terrain, inputs->obstacle, simulationTime + deltaTime);
    if (!shapeBoundsRepresentable(*bodies.GetShape(obstacleBody), movingObstacle))
        return PhysicsStepRefusal{PhysicsStepFailure::unrepresentableObstacle,
                                 "obstacle step position or bounds are not representable in Jolt"};
    return PreparedPhysicsStep{toPhysicsVector(servo.force), toPhysics(movingObstacle),
                               desiredVelocity == Vec3{} ? JPH::EActivation::DontActivate
                                                         : JPH::EActivation::Activate,
                               deltaTime};
}

PhysicsStepResult PhysicsWorld::Implementation::applyStep(const PreparedPhysicsStep& command) {
    auto& bodies = physics.GetBodyInterface();
    bodies.MoveKinematic(
        obstacleBody, command.obstaclePosition, JPH::Quat::sIdentity(), command.interval);
    // A zero target still brakes an active body through the same bounded force.
    // It must not reset Jolt's sleep timer on every servo tick, or a host that
    // explicitly permits sleeping can never observe solver-owned rest. A nonzero
    // target wakes the body; contacts retain Jolt's ordinary wake-up semantics.
    // No velocity, acceleration or position is rounded or overwritten here.
    bodies.AddForce(agentBody, command.force, command.activation);

    const auto updateError = physics.Update(command.interval, 1, allocator.get(), jobs.get());
    observe();
    PhysicsStepResult result{PhysicsStepPhase::completed, PhysicsStepFailure::none, state,
                             static_cast<double>(command.interval), static_cast<std::uint32_t>(updateError)};
    if (updateError != JPH::EPhysicsUpdateError::None) {
        error = "Jolt reported a physics update error";
        result.failure = PhysicsStepFailure::backendUpdate;
    } else if (!result.observation.finite()) {
        error = "physics observation is not finite";
        result.failure = PhysicsStepFailure::nonfiniteObservation;
    }
    return result;
}

PhysicsState PhysicsWorld::state() const noexcept {
    return implementation_->state;
}

std::optional<PhysicsActuationObservation> PhysicsWorld::actuationObservation() const {
    if (!implementation_ || !implementation_->initialized || implementation_->agentBody.IsInvalid())
        return std::nullopt;
    const auto& implementation = *implementation_;
    const JPH::BodyLockRead lock(implementation.physics.GetBodyLockInterface(), implementation.agentBody);
    if (!lock.Succeeded())
        return std::nullopt;
    const auto* motion = lock.GetBody().GetMotionProperties();
    return PhysicsActuationObservation{fromPhysicsVector(lock.GetBody().GetLinearVelocity()),
                                      fromPhysicsVector(implementation.physics.GetGravity()),
                                      motion->GetGravityFactor(),
                                      motion->GetLinearDamping(),
                                      motion->GetInverseMass(),
                                      motion->GetMaxLinearVelocity(),
                                      implementation.inputs->agent.mass,
                                      implementation.inputs->agent.maximumAcceleration,
                                      fromPhysicsVector(motion->GetAccumulatedForce())};
}

PhysicsTerrainContactObservation
PhysicsWorld::terrainContact(const PhysicsTerrainContactQuery& query) const {
    if (!query.valid())
        return {PhysicsTerrainContactStatus::invalidRequest};
    if (!implementation_ || !implementation_->initialized || implementation_->agentBody.IsInvalid())
        return {};
    const auto& implementation = *implementation_;
    const auto actuator = actuationObservation();
    if (!actuator)
        return {};
    const auto& bodies = implementation.physics.GetBodyInterface();
    const auto agent = bodies.GetTransformedShape(implementation.agentBody);
    const auto terrain = bodies.GetTransformedShape(implementation.terrainBody);
    if (!agent.mShape || !terrain.mShape)
        return {};
    // This World owns unit-scaled bodies with identity rotation. Snapshot reads
    // release their locks before collision dispatch; the serialized owner is the
    // sole writer, so the two poses cannot change during this synchronous query.
    if (!actuator->velocity.finite()
        || !shapeBoundsRepresentable(*agent.mShape, fromPhysics(agent.mShapePositionCOM))
        || !shapeBoundsRepresentable(*terrain.mShape, fromPhysics(terrain.mShapePositionCOM)))
        return {PhysicsTerrainContactStatus::unrepresentableInput};
    JPH::CollideShapeSettings settings;
    settings.mCollisionTolerance = query.collisionTolerance;
    settings.mPenetrationTolerance = query.penetrationTolerance;
    settings.mMaxSeparationDistance = 0; // Zero separation margin; requested numerical tolerances still apply.
    settings.mBackFaceMode = JPH::EBackFaceMode::IgnoreBackFaces; // Same oriented terrain as rigid-body collision.
    settings.mActiveEdgeMode = implementation.physics.GetPhysicsSettings().mCheckActiveEdges
                                  ? JPH::EActiveEdgeMode::CollideOnlyWithActive
                                  : JPH::EActiveEdgeMode::CollideWithAll;
    settings.mActiveEdgeMovementDirection = {actuator->velocity.x, actuator->velocity.z, actuator->velocity.y};
    TerrainContactCollector collector(query.preferredNormal.normalized(), agent.mShapePositionCOM);
    terrain.CollideShape(agent.mShape, agent.GetShapeScale(), agent.GetCenterOfMassTransform(),
                         settings, agent.mShapePositionCOM, collector);
    return collector.observation();
}

const std::string& PhysicsWorld::error() const noexcept {
    return implementation_->error;
}

} // namespace rgn::test_lab
