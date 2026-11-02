#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/step.h>
#include <rgn/test_lab/physics/worker_resources.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <variant>

#include "context.h"
#include "jolt_branch.h"
#include "jolt_context.h"

namespace rgn::test_lab {
class PhysicsWorld;
}
namespace rgn::test_lab::physics_detail {
enum class PhysicsApplicationPermission {
    denied,
    permitted
};
enum class PhysicsApplicationRefusal {
    permissionDenied,
    alreadyAttempted
};
// A source/operation refusal has no physics receipt. An invoked World request
// returns its complete original receipt,including pre-update refusal or a
// completed failure. Absence after an exception never means no physical effect.
using PhysicsWorldApplication =
    std::variant<PhysicsApplicationRefusal, PhysicsBranchFailure, PhysicsStepResult>;

// Owned facts read from the same still-current World after this attempt's
// successful application. The stamp pins identity only, never the backend.
// A retained value is historical data, not a permission or later validity proof.
struct PhysicsAcknowledgedObservation {
    PhysicsSourceStamp source;
    PhysicsState observation;
};
using PhysicsAcknowledgedObservationResult =
    std::variant<PhysicsBranchFailure, PhysicsAcknowledgedObservation>;

// Private composition owner of one captured World attempt,not another executor.
// No World/context/body borrow is retained: closed previews survive replacement
// or destruction;application borrows its target only for that serialized call.
// Parent work must outlive this nonmovable owner. Byte leases retain their
// ledgers;worker leases retain their admission owner after the facade dies.
// Constructor charges setup,worker preparation,capture separately. Resource
// refusal releases real memory only. All limits/time/threads are required.
class PhysicsWorldAttempt final {
public:
    // Declared attempt/worker storage only:live source World,Jolt dynamic pools,
    // shared control blocks,allocator overhead,thread stacks and RSS excluded.
    struct Requirements {
        PhysicsWorkerRequirements worker;
        std::size_t captureBytes; // sizeof(attempt,including branch)+payload.
        std::size_t totalBytes;   // Declared worker bytes + captureBytes.
    };
    [[nodiscard]] static Requirements
    requirements(const PhysicsWorld&, std::size_t maximumSnapshotBytes, std::size_t workerThreads);
    PhysicsWorldAttempt(const PhysicsWorld&,
                        const IPhysicsWorkerAdmission&,
                        const RetainedMemoryBudget&,
                        PhysicsBranchWork&,
                        std::size_t maximumSnapshotBytes,
                        std::size_t workerThreads,
                        float sourceTime);
    ~PhysicsWorldAttempt() = default;
    PhysicsWorldAttempt(const PhysicsWorldAttempt&) = delete;
    PhysicsWorldAttempt& operator=(const PhysicsWorldAttempt&) = delete;
    PhysicsWorldAttempt(PhysicsWorldAttempt&&) = delete;
    PhysicsWorldAttempt& operator=(PhysicsWorldAttempt&&) = delete;

    // Borrow only the closed worker service;no World authority. Its existing
    // replay/linear capability contracts and cumulative work remain unchanged.
    [[nodiscard]] JoltPhysicsBranch& preview() noexcept {
        return branch_;
    }
    [[nodiscard]] PhysicsBranchFailure validateSource(const PhysicsWorld&, float sourceTime);
    // Explicit terminal command. Charge one application operation;consume even
    // on permission/source/pre-update refusal or throw. Source validation has
    // its own one-credit scope before the sole World::stepWithReceipt call.
    // No automatic retry,source restoration,Native publication or parking.
    // Caller owns permission and Native publication/acknowledgement ordering;
    // source/World mutation/reentry during these synchronous calls is forbidden.
    [[nodiscard]] PhysicsWorldApplication apply(PhysicsWorld&,
                                                Vec3 desiredVelocity,
                                                float sourceTime,
                                                float interval,
                                                PhysicsApplicationPermission);
    [[nodiscard]] bool applicationConsumed() const noexcept {
        return applicationConsumed_;
    }
    // Compare the already charged capture with a prior acknowledged identity/
    // version. This checks lineage, not current live validity or permission.
    [[nodiscard]] bool continuesSource(const PhysicsSourceStamp& expected) const noexcept {
        return branch_.continuesSource(expected);
    }
    // Facts captured inside this attempt's successful serialized World apply.
    // Owned identity only; no backend pin, allocation or second observation.
    // Absence on refusal/failure never asserts rollback. No later refresh.
    // O(1) value work/retained metadata, within the existing apply operation;
    // allocator/backend/query costs and capture/worker quotas stay separate.
    [[nodiscard]] std::optional<PhysicsSourceStamp> acknowledgedSource() const noexcept {
        return acknowledgedSource_;
    }
    // One charged observation request, including unavailable/stale refusal.
    // Read only after successful apply, from that exact still-current World;
    // never refresh the original stamp or infer rollback from its absence.
    // Serialize World mutation and the consumer through the ensuing native
    // acknowledgement. No callback/reentry, application, clock or grant renewal.
    // O(1) own time/value storage; no retained fields, allocation or backend
    // replay. Shared-token refcount/reclamation retain their existing costs.
    [[nodiscard]] PhysicsAcknowledgedObservationResult observeAcknowledged(const PhysicsWorld&);

private:
    [[nodiscard]] static std::size_t captureExtent(std::size_t maximumSnapshotBytes);
    [[nodiscard]] static RetainedMemoryBudget::Reservation
    admitCapture(const RetainedMemoryBudget&,
                 PhysicsBranchWork&,
                 std::size_t maximumSnapshotBytes,
                 float sourceTime);
    [[nodiscard]] static std::unique_ptr<JoltPhysicsContext>
    prepareWorker(const PhysicsWorld&,
                  const IPhysicsWorkerAdmission&,
                  PhysicsBranchWork&,
                  std::size_t workerThreads);
    PhysicsWorldAttempt(const PhysicsWorld&,
                        const IPhysicsWorkerAdmission&,
                        PhysicsBranchWork&,
                        std::size_t maximumSnapshotBytes,
                        std::size_t workerThreads,
                        float sourceTime,
                        RetainedMemoryBudget::Reservation capture);
    // The delegating constructor admits ALL owner/capture bytes before this
    // member's worker argument is evaluated. The lease moves into the branch;
    // no construction-only lease/PIMPL is retained or double-counted afterward.
    // Trivial reference/state follow the aligned branch: O(1) overhead/storage;
    // branch resources,allocations,callbacks/reclamation keep separate costs.
    JoltPhysicsBranch branch_;
    PhysicsBranchWork& work_;
    std::optional<PhysicsSourceStamp> acknowledgedSource_;
    bool applicationConsumed_{};
};
} // namespace rgn::test_lab::physics_detail
