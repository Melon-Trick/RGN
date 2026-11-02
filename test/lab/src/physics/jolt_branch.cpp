#include "jolt_branch.h"

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>

#include "context.h"
#include "jolt_context.h"

// Jolt's prelude must precede narrower Jolt headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/AllowedDOFs.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/StateRecorder.h>

namespace rgn::test_lab::physics_detail {
namespace {
// Fixed owned payload only: no stringstream/vector growth or file IO. Overrun
// fails before copying bytes; failed streams never become a usable snapshot.
// For S serialized bytes: O(S) copies, O(1) adapter storage; Jolt traversal,
// body locks and internal temporary allocations retain their separate costs.
class BoundedRecorder final : public JPH::StateRecorder {
public:
    explicit BoundedRecorder(std::span<std::byte> output) : output_(output), writing_(true) {}
    explicit BoundedRecorder(std::span<const std::byte> input) : input_(input) {}
    void WriteBytes(const void* data, std::size_t count) override {
        if (failed_)
            return;
        if (!writing_ || count > output_.size() - position_) {
            failed_ = true;
            return;
        }
        if (count != 0)
            std::memcpy(output_.data() + position_, data, count);
        position_ += count;
    }
    void ReadBytes(void* data, std::size_t count) override {
        if (failed_ || writing_ || count > input_.size() - position_) {
            failed_ = true;
            pastEnd_ = true;
            if (count != 0)
                std::memset(data, 0, count);
            return;
        }
        if (count != 0)
            std::memcpy(data, input_.data() + position_, count);
        position_ += count;
    }
    [[nodiscard]] bool IsEOF() const override {
        return pastEnd_;
    }
    [[nodiscard]] bool IsFailed() const override {
        return failed_;
    }
    [[nodiscard]] std::size_t position() const noexcept {
        return position_;
    }

private:
    std::span<std::byte> output_;
    std::span<const std::byte> input_;
    std::size_t position_{};
    bool writing_{};
    bool failed_{};
    bool pastEnd_{};
};

[[nodiscard]] bool sameObservation(const PhysicsState& a, const PhysicsState& b) noexcept {
    return a.position == b.position && a.velocity == b.velocity
           && a.obstaclePosition == b.obstaclePosition && a.active == b.active
           && a.obstacleContacts == b.obstacleContacts && a.terrainContacts == b.terrainContacts;
}
} // namespace
std::array<JPH::BodyID, 3> JoltPhysicsBranch::bodyIds(const JoltPhysicsContext& context) {
    return {context.body.terrainBody, context.body.agentBody, context.body.obstacleBody};
}

JoltPhysicsBranch::JoltPhysicsBranch(std::unique_ptr<JoltPhysicsContext> worker,
                                     std::size_t maximumSnapshotBytes,
                                     const RetainedMemoryBudget& captureMemory,
                                     PhysicsBranchWork& work)
    : work_(work), worker_(std::move(worker)), capacity_(maximumSnapshotBytes) {
    validateCaptureStorage();
    reservation_ = captureMemory.tryReserve(sizeof(*this) + capacity_);
    if (!reservation_)
        throw foundation_detail::MemoryBudgetExceeded{};
    allocateSnapshot();
}
JoltPhysicsBranch::JoltPhysicsBranch(std::unique_ptr<JoltPhysicsContext> worker,
                                     std::size_t maximumSnapshotBytes,
                                     RetainedMemoryBudget::Reservation captureStorage,
                                     PhysicsBranchWork& work)
    : work_(work), worker_(std::move(worker)), reservation_(std::move(captureStorage)),
      capacity_(maximumSnapshotBytes) {
    validateCaptureStorage();
    if (reservation_->bytes() < sizeof(*this) + capacity_)
        throw std::invalid_argument("pre-admitted capture storage is insufficient");
    allocateSnapshot();
}
void JoltPhysicsBranch::validateCaptureStorage() const {
    if (!worker_ || !worker_->initialized || !worker_->scene.environment
        || !worker_->admittedWorker() || worker_->scene.physics.GetNumBodies() != 0
        || !worker_->scene.physics.GetConstraints().empty())
        throw std::invalid_argument("branch requires an admitted empty worker backend");
    if (capacity_ > std::numeric_limits<std::size_t>::max() - sizeof(*this))
        throw std::invalid_argument("branch capture storage extent is not representable");
}
void JoltPhysicsBranch::allocateSnapshot() {
    if (capacity_ != 0)
        snapshot_ = std::make_unique<std::byte[]>(capacity_);
}

bool JoltPhysicsBranch::captureBodies(const JoltPhysicsContext& source) {
    const auto ids = bodyIds(source);
    const std::array roles{
        JPH::EMotionType::Static, JPH::EMotionType::Dynamic, JPH::EMotionType::Kinematic};
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const JPH::BodyLockRead lock(source.scene.physics.GetBodyLockInterface(), ids[i]);
        if (!lock.Succeeded() || !lock.GetBody().IsRigidBody()
            || lock.GetBody().GetMotionType() != roles[i]
            || ids[i].GetIndex() >= worker_->scene.physics.GetMaxBodies())
            return false;
        const auto& body = lock.GetBody();
        auto& captured = bodies_[i];
        captured.id = ids[i];
        captured.settings = body.GetBodyCreationSettings();
        if (captured.settings.mCollisionGroup.GetGroupFilter())
            return false;
        captured.hasMotion = !body.IsStatic();
        captured.dynamic = body.IsDynamic();
        if (captured.hasMotion) {
            const auto* motion = body.GetMotionProperties();
            captured.inverseMass = motion->GetInverseMassUnchecked();
            if (!std::isfinite(captured.inverseMass) || captured.inverseMass < 0)
                return false;
            if (captured.dynamic) {
                captured.inverseInertia = motion->GetInverseInertiaDiagonal();
                captured.inertiaRotation = motion->GetInertiaRotation();
                // GetBodyCreationSettings reconstructs mass via reciprocal. Use
                // the admitted actuator mass as the finite construction seed,
                // then restore its actual stored inverse and inertia exactly.
                // This preserves representable FLT_MAX inputs and changed body
                // mass without a reciprocal-of-reciprocal rounding substitution.
                captured.settings.mMassPropertiesOverride.mMass = source.body.settings.mass;
            }
        }
    }
    return true;
}

