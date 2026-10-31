#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>

#include <cstddef>
#include <memory>
#include <stdexcept>

namespace rgn::test_lab {
enum class PhysicsWorkerResourceFailure {
    memoryLimit,
    instanceLimit,
    threadLimit
};
class PhysicsWorkerResourceError final : public std::runtime_error {
public:
    explicit PhysicsWorkerResourceError(PhysicsWorkerResourceFailure reason)
        : std::runtime_error("physical worker resource admission refused"), cause(reason) {}
    PhysicsWorkerResourceFailure cause;
};
struct PhysicsWorkerResourceUsage {
    std::size_t instances;
    std::size_t threads;
    std::size_t bytes;
};

// Caller-owned construction admission, shared by all workers of its scope.
// Limits are required, including zero to deny a resource; no implicit defaults,
// reclamation, fallback or retry. Bytes use the existing shared ledger; reserve
// only the backend's declared arena/fixed objects, not geometry/Jolt dynamic
// pools, OS thread stacks, allocator overhead or RSS. Thread slots count spawned
// workers, excluding the caller thread. This is not an Update/CPU/work quota.
// A lease pins the state/byte ledger after this facade dies. Release only after
// its worker resources have actually been destroyed, including joined threads.
// Admission/release use O(1) own work/storage per lease,excluding mutex wait,
// shared-ledger CAS contention and last-owner deallocation. The shared byte
// ledger uses its existing atomic contract. Construction of this owner allocates state;
// admission itself never invokes a reclaim callback or allocates a workspace.
class PhysicsWorkerLease final {
    struct State;

public:
    ~PhysicsWorkerLease();
    PhysicsWorkerLease(const PhysicsWorkerLease&) = delete;
    PhysicsWorkerLease& operator=(const PhysicsWorkerLease&) = delete;
    PhysicsWorkerLease(PhysicsWorkerLease&&) noexcept;
    PhysicsWorkerLease& operator=(PhysicsWorkerLease&&) noexcept;
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] std::size_t bytes() const noexcept {
        return memory_.bytes();
    }
    [[nodiscard]] std::size_t threads() const noexcept {
        return threads_;
    }

private:
    friend class PhysicsWorkerBudget;
    PhysicsWorkerLease(std::shared_ptr<State>,
                       RetainedMemoryBudget::Reservation,
                       std::size_t threads);
    void release() noexcept;
    std::shared_ptr<State> state_;
    RetainedMemoryBudget::Reservation memory_;
    std::size_t threads_;
};
// Synchronous admission port: return a live lease covering all requested bytes,
// one instance and spawned-thread slots,or propagate the original refusal.
// Caller serializes provider reentry;no backend allocation,hidden retry or work
// renewal belongs to this operation. Policies may delegate to the shared owner.
class IPhysicsWorkerAdmission {
public:
    IPhysicsWorkerAdmission() = default;
    IPhysicsWorkerAdmission(const IPhysicsWorkerAdmission&) = default;
    IPhysicsWorkerAdmission& operator=(const IPhysicsWorkerAdmission&) = default;
    IPhysicsWorkerAdmission(IPhysicsWorkerAdmission&&) = default;
    IPhysicsWorkerAdmission& operator=(IPhysicsWorkerAdmission&&) = default;
    virtual ~IPhysicsWorkerAdmission() = default;
    [[nodiscard]] virtual PhysicsWorkerLease reserve(std::size_t bytes,
                                                     std::size_t threads) const = 0;
};
class PhysicsWorkerBudget final : public IPhysicsWorkerAdmission {
public:
    PhysicsWorkerBudget(std::shared_ptr<RetainedMemoryBudget> memory,
                        std::size_t maximumInstances,
                        std::size_t maximumThreads);
    ~PhysicsWorkerBudget() override = default;
    PhysicsWorkerBudget(const PhysicsWorkerBudget&) = delete;
    PhysicsWorkerBudget& operator=(const PhysicsWorkerBudget&) = delete;
    PhysicsWorkerBudget(PhysicsWorkerBudget&&) = delete;
    PhysicsWorkerBudget& operator=(PhysicsWorkerBudget&&) = delete;
    // All three resources are checked under this owner's gate before returning
    // a lease. Typed refusal leaves its usage unchanged; no physical allocation.
    [[nodiscard]] PhysicsWorkerLease reserve(std::size_t bytes, std::size_t threads) const override;
    [[nodiscard]] PhysicsWorkerResourceUsage usage() const;

private:
    std::shared_ptr<PhysicsWorkerLease::State> state_;
};
} // namespace rgn::test_lab
