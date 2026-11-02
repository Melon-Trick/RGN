#include "world_attempt.h"

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/navigation/foundation/navigation_types.h>
#include <rgn/test_lab/physics/worker_resources.h>
#include <rgn/test_lab/physics_world.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>

#include "context.h"
#include "jolt_context.h"

namespace rgn::test_lab::physics_detail {
std::size_t PhysicsWorldAttempt::captureExtent(std::size_t maximumSnapshotBytes) {
    if (maximumSnapshotBytes
        > std::numeric_limits<std::size_t>::max() - sizeof(PhysicsWorldAttempt))
        throw std::invalid_argument("physical attempt capture extent is not representable");
    return sizeof(PhysicsWorldAttempt) + maximumSnapshotBytes;
}
PhysicsWorldAttempt::Requirements PhysicsWorldAttempt::requirements(
    const PhysicsWorld& source, std::size_t maximumSnapshotBytes, std::size_t workerThreads) {
    const auto captured = captureExtent(maximumSnapshotBytes);
    if (!source.implementation_)
        throw PhysicsWorkerPreparationError{PhysicsWorkerPreparationFailure::invalidSource};
    const auto worker = joltWorkerRequirements(*source.implementation_, workerThreads);
    if (worker.bytes > std::numeric_limits<std::size_t>::max() - captured)
        throw std::invalid_argument("physical attempt total extent is not representable");
    return {worker, captured, worker.bytes + captured};
}
RetainedMemoryBudget::Reservation
PhysicsWorldAttempt::admitCapture(const RetainedMemoryBudget& memory,
                                  PhysicsBranchWork& work,
                                  std::size_t maximumSnapshotBytes,
                                  float sourceTime) {
    if (!work.admit())
        throw PhysicsRolloutError{PhysicsBranchFailure::workLimit, std::nullopt};
    if (!std::isfinite(sourceTime))
        throw PhysicsRolloutError{PhysicsBranchFailure::invalidClock, std::nullopt};
    auto reservation = memory.tryReserve(captureExtent(maximumSnapshotBytes));
    if (!reservation)
        throw foundation_detail::MemoryBudgetExceeded{};
    return std::move(*reservation);
}
std::unique_ptr<JoltPhysicsContext>
PhysicsWorldAttempt::prepareWorker(const PhysicsWorld& source,
                                   const IPhysicsWorkerAdmission& admission,
                                   PhysicsBranchWork& work,
                                   std::size_t workerThreads) {
    if (!source.implementation_) {
        if (!work.admit())
            throw PhysicsRolloutError{PhysicsBranchFailure::workLimit, std::nullopt};
        throw PhysicsWorkerPreparationError{PhysicsWorkerPreparationFailure::invalidSource};
    }
    return prepareJoltWorker(*source.implementation_, admission, work, workerThreads);
}
PhysicsWorldAttempt::PhysicsWorldAttempt(const PhysicsWorld& source,
                                         const IPhysicsWorkerAdmission& admission,
                                         const RetainedMemoryBudget& memory,
                                         PhysicsBranchWork& work,
                                         std::size_t maximumSnapshotBytes,
                                         std::size_t workerThreads,
                                         float sourceTime)
    : PhysicsWorldAttempt(source,
                          admission,
                          work,
                          maximumSnapshotBytes,
                          workerThreads,
                          sourceTime,
                          admitCapture(memory, work, maximumSnapshotBytes, sourceTime)) {}
PhysicsWorldAttempt::PhysicsWorldAttempt(const PhysicsWorld& source,
                                         const IPhysicsWorkerAdmission& admission,
                                         PhysicsBranchWork& work,
                                         std::size_t maximumSnapshotBytes,
                                         std::size_t workerThreads,
                                         float sourceTime,
                                         RetainedMemoryBudget::Reservation capture)
    : branch_(prepareWorker(source, admission, work, workerThreads),
              maximumSnapshotBytes,
              std::move(capture),
              work),
      work_(work) {
    const auto failure = branch_.capture(*source.implementation_, sourceTime);
    if (failure != PhysicsBranchFailure::none)
        throw PhysicsRolloutError{failure, std::nullopt};
}
PhysicsBranchFailure PhysicsWorldAttempt::validateSource(const PhysicsWorld& source,
                                                         float sourceTime) {
    if (!source.implementation_)
        return work_.admit() ? PhysicsBranchFailure::invalidSource
                             : PhysicsBranchFailure::workLimit;
    return branch_.validateSource(*source.implementation_, sourceTime);
}
PhysicsAcknowledgedObservationResult
PhysicsWorldAttempt::observeAcknowledged(const PhysicsWorld& source) {
    if (!work_.admit())
        return PhysicsBranchFailure::workLimit;
    if (!acknowledgedSource_)
        return PhysicsBranchFailure::unavailableSnapshot;
    if (!source.implementation_)
        return PhysicsBranchFailure::invalidSource;
    if (!source.implementation_->currentSource(*acknowledgedSource_))
        return PhysicsBranchFailure::staleSource;
    return PhysicsAcknowledgedObservation{*acknowledgedSource_, source.state()};
}
PhysicsWorldApplication PhysicsWorldAttempt::apply(PhysicsWorld& target,
                                                   Vec3 desiredVelocity,
                                                   float sourceTime,
                                                   float interval,
                                                   PhysicsApplicationPermission permission) {
    // O(1) own work/stack/state,one closed source read and at most one actual
    // World call. No allocation,serialization,callback or retry in this gate.
    // Backend locks/Update/diagnostic allocation and resource reclamation keep
    // their separate contracts/costs. This is no collision or RSS guarantee.
    if (!work_.admit()) {
        applicationConsumed_ = true;
        return PhysicsBranchFailure::workLimit;
    }
    if (std::exchange(applicationConsumed_, true))
        return PhysicsApplicationRefusal::alreadyAttempted;
    if (permission != PhysicsApplicationPermission::permitted)
        return PhysicsApplicationRefusal::permissionDenied;
    const auto source = validateSource(target, sourceTime);
    if (source != PhysicsBranchFailure::none)
        return source;
    const auto result = target.stepWithReceipt(desiredVelocity, sourceTime, interval);
    if (result.succeeded()) {
        const auto stamp = target.implementation_->sourceStamp();
        if (target.implementation_->currentSource(stamp))
            acknowledgedSource_ = stamp;
    }
    return result;
}
} // namespace rgn::test_lab::physics_detail
