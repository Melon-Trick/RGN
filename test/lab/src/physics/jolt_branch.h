#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_runtime/jolt_runtime.h>

#include <array>
#include <cstddef>
#include <memory>
#include <optional>

#include "context.h"
#include "jolt_context.h"

// Jolt requires its prelude before narrower headers.
// clang-format off
#include <Jolt/Jolt.h> // IWYU pragma: keep
// clang-format on
#include <Jolt/Math/Quat.h>
#include <Jolt/Math/Vec3.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/PhysicsSettings.h>

namespace rgn::test_lab::physics_detail {

// One closed source capture and an explicitly supplied, independently prepared
// worker. No World/SDK/job system is created implicitly or per evaluation. The
// empty backend carries a worker-resource lease;bind creates the source's three
// rigid roles once,no duplicate terrain mesh is built. Source has no user
// callbacks/constraints or mutable shape/material/filter extensions;no alias
// may mutate it after ownership transfer. Calls/source mutation are serialized.
// The parent owns work for this entire lifetime, including storage release.
// Captured settings/shapes/solver/observations survive source destruction. They
// certify only this frozen source/time, never freshness of a later live World.
// Source is only read; restart can restore only our privately owned worker.
// A failed restore/bind poisons this worker; a failed/throwing step requires an
// explicit restart. No implicit retry, clock renewal, parking or host authority.
class JoltPhysicsBranch final {
public:
    // Reserve sizeof(branch)+payload capacity in the shared capture-storage
    // ledger before allocation. Worker/Jolt internals and pinned geometry have
    // separate pre-admitted owners; this is not a total RSS/workspace limit.
    // Memory admission throws MemoryBudgetExceeded; upstream failures propagate.
    JoltPhysicsBranch(std::unique_ptr<JoltPhysicsContext> worker,
                      std::size_t maximumSnapshotBytes,
                      const RetainedMemoryBudget& captureMemory,
                      PhysicsBranchWork& work);
    // Transfer a real pre-admitted storage lease. It must cover at least this
    // branch's metadata+payload; a composing owner may cover its overhead too.
    // No second reservation or reclaim; payload dies before the transferred
    // lease. Invalid/underfunded admission refuses before payload allocation.
    JoltPhysicsBranch(std::unique_ptr<JoltPhysicsContext> worker,
                      std::size_t maximumSnapshotBytes,
                      RetainedMemoryBudget::Reservation captureStorage,
                      PhysicsBranchWork& work);
    ~JoltPhysicsBranch() = default;
    JoltPhysicsBranch(const JoltPhysicsBranch&) = delete;
    JoltPhysicsBranch& operator=(const JoltPhysicsBranch&) = delete;
    JoltPhysicsBranch(JoltPhysicsBranch&&) = delete;
    JoltPhysicsBranch& operator=(JoltPhysicsBranch&&) = delete;

    [[nodiscard]] PhysicsBranchFailure capture(const JoltPhysicsContext& source,
                                               float simulationTime);
    // Read-set check only, not a publication/execution grant. One parent work
    // credit per attempt, no refund or hidden retry. Caller serializes this
    // check with permission/publication/application; no borrow escapes. Identity,
    // owned mutation version, source time and actual/cached observations must
    // match the capture. Backend configuration/geometry stay behind that owner.
    [[nodiscard]] PhysicsBranchFailure validateSource(const JoltPhysicsContext& source,
                                                      float simulationTime);
    [[nodiscard]] PhysicsBranchFailure restart();
    [[nodiscard]] PhysicsBranchStep step(Vec3 desiredVelocity, float deltaTime);
    [[nodiscard]] std::optional<PhysicsLinearBranchSource> linearSource() const;
    [[nodiscard]] PhysicsBranchPhase phase() const noexcept {
        return phase_;
    }
    [[nodiscard]] std::size_t snapshotBytes() const noexcept {
        return snapshotBytes_;
    }
    [[nodiscard]] float simulationTime() const noexcept {
        return time_;
    }
    [[nodiscard]] PhysicsState state() const noexcept {
        return worker_->state;
    }

private:
    void validateCaptureStorage() const;
    void allocateSnapshot();
    // Alignment-only layout: B role records retain O(B) metadata, with O(1)
    // access and no auxiliary allocation. Keep 16-byte backend values first
    // to avoid per-record holes; field values/copy order and guarantees stay
    // unchanged. Serialization, refcounts, backend allocation/reclamation are
    // separate costs; no runtime/asymptotic improvement is claimed.
    // Layout evidence: test/benchmarks/reports/lab-branch-state-20261031.
    struct BodySource {
        JPH::Vec3 inverseInertia{JPH::Vec3::sZero()};
        JPH::Quat inertiaRotation{JPH::Quat::sIdentity()};
        JPH::BodyCreationSettings settings;
        JPH::BodyID id;
        float inverseMass{};
        bool hasMotion{};
        bool dynamic{};
    };
    [[nodiscard]] bool captureBodies(const JoltPhysicsContext& source);
    [[nodiscard]] static std::array<JPH::BodyID, 3> bodyIds(const JoltPhysicsContext&);
    [[nodiscard]] bool bindWorker();
    [[nodiscard]] bool createBody(const BodySource& source, JPH::BodyID& published);

    // Registration outlives retained shape refs and the worker, including when
    // the source dies first. Destruction order is part of the resource contract.
    test_runtime::JoltRuntimeLease runtime_;
    PhysicsBranchWork& work_;
    std::unique_ptr<JoltPhysicsContext> worker_;
    std::optional<RetainedMemoryBudget::Reservation> reservation_;
    std::unique_ptr<std::byte[]> snapshot_;
    const std::size_t capacity_;
    // Fill the existing 8-byte gap before the aligned B-role records. This
    // removes 16 bytes of final layout rounding after adding the source stamp;
    // O(B) retained metadata/O(1) access and all nontrivial destruction order
    // stay unchanged. No allocation/callback/reclamation or CPU gain included.
    // Evidence:test/benchmarks/reports/lab-source-readset-20261031.
    std::size_t snapshotBytes_{};
    // Structural World roles: terrain, agent, moving obstacle; not a MAPF count.
    std::array<BodySource, 3> bodies_;
    std::optional<InitializedPhysicsInputs> inputs_;
    JPH::PhysicsSettings settings_;
    PhysicsState sourceState_;
    PhysicsSourceStamp sourceStamp_;
    Vec3 sourceGravity_;
    // Other actuator fields already live in the owned body/input records.
    // Only pending force needs this additional captured value; no World borrow.
    Vec3 sourceForce_;
    float sourceTime_{};
    float time_{};
    PhysicsBranchPhase phase_{PhysicsBranchPhase::empty};
    bool bound_{};
};
} // namespace rgn::test_lab::physics_detail