PhysicsBranchFailure JoltPhysicsBranch::capture(const JoltPhysicsContext& source,
                                                float simulationTime) {
    if (!work_.admit())
        return PhysicsBranchFailure::workLimit;
    if (phase_ == PhysicsBranchPhase::poisoned)
        return PhysicsBranchFailure::poisoned;
    if (phase_ != PhysicsBranchPhase::empty)
        return PhysicsBranchFailure::alreadyCaptured;
    if (&source == worker_.get())
        return PhysicsBranchFailure::sourceIsWorker;
    if (!std::isfinite(simulationTime))
        return PhysicsBranchFailure::invalidClock;
    if (!source.initialized || !source.scene.environment || !source.state.finite())
        return PhysicsBranchFailure::invalidSource;
    if (source.scene.physics.GetNumBodies() != bodies_.size()
        || !source.scene.physics.GetConstraints().empty()
        || source.scene.physics.GetCombineFriction() != worker_->scene.physics.GetCombineFriction()
        || source.scene.physics.GetCombineRestitution()
               != worker_->scene.physics.GetCombineRestitution())
        return PhysicsBranchFailure::unsupportedSource;
    try {
        if (!captureBodies(source))
            return PhysicsBranchFailure::unsupportedSource;
        if (!sameObservation(source.state, source.readObservation()))
            return PhysicsBranchFailure::staleObservation;
        const auto stamp = source.sourceStamp();
        if (!source.currentSource(stamp))
            return PhysicsBranchFailure::invalidSource;
        inputs_ = source.snapshotInputs();
        settings_ = source.scene.physics.GetPhysicsSettings();
        BoundedRecorder recorder{std::span<std::byte>{snapshot_.get(), capacity_}};
        source.scene.physics.SaveState(recorder, JPH::EStateRecorderState::All);
        if (recorder.IsFailed()) {
            phase_ = PhysicsBranchPhase::poisoned;
            return PhysicsBranchFailure::storageLimit;
        }
        snapshotBytes_ = recorder.position();
        sourceState_ = source.state;
        sourceStamp_ = stamp;
        // Reuse the backend owner's actual actuator observation/conversion.
        const auto actuator = source.actuationObservation();
        if (!actuator) {
            phase_ = PhysicsBranchPhase::poisoned;
            return PhysicsBranchFailure::invalidSource;
        }
        sourceGravity_ = actuator->worldGravity;
        sourceForce_ = actuator->accumulatedForce;
        sourceTime_ = simulationTime;
        time_ = simulationTime;
        phase_ = PhysicsBranchPhase::captured;
        return PhysicsBranchFailure::none;
    } catch (...) {
        phase_ = PhysicsBranchPhase::poisoned;
        throw;
    }
}

