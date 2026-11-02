#pragma once

#include <concepts>
#include <cstddef>
#include <optional>
#include <span>

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Math/Quat.h>
#include <Jolt/Math/Vec3.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/PhysicsSystem.h>

namespace rgn::test_lab::physics_detail {
// Owned backend record, not a live body borrow or an execution grant. Shapes,
// materials and settings are pinned through their original immutable contract;
// the composing owner retains Jolt registration before these records, until
// after their destruction. No callbacks, constraints or group-filter extension
// capability is added. The owner supplies its body roles and admitted storage.
// Preserve the former branch record's exact field order/alignment and values.
struct CapturedJoltBody {
    JPH::Vec3 inverseInertia{JPH::Vec3::sZero()};
    JPH::Quat inertiaRotation{JPH::Quat::sIdentity()};
    JPH::BodyCreationSettings settings;
    JPH::BodyID id;
    float inverseMass{};
    bool hasMotion{};
    bool dynamic{};
};
struct JoltBodyCaptureRequest {
    JPH::BodyID id;
    JPH::EMotionType expectedMotion;
    // Finite positive construction seed from the owning admitted body inputs,
    // not the reciprocal reconstructed by GetBodyCreationSettings. Actual
    // inverse mass/inertia are captured and restored exactly afterwards.
    float constructionMass;
};

// Synchronous backend adapter shared by the existing branch and scene fixtures.
// Source/worker access is serialized. Capture never writes the source; a false
// return may leave a partially filled record, which must not be published.
// Caller owns quota admission, phases, source provenance, observation/clock
// sidecars and all storage. No ledger is reset, source renewed or worker created.
// Per body, O(1) adapter time/storage excluding Jolt locks, settings/refcount
// copies and their allocations. For B bodies the caller retains O(B) records.
[[nodiscard]] bool captureJoltBody(const JPH::PhysicsSystem&,
                                   const JoltBodyCaptureRequest&,
                                   JPH::uint32 maximumWorkerBodies,
                                   CapturedJoltBody&);
// Worker must have no body at the captured ID and sufficient admitted capacity.
// On success, publish only that ID. False creates no body; an exception removes
// a partially created body and propagates. Caller destroys earlier successes.
// Actual inverse mass/inertia are restored before AddBody, without reciprocal
// substitution. Backend allocations, callbacks and reclamation remain separate.
[[nodiscard]] bool
createCapturedJoltBody(JPH::PhysicsSystem&, const CapturedJoltBody&, JPH::BodyID& published);

// Fixed caller-owned bytes, no vector/stream/file growth. Null means overflow;
// no failed prefix becomes a usable snapshot. Restore requires the exact whole
// input; refusal/throw may already mutate the worker and requires its owner's
// poisoned phase. These operations are not an external physics transaction.
// For K recorder calls, S copied bytes and R zero-filled bytes on failed reads,
// O(K+S+R) adapter time/O(1) state. Valid streams have R=0. Caller-owned payload
// storage and Jolt traversal/locks, internal allocation, callbacks/reclamation
// remain separate; failed reads retain the original zero-fill contract.
// No asymptotic or CPU improvement claimed by this ownership extraction.
[[nodiscard]] std::optional<std::size_t> captureJoltSceneState(const JPH::PhysicsSystem&,
                                                               std::span<std::byte> output);
[[nodiscard]] bool restoreJoltSceneState(JPH::PhysicsSystem&, std::span<const std::byte> input);

// Whole-scene capture result only; no output prefix is publishable on failure.
// The composing owner admits work/storage and supplies unique, complete body
// requests under the already validated source/cohort contract. Records and bytes
// remain caller-owned; source/worker access is serialized through return.
enum class JoltSceneCaptureStatus {
    captured,
    invalidSource,
    invalidOutput,
    unsupportedTopology,
    bodyCaptureFailed,
    storageLimit,
    staleSource
};
struct JoltSceneCaptureResult {
    JoltSceneCaptureStatus status;
    std::size_t bytes{};
};

enum class JoltSceneReplayStatus {
    restored,
    invalidBinding,
    bodyCreationFailed,
    stateRestoreFailed,
    observationMismatch
};

// A synchronous composition port over already owned records/storage/worker.
// Source records and distinct nonnull destination slots outlive this call and
// remain stable; captured IDs are unique. bound() means all bodies and the
// owner's binding sidecars were installed, not an execution permission.
// beforeBinding prepares an empty/configured worker; publishBinding installs
// the owner's binding fact/listener. restoreObservation reinstalls/checks its
// observation sidecars AFTER the whole backend restore succeeds. No borrow
// is returned. Registered listener borrows stay under the Context owner until
// explicit removal before either object dies. Caller serializes access and
// poisons its phase before backend writes;
// refusal/throw can leave partial worker effects, never a valid publication.
template <class Binding>
concept JoltSceneReplayBinding = requires(Binding& binding, JPH::PhysicsSystem& worker) {
    { binding.bound() } -> std::same_as<bool>;
    { binding.sourceBodies() } -> std::same_as<std::span<const CapturedJoltBody>>;
    { binding.bodySlots() } -> std::same_as<std::span<JPH::BodyID* const>>;
    { binding.beforeBinding(worker) } -> std::same_as<void>;
    { binding.publishBinding(worker) } -> std::same_as<void>;
    { binding.restoreObservation() } -> std::same_as<bool>;
};

// Shared closed-scene restore sequencing, not another context or authority.
// Existing owners retain quota admission, source/time, phase and application.
// Bind once; restore the exact bytes and owned sidecars on every successful
// call. No snapshot/worker allocation, fallback, work reset or live-source query.
// B records/S bytes: O(B) own checks and <=B creation calls on first binding,
// O(1) auxiliary state; subsequent calls use O(B) shape checks, with the existing
// O(S) recorder copying. Jolt broadphase/restore traversal, body allocation,
// locks, callbacks/refcounts/reclamation and owner observation costs stay
// separate. This extraction claims no asymptotic or CPU gain.
template <JoltSceneReplayBinding Binding>
[[nodiscard]] JoltSceneReplayStatus restoreCapturedJoltScene(JPH::PhysicsSystem& worker,
                                                             Binding& binding,
                                                             std::span<const std::byte> bytes) {
    const auto bodies = binding.sourceBodies();
    const auto slots = binding.bodySlots();
    if (bodies.size() != slots.size())
        return JoltSceneReplayStatus::invalidBinding;
    for (const auto* slot : slots)
        if (!slot)
            return JoltSceneReplayStatus::invalidBinding;
    if (!binding.bound()) {
        binding.beforeBinding(worker);
        for (std::size_t i = 0; i < bodies.size(); ++i)
            if (!createCapturedJoltBody(worker, bodies[i], *slots[i]))
                return JoltSceneReplayStatus::bodyCreationFailed;
        worker.OptimizeBroadPhase();
        binding.publishBinding(worker);
    }
    if (!restoreJoltSceneState(worker, bytes))
        return JoltSceneReplayStatus::stateRestoreFailed;
    return binding.restoreObservation() ? JoltSceneReplayStatus::restored
                                        : JoltSceneReplayStatus::observationMismatch;
}
} // namespace rgn::test_lab::physics_detail
