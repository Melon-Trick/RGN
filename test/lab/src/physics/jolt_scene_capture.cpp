#include "jolt_scene_capture.h"

#include <rgn/test_lab/physics/step.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <optional>
#include <span>

#include "jolt_context.h"

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/StateRecorder.h>

namespace rgn::test_lab::physics_detail {
namespace {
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
} // namespace
bool captureJoltBody(const JPH::PhysicsSystem& source,
                     const JoltBodyCaptureRequest& request,
                     JPH::uint32 maximumWorkerBodies,
                     CapturedJoltBody& captured) {
    const JPH::BodyLockRead lock(source.GetBodyLockInterface(), request.id);
    if (!lock.Succeeded() || !lock.GetBody().IsRigidBody()
        || lock.GetBody().GetMotionType() != request.expectedMotion
        || request.id.GetIndex() >= maximumWorkerBodies)
        return false;
    const auto& body = lock.GetBody();
    captured.id = request.id;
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
            // Preserve representable FLT_MAX inputs and changed backend mass:
            // construction uses admitted input, then the stored inverse below.
            captured.settings.mMassPropertiesOverride.mMass = request.constructionMass;
        }
    }
    return true;
}
bool createCapturedJoltBody(JPH::PhysicsSystem& worker,
                            const CapturedJoltBody& source,
                            JPH::BodyID& published) {
    auto& bodies = worker.GetBodyInterface();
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
std::optional<std::size_t> captureJoltSceneState(const JPH::PhysicsSystem& source,
                                                 std::span<std::byte> output) {
    BoundedRecorder recorder{output};
    source.SaveState(recorder, JPH::EStateRecorderState::All);
    return recorder.IsFailed() ? std::nullopt : std::optional{recorder.position()};
}
bool restoreJoltSceneState(JPH::PhysicsSystem& worker, std::span<const std::byte> input) {
    BoundedRecorder recorder{input};
    return worker.RestoreState(recorder) && !recorder.IsFailed()
           && recorder.position() == input.size();
}
std::array<JPH::BodyID, 3> JoltPhysicsContext::sceneBodyRoles() const noexcept {
    return {body.terrainBody, body.agentBody, body.obstacleBody};
}
JoltSceneCaptureResult
JoltPhysicsContext::captureScene(const JoltPhysicsContext& worker,
                                 std::span<const JoltBodyCaptureRequest> requests,
                                 std::span<CapturedJoltBody> records,
                                 std::span<std::byte> payload) const {
    if (records.size() != requests.size())
        return {JoltSceneCaptureStatus::invalidOutput};
    if (!initialized)
        return {JoltSceneCaptureStatus::invalidSource};
    const auto& source = scene.physics;
    if (source.GetNumBodies() != requests.size() || !source.GetConstraints().empty())
        return {JoltSceneCaptureStatus::unsupportedTopology};
    const auto stamp = sourceStamp();
    // B admitted unique requests/S serialized bytes: O(B) adapter calls plus
    // O(S) bounded copying, O(1) auxiliary state. Caller retains O(B+S) storage.
    // Jolt locks, settings/refcounts, traversal, callbacks and reclamation retain
    // their separate costs. No CPU or asymptotic improvement is claimed.
    for (std::size_t i = 0; i < requests.size(); ++i)
        if (!captureJoltBody(source, requests[i], worker.scene.physics.GetMaxBodies(), records[i]))
            return {JoltSceneCaptureStatus::bodyCaptureFailed};
    const auto saved = captureJoltSceneState(source, payload);
    if (!saved)
        return {JoltSceneCaptureStatus::storageLimit};
    if (!currentSource(stamp))
        return {JoltSceneCaptureStatus::staleSource};
    return {JoltSceneCaptureStatus::captured, *saved};
}
void JoltPhysicsContext::restoreSceneObservation(const std::array<JPH::BodyID, 3>& ids,
                                                 const PhysicsState& captured) {
    invalidateSource();
    body.terrainBody = ids[0];
    body.agentBody = ids[1];
    body.obstacleBody = ids[2];
    restoreCapturedObservation(captured);
}
void JoltPhysicsContext::releaseSceneBodies(std::span<const JPH::BodyID> ids,
                                            JPH::PhysicsStepListener* listener) {
    invalidateSource();
    if (listener)
        scene.physics.RemoveStepListener(listener);
    auto& bodies = scene.physics.GetBodyInterface();
    for (const auto id : ids)
        if (!id.IsInvalid()) {
            bodies.RemoveBody(id);
            bodies.DestroyBody(id);
        }
    restoreSceneObservation({}, {});
}
} // namespace rgn::test_lab::physics_detail