PhysicsBranchFailure JoltPhysicsBranch::validateSource(const JoltPhysicsContext& source,
                                                       float simulationTime) {
    if (!work_.admit())
        return PhysicsBranchFailure::workLimit;
    if (phase_ == PhysicsBranchPhase::empty)
        return PhysicsBranchFailure::unavailableSnapshot;
    if (phase_ == PhysicsBranchPhase::poisoned)
        return PhysicsBranchFailure::poisoned;
    if (!std::isfinite(simulationTime))
        return PhysicsBranchFailure::invalidClock;
    if (!source.initialized)
        return PhysicsBranchFailure::invalidSource;
    if (simulationTime != sourceTime_ || !source.currentSource(sourceStamp_))
        return PhysicsBranchFailure::staleSource;
    // Fixed structural World roles: O(1) own comparisons/stack, no allocation,
    // serializer, callback or retained backend borrow. Backend observation locks
    // keep their separate costs. All backend/configuration mutation paths are
    // sealed in their owner and invalidate before writes, even on later failure.
    // The pinned identity survives destruction without pinning a whole World;
    // revision saturation rejects rather than permitting ABA/wraparound.
    // This replaces the fixture's O(S) solver serialization (S saved bytes)
    // for freshness only, under sealed serialized writes and immutable shared
    // shape/material/filter contracts. No CPU/RSS gain or motion grant claimed.
    // Evidence:test/benchmarks/reports/lab-source-readset-20261031.
    if (!sameObservation(sourceState_, source.state)
        || !sameObservation(sourceState_, source.readObservation()))
        return PhysicsBranchFailure::staleObservation;
    return PhysicsBranchFailure::none;
}

std::optional<PhysicsLinearBranchSource> JoltPhysicsBranch::linearSource() const {
    if (phase_ == PhysicsBranchPhase::empty || phase_ == PhysicsBranchPhase::poisoned)
        return std::nullopt;
    const auto& body = bodies_[1]; // Structural World agent role.
    const auto& agent = body.settings;
    // Compare underlying mask bits without invoking the vendor enum conversion
    // operator: these three named DOFs define the existing linear World contract.
    constexpr auto translation = static_cast<std::uint8_t>(JPH::EAllowedDOFs::TranslationX)
                                 | static_cast<std::uint8_t>(JPH::EAllowedDOFs::TranslationY)
                                 | static_cast<std::uint8_t>(JPH::EAllowedDOFs::TranslationZ);
    if (static_cast<std::uint8_t>(agent.mAllowedDOFs) != translation
        || agent.mRotation != JPH::Quat::sIdentity() || agent.mAngularVelocity != JPH::Vec3::sZero()
        || !sourceGravity_.finite())
        return std::nullopt;
    // Reuse already owned capture records; only sourceForce_ adds retained data.
    // O(1) value assembly, no backend query/allocation or live-source read.
    const PhysicsActuationObservation actuator{sourceState_.velocity,
                                               sourceGravity_,
                                               agent.mGravityFactor,
                                               agent.mLinearDamping,
                                               body.inverseMass,
                                               agent.mMaxLinearVelocity,
                                               inputs_->agent.mass,
                                               inputs_->agent.maximumAcceleration,
                                               sourceForce_};
    return PhysicsLinearBranchSource{sourceState_, sourceGravity_, sourceTime_, actuator};
}

