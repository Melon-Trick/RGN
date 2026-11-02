#pragma once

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
} // namespace rgn::test_lab::physics_detail
