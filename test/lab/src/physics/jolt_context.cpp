#include "jolt_context.h"

#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/obstacle_motion.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/terrain_contact.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/scenario.h>
#include <rgn/test_lab/terrain.h>

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <tuple>
#include <utility>

#include "context.h"
#include "step_preparation.h"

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

namespace rgn::test_lab::physics_detail {
struct PhysicsSourceIdentity {};

JoltPhysicsContext::Scene::Scene()
    : sourceIdentity_(std::make_shared<const PhysicsSourceIdentity>()) {}
JoltPhysicsContext::Scene::Scene(PhysicsWorkerLease lease)
    : workerResources_(std::move(lease)),
      sourceIdentity_(std::make_shared<const PhysicsSourceIdentity>()) {}
void JoltPhysicsContext::Scene::invalidate() noexcept {
    if (sourceRevision_ != std::numeric_limits<std::uint64_t>::max())
        ++sourceRevision_;
}
PhysicsSourceStamp JoltPhysicsContext::Scene::sourceStamp() const noexcept {
    return {sourceIdentity_, sourceRevision_};
}
bool JoltPhysicsContext::Scene::currentSource(const PhysicsSourceStamp& captured) const noexcept {
    return sourceRevision_ != std::numeric_limits<std::uint64_t>::max()
           && captured.identity == sourceIdentity_ && captured.revision == sourceRevision_;
}
JPH::EPhysicsUpdateError JoltPhysicsContext::Scene::advance(float interval) {
    // Preserve the legacy Lab integration contract: one collision substep per
    // admitted interval. No substepping policy/default is added by relocation.
    constexpr int existingCollisionSteps = 1;
    return physics.Update(interval, existingCollisionSteps, allocator.get(), jobs.get());
}
JoltPhysicsContext::JoltPhysicsContext() = default;
void JoltPhysicsContext::invalidateSource() noexcept {
    scene.invalidate();
}
PhysicsSourceStamp JoltPhysicsContext::sourceStamp() const noexcept {
    return scene.sourceStamp();
}
bool JoltPhysicsContext::currentSource(const PhysicsSourceStamp& captured) const noexcept {
    return scene.currentSource(captured);
}

namespace {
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
    return std::isfinite(value.GetX()) && std::isfinite(value.GetY())
           && std::isfinite(value.GetZ());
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
        const auto score = std::tuple{dot(normal, preference_),
                                      hit.mPenetrationDepth,
                                      normal.x,
                                      normal.y,
                                      normal.z,
                                      position.x,
                                      position.y,
                                      position.z};
        if (result_.status != PhysicsTerrainContactStatus::overlap || score > score_) {
            score_ = score;
            result_ = {
                PhysicsTerrainContactStatus::overlap, position, normal, hit.mPenetrationDepth};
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
                          + deltaTime
                                * (input.gravityFactor * toPhysicsVector(input.worldGravity)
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

// Read-only adapter over the same serialized backend. Shape lookups stay lazy:
// response only after a successful servo, obstacle only after response admission.
// No World command, body borrow or user callback escapes this one operation.
struct JoltStepAdmission {
    const JPH::BodyInterface& bodies;
    JPH::BodyID agent;
    JPH::BodyID movingObstacle;

    [[nodiscard]] bool
    response(const physics_detail::PhysicsStepSource& source, Vec3 force, float interval) const {
        return representableActuationResponse(
            source.actuator, force, source.position, interval, *bodies.GetShape(agent));
    }
    [[nodiscard]] bool obstacle(Vec3 position) const {
        return shapeBoundsRepresentable(*bodies.GetShape(movingObstacle), position);
    }
};

} // namespace

PhysicsState JoltPhysicsContext::BodyBindings::observe(const JPH::PhysicsSystem& physics) const {
    auto& bodies = physics.GetBodyInterface();
    PhysicsState observed;
    observed.position = fromPhysics(bodies.GetPosition(agentBody));
    observed.velocity = fromPhysicsVector(bodies.GetLinearVelocity(agentBody));
    observed.active = bodies.IsActive(agentBody);
    observed.obstaclePosition = fromPhysics(bodies.GetPosition(obstacleBody));
    observed.obstacleContacts = obstacleContacts.load(std::memory_order_relaxed);
    observed.terrainContacts = terrainContacts.load(std::memory_order_relaxed);
    return observed;
}
PhysicsState JoltPhysicsContext::readObservation() const {
    return body.observe(scene.physics);
}
void JoltPhysicsContext::installInputs(const Terrain& terrain,
                                       const AgentSettings& agent,
                                       const ObstacleSettings& obstacle,
                                       Vec3 gravity) {
    scene.environment.emplace(InitializedPhysicsEnvironment{terrain, obstacle, gravity});
    body.settings = agent;
}
InitializedPhysicsInputs JoltPhysicsContext::snapshotInputs() const {
    return {scene.environment->terrain,
            body.settings,
            scene.environment->obstacle,
            scene.environment->gravity};
}

void JoltPhysicsContext::observe() {
    invalidateSource();
    state = readObservation();
}
void JoltPhysicsContext::restoreCapturedObservation(const PhysicsState& captured) {
    state = captured;
    body.obstacleContacts.store(captured.obstacleContacts, std::memory_order_relaxed);
    body.terrainContacts.store(captured.terrainContacts, std::memory_order_relaxed);
    error.clear();
}
void JoltPhysicsContext::clearBodies() {
    invalidateSource();
    auto& bodies = scene.physics.GetBodyInterface();
    for (auto* role : {&body.agentBody, &body.obstacleBody, &body.terrainBody}) {
        if (!role->IsInvalid()) {
            bodies.RemoveBody(*role);
            bodies.DestroyBody(*role);
            *role = JPH::BodyID{};
        }
    }
}
JoltPhysicsContext::~JoltPhysicsContext() {
    if (initialized)
        clearBodies();
}

void JoltPhysicsContext::BodyBindings::contact(const JPH::Body& first, const JPH::Body& second) {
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
void JoltPhysicsContext::OnContactAdded(const JPH::Body& first,
                                        const JPH::Body& second,
                                        const JPH::ContactManifold&,
                                        JPH::ContactSettings&) {
    body.contact(first, second);
}

bool JoltPhysicsContext::prepare(const Terrain& sourceTerrain,
                                 const Scenario& sourceScenario,
                                 Vec3 start) {
    if (scene.workerResources_) {
        error = "an admitted worker cannot use legacy host initialization";
        return false;
    }
    invalidateSource();
    auto& implementation = *this;
    installInputs(
        sourceTerrain, sourceScenario.agent, sourceScenario.obstacle, sourceScenario.gravity);
    const auto& terrain = scene.environment->terrain;
    const auto& agent = body.settings;
    const auto& obstacle = scene.environment->obstacle;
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
    const JPH::CapsuleShapeSettings agentShapeSettings(agent.halfHeight, agent.radius);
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

    const auto hardwareThreads = std::thread::hardware_concurrency();
    const auto workerThreads = static_cast<int>(hardwareThreads > 1U ? hardwareThreads - 1U : 1U);
    // Preserve the inherited host profile during this ownership migration.
    // These remaining manual caps and TempAllocatorImpl's fatal exhaustion
    // contract stay under ARCH-001/KIN-001;worker quotas do not change them.
    implementation.initializeBackend({std::size_t{16} * 1024U * 1024U, 1024, 2048, 2048},
                                     workerThreads);
    implementation.scene.physics.SetGravity(toPhysicsVector(scene.environment->gravity));
    implementation.initialized = true;

    auto& bodies = implementation.scene.physics.GetBodyInterface();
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
    implementation.body.terrainBody =
        bodies.CreateAndAddBody(terrainSettings, JPH::EActivation::DontActivate);
    if (implementation.body.terrainBody.IsInvalid()) {
        implementation.error = "Jolt rejected the terrain body";
        return false;
    }

    JPH::BodyCreationSettings agentSettings(agentShape.Get(),
                                            toPhysics(start),
                                            JPH::Quat::sIdentity(),
                                            JPH::EMotionType::Dynamic,
                                            object_layers::moving);
    agentSettings.mUserData = JoltPhysicsContext::agentTag;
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
    implementation.body.agentBody =
        bodies.CreateAndAddBody(agentSettings, JPH::EActivation::Activate);
    if (implementation.body.agentBody.IsInvalid()) {
        implementation.error = "Jolt rejected the agent body";
        return false;
    }

    JPH::BodyCreationSettings obstacleSettings(box,
                                               toPhysics(obstacleStart),
                                               JPH::Quat::sIdentity(),
                                               JPH::EMotionType::Kinematic,
                                               object_layers::moving);
    obstacleSettings.mUserData = JoltPhysicsContext::obstacleTag;
    obstacleSettings.mFriction = 0.4F;
    implementation.body.obstacleBody =
        bodies.CreateAndAddBody(obstacleSettings, JPH::EActivation::Activate);
    if (implementation.body.obstacleBody.IsInvalid()) {
        implementation.error = "Jolt rejected the moving obstacle body";
        return false;
    }

    implementation.scene.physics.OptimizeBroadPhase();
    implementation.observe();
    return true;
}

void JoltPhysicsContext::Scene::initialize(const ResourceProfile& profile,
                                           int workerThreads,
                                           JPH::ContactListener& listener) {
    allocator = std::make_unique<JPH::TempAllocatorImpl>(profile.arenaBytes);
    // Vendor bounds describe the job graph's supported pool/barrier capacity,
    // not another implicit user work budget. Zero body mutexes is Jolt's named
    // automatic mutex-selection contract,retained from the existing host.
    jobs = std::make_unique<JPH::JobSystemThreadPool>(
        JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, workerThreads);
    constexpr unsigned automaticBodyMutexes = 0;
    physics.Init(profile.maximumBodies,
                 automaticBodyMutexes,
                 profile.maximumBodyPairs,
                 profile.maximumContactConstraints,
                 broadPhaseLayerMap,
                 objectBroadPhaseFilter,
                 objectPairFilter);
    physics.SetContactListener(&listener);
    resourceProfile_ = profile;
}
JoltPhysicsContext::JoltPhysicsContext(PhysicsWorkerLease lease) : scene(std::move(lease)) {}
void JoltPhysicsContext::initializeBackend(const ResourceProfile& profile, int workerThreads) {
    scene.initialize(profile, workerThreads, *this);
}

PhysicsWorkerRequirements joltWorkerRequirements(const JoltPhysicsContext& source,
                                                 std::size_t workerThreads) {
    if (!source.initialized || !source.scene.environment || !source.scene.allocator
        || !source.scene.jobs)
        throw PhysicsWorkerPreparationError{PhysicsWorkerPreparationFailure::invalidSource};
    const auto concurrency = source.scene.jobs->GetMaxConcurrency();
    if (concurrency < 1 || workerThreads > static_cast<std::size_t>(concurrency - 1)
        || workerThreads >= static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw PhysicsWorkerPreparationError{
            PhysicsWorkerPreparationFailure::unsupportedParallelism};
    constexpr auto fixed = sizeof(JoltPhysicsContext) + sizeof(JPH::TempAllocatorImpl)
                           + sizeof(JPH::JobSystemThreadPool) + sizeof(PhysicsSourceIdentity);
    const auto arena = source.scene.allocator->GetSize();
    if (arena > std::numeric_limits<std::size_t>::max() - fixed)
        throw std::overflow_error("physical worker extent is not representable");
    return {arena + fixed, workerThreads};
}
std::unique_ptr<JoltPhysicsContext> prepareJoltWorker(const JoltPhysicsContext& source,
                                                      const IPhysicsWorkerAdmission& budget,
                                                      PhysicsBranchWork& work,
                                                      std::size_t workerThreads) {
    if (!work.admit())
        throw PhysicsWorkerPreparationError{PhysicsWorkerPreparationFailure::workLimit};
    const auto required = joltWorkerRequirements(source, workerThreads);
    auto lease = budget.reserve(required.bytes, required.threads);
    if (!lease.valid() || lease.bytes() < required.bytes || lease.threads() < required.threads)
        throw PhysicsWorkerPreparationError{PhysicsWorkerPreparationFailure::invalidAdmission};
    auto result = std::unique_ptr<JoltPhysicsContext>{new JoltPhysicsContext(std::move(lease))};
    auto profile = source.scene.resourceProfile_;
    profile.arenaBytes = source.scene.allocator->GetSize();
    result->initializeBackend(profile, static_cast<int>(workerThreads));
    // Geometry part for T source triangles: O(1) copied immutable Terrain pin
    // avoids the old O(T) conversion plus backend BVH build discarded at bind.
    // No body/shape creation here (measured3->0prepared bodies). Backend Init,
    // fixed pools/arena allocation,thread startup,refcounts and reclamation keep
    // their separate costs;no CPU/RSS improvement is claimed by this bound.
    // Evidence:test/benchmarks/reports/lab-worker-admission-20261031.
    result->installInputs(source.scene.environment->terrain,
                          source.body.settings,
                          source.scene.environment->obstacle,
                          source.scene.environment->gravity);
    result->scene.physics.SetGravity(source.scene.physics.GetGravity());
    result->scene.physics.SetPhysicsSettings(source.scene.physics.GetPhysicsSettings());
    result->initialized = true;
    return result;
}

bool JoltPhysicsContext::allowSleeping(bool allowed) {
    auto& implementation = *this;
    if (!implementation.initialized || implementation.body.agentBody.IsInvalid()) {
        implementation.error = "sleep permission requires an initialized agent body";
        return false;
    }
    const JPH::BodyLockWrite lock(implementation.scene.physics.GetBodyLockInterface(),
                                  implementation.body.agentBody);
    if (!lock.Succeeded()) {
        implementation.error = "cannot acquire the agent body for sleep permission";
        return false;
    }
    invalidateSource();
    lock.GetBody().SetAllowSleeping(allowed);
    return true;
}

PhysicsStepPreparation JoltPhysicsContext::prepareStep(const PhysicsActuationObservation& observed,
                                                       Vec3 desiredVelocity,
                                                       float simulationTime,
                                                       float deltaTime) const {
    const physics_detail::PhysicsStepSource source{
        observed, state.position, scene.environment->terrain, scene.environment->obstacle};
    const physics_detail::PhysicsStepRequest request{desiredVelocity, simulationTime, deltaTime};
    const JoltStepAdmission admission{
        scene.physics.GetBodyInterface(), body.agentBody, body.obstacleBody};
    return physics_detail::preparePhysicsStep(source, request, admission);
}

// Private backend view: owns no body, allocator, source or additional lease.
// The Context remains the sole physical owner. Preserve command order, source
// invalidations, collision-step count and error/observation semantics exactly.
struct JoltPhysicsContext::SceneStepBackend {
    JoltPhysicsContext& owner;
    void invalidate() {
        owner.invalidateSource();
    }
    void stage(const PreparedPhysicsStep& command) {
        auto& bodies = owner.scene.physics.GetBodyInterface();
        bodies.MoveKinematic(owner.body.obstacleBody,
                             toPhysics(command.obstaclePosition),
                             JPH::Quat::sIdentity(),
                             command.interval);
        // Zero target brakes without resetting the solver's sleep timer. A
        // nonzero target wakes the body; contacts keep ordinary wake-up rules.
        // No pose, velocity or acceleration is rounded or overwritten.
        bodies.AddForce(owner.body.agentBody,
                        toPhysicsVector(command.force),
                        command.activate ? JPH::EActivation::Activate
                                         : JPH::EActivation::DontActivate);
    }
    JPH::EPhysicsUpdateError update(float interval) {
        return owner.scene.advance(interval);
    }
    PhysicsStepResult complete(JPH::EPhysicsUpdateError updateError, float interval) {
        owner.observe();
        PhysicsStepResult result{PhysicsStepPhase::completed,
                                 PhysicsStepFailure::none,
                                 owner.state,
                                 static_cast<double>(interval),
                                 static_cast<std::uint32_t>(updateError)};
        if (updateError != JPH::EPhysicsUpdateError::None) {
            owner.error = "Jolt reported a physics update error";
            result.failure = PhysicsStepFailure::backendUpdate;
        } else if (!result.observation.finite()) {
            owner.error = "physics observation is not finite";
            result.failure = PhysicsStepFailure::nonfiniteObservation;
        }
        return result;
    }
};
PhysicsStepResult JoltPhysicsContext::applyStep(const PreparedPhysicsStep& command) {
    // Invalidate before physical writes, including a later throw or completed
    // error. Contact callbacks do not mutate this serialized source revision.
    SceneStepBackend backend{*this};
    return applyPhysicsSceneStep(backend, command);
}

std::optional<PhysicsActuationObservation>
JoltPhysicsContext::BodyBindings::actuation(const JPH::PhysicsSystem& physics) const {
    if (agentBody.IsInvalid())
        return std::nullopt;
    const JPH::BodyLockRead lock(physics.GetBodyLockInterface(), agentBody);
    if (!lock.Succeeded())
        return std::nullopt;
    const auto* motion = lock.GetBody().GetMotionProperties();
    return PhysicsActuationObservation{fromPhysicsVector(lock.GetBody().GetLinearVelocity()),
                                       fromPhysicsVector(physics.GetGravity()),
                                       motion->GetGravityFactor(),
                                       motion->GetLinearDamping(),
                                       motion->GetInverseMass(),
                                       motion->GetMaxLinearVelocity(),
                                       settings.mass,
                                       settings.maximumAcceleration,
                                       fromPhysicsVector(motion->GetAccumulatedForce())};
}
std::optional<PhysicsActuationObservation> JoltPhysicsContext::actuationObservation() const {
    return initialized ? body.actuation(scene.physics) : std::nullopt;
}

PhysicsTerrainContactObservation
JoltPhysicsContext::terrainContact(const PhysicsTerrainContactQuery& query) const {
    if (!query.valid())
        return {PhysicsTerrainContactStatus::invalidRequest};
    if (!initialized || body.agentBody.IsInvalid())
        return {};
    const auto& implementation = *this;
    const auto actuator = actuationObservation();
    if (!actuator)
        return {};
    const auto& bodies = implementation.scene.physics.GetBodyInterface();
    const auto agent = bodies.GetTransformedShape(implementation.body.agentBody);
    const auto terrain = bodies.GetTransformedShape(implementation.body.terrainBody);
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
    settings.mMaxSeparationDistance =
        0; // Zero separation margin; requested numerical tolerances still apply.
    settings.mBackFaceMode =
        JPH::EBackFaceMode::IgnoreBackFaces; // Same oriented terrain as rigid-body collision.
    settings.mActiveEdgeMode = implementation.scene.physics.GetPhysicsSettings().mCheckActiveEdges
                                   ? JPH::EActiveEdgeMode::CollideOnlyWithActive
                                   : JPH::EActiveEdgeMode::CollideWithAll;
    settings.mActiveEdgeMovementDirection = {
        actuator->velocity.x, actuator->velocity.z, actuator->velocity.y};
    TerrainContactCollector collector(query.preferredNormal.normalized(), agent.mShapePositionCOM);
    terrain.CollideShape(agent.mShape,
                         agent.GetShapeScale(),
                         agent.GetCenterOfMassTransform(),
                         settings,
                         agent.mShapePositionCOM,
                         collector);
    return collector.observation();
}

} // namespace rgn::test_lab::physics_detail