bool JoltPhysicsBranch::createBody(const BodySource& source, JPH::BodyID& published) {
    auto& bodies = worker_->scene.physics.GetBodyInterface();
    auto* created = bodies.CreateBodyWithID(source.id, source.settings);
    if (!created)
        return false;
    try {
        if (source.hasMotion) {
            auto* motion = created->GetMotionProperties();
            motion->SetInverseMass(source.inverseMass);
            if (source.dynamic)
                motion->SetInverseInertia(source.inverseInertia, source.inertiaRotation);
        }
        bodies.AddBody(source.id, JPH::EActivation::DontActivate);
    } catch (...) {
        if (bodies.IsAdded(source.id))
            bodies.RemoveBody(source.id);
        bodies.DestroyBody(source.id);
        throw;
    }
    published = source.id;
    return true;
}

bool JoltPhysicsBranch::bindWorker() {
    worker_->clearBodies();
    worker_->installInputs(inputs_->terrain, inputs_->agent, inputs_->obstacle, inputs_->gravity);
    worker_->scene.physics.SetPhysicsSettings(settings_);
    const std::array<JPH::BodyID*, 3> slots{
        &worker_->body.terrainBody, &worker_->body.agentBody, &worker_->body.obstacleBody};
    for (std::size_t i = 0; i < slots.size(); ++i)
        if (!createBody(bodies_[i], *slots[i]))
            return false;
    worker_->scene.physics.OptimizeBroadPhase();
    bound_ = true;
    return true;
}

PhysicsBranchFailure JoltPhysicsBranch::restart() {
    if (currentSourceActive_)
        return work_.admit() ? PhysicsBranchFailure::requiresRestart
                             : PhysicsBranchFailure::workLimit;
    return restoreSnapshot({snapshot_.get(), snapshotBytes_}, sourceState_, sourceTime_);
}
PhysicsBranchFailure JoltPhysicsBranch::restoreSnapshot(std::span<const std::byte> snapshot,
                                                        const PhysicsState& source,
                                                        float sourceTime) {
    if (!work_.admit())
        return PhysicsBranchFailure::workLimit;
    if (phase_ == PhysicsBranchPhase::empty)
        return PhysicsBranchFailure::unavailableSnapshot;
    if (phase_ == PhysicsBranchPhase::poisoned)
        return PhysicsBranchFailure::poisoned;
    worker_->invalidateSource();           // Restore/bind also own every private backend write.
    phase_ = PhysicsBranchPhase::poisoned; // Exceptions can never publish a partly restored worker.
    if (!bound_ && !bindWorker())
        return PhysicsBranchFailure::bodyCreation;
    BoundedRecorder recorder{snapshot};
    if (!worker_->scene.physics.RestoreState(recorder) || recorder.IsFailed()
        || recorder.position() != snapshot.size())
        return PhysicsBranchFailure::restoreFailed;
    worker_->state = source;
    worker_->body.obstacleContacts.store(source.obstacleContacts, std::memory_order_relaxed);
    worker_->body.terrainContacts.store(source.terrainContacts, std::memory_order_relaxed);
    worker_->error.clear();
    if (!sameObservation(worker_->readObservation(), source))
        return PhysicsBranchFailure::restoreFailed;
    time_ = sourceTime;
    phase_ = PhysicsBranchPhase::ready;
    return PhysicsBranchFailure::none;
}

PhysicsBranchStep JoltPhysicsBranch::step(Vec3 desiredVelocity, float deltaTime) {
    if (currentSourceActive_)
        return {work_.admit() ? PhysicsBranchFailure::requiresRestart
                              : PhysicsBranchFailure::workLimit,
                std::nullopt,
                time_};
    return advanceWorker(desiredVelocity, deltaTime);
}
PhysicsBranchStep JoltPhysicsBranch::advanceWorker(Vec3 desiredVelocity, float deltaTime) {
    if (!work_.admit())
        return {PhysicsBranchFailure::workLimit, std::nullopt, time_};
    if (phase_ == PhysicsBranchPhase::poisoned)
        return {PhysicsBranchFailure::poisoned, std::nullopt, time_};
    if (phase_ == PhysicsBranchPhase::empty)
        return {PhysicsBranchFailure::unavailableSnapshot, std::nullopt, time_};
    if (phase_ != PhysicsBranchPhase::ready)
        return {PhysicsBranchFailure::requiresRestart, std::nullopt, time_};
    const auto nextTime = time_ + deltaTime;
    if (desiredVelocity.finite() && std::isfinite(deltaTime) && deltaTime > 0
        && (!std::isfinite(nextTime) || nextTime <= time_))
        return {PhysicsBranchFailure::invalidClock, std::nullopt, time_};
    phase_ = PhysicsBranchPhase::requiresRestart;
    auto result = stepPhysicsContext(*worker_, desiredVelocity, time_, deltaTime);
    if (result.completed())
        time_ = nextTime;
    if (result.succeeded())
        phase_ = PhysicsBranchPhase::ready;
    return {PhysicsBranchFailure::none, result, time_};
}

JoltPhysicsBranch::CurrentSource::CurrentSource(JoltPhysicsBranch& owner,
                                                std::span<const std::byte> snapshot,
                                                PhysicsLinearBranchSource source)
    : owner_(owner), snapshot_(snapshot), source_(std::move(source)) {
    owner_.currentSourceActive_ = true;
}
JoltPhysicsBranch::CurrentSource::~CurrentSource() {
    owner_.currentSourceActive_ = false;
}
PhysicsBranchFailure JoltPhysicsBranch::CurrentSource::restart() {
    return owner_.restoreSnapshot(snapshot_, source_.observation, source_.simulationTime);
}
PhysicsBranchStep JoltPhysicsBranch::CurrentSource::step(Vec3 desiredVelocity, float deltaTime) {
    return owner_.advanceWorker(desiredVelocity, deltaTime);
}
JoltPhysicsBranch::CurrentSource JoltPhysicsBranch::captureCurrentSource() {
    const auto reject = [](PhysicsBranchFailure cause) -> CurrentSource {
        throw PhysicsRolloutError{cause, std::nullopt};
    };
    if (!work_.admit())
        return reject(PhysicsBranchFailure::workLimit);
    if (currentSourceActive_)
        return reject(PhysicsBranchFailure::requiresRestart);
    if (phase_ == PhysicsBranchPhase::poisoned)
        return reject(PhysicsBranchFailure::poisoned);
    if (phase_ == PhysicsBranchPhase::empty)
        return reject(PhysicsBranchFailure::unavailableSnapshot);
    if (phase_ != PhysicsBranchPhase::ready)
        return reject(PhysicsBranchFailure::requiresRestart);
    if (!linearSource())
        return reject(PhysicsBranchFailure::unsupportedSource);
    const auto actuator = worker_->actuationObservation();
    if (!actuator || !worker_->state.finite()
        || !sameObservation(worker_->state, worker_->readObservation()))
        return reject(PhysicsBranchFailure::staleObservation);
    // Root and current snapshot share one capacity, with disjoint byte ranges.
    // SaveState is read-only; overflow cannot poison/overwrite the root prefix.
    BoundedRecorder recorder{
        std::span<std::byte>{snapshot_.get() + snapshotBytes_, capacity_ - snapshotBytes_}};
    worker_->scene.physics.SaveState(recorder, JPH::EStateRecorderState::All);
    if (recorder.IsFailed())
        return reject(PhysicsBranchFailure::storageLimit);
    return CurrentSource{*this,
                         {snapshot_.get() + snapshotBytes_, recorder.position()},
                         {worker_->state, actuator->worldGravity, time_, actuator}};
}
} // namespace rgn::test_lab::physics_detail
