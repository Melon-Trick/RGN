#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/test_lab/physics/worker_resources.h>

#include <cstddef>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <utility>

namespace rgn::test_lab {
struct PhysicsWorkerLease::State {
    State(std::shared_ptr<RetainedMemoryBudget> ledger, std::size_t instances, std::size_t threads)
        : memory(std::move(ledger)), maximumInstances(instances), maximumThreads(threads) {}
    std::shared_ptr<RetainedMemoryBudget> memory;
    const std::size_t maximumInstances, maximumThreads;
    std::mutex mutex;
    PhysicsWorkerResourceUsage used{};
};
PhysicsWorkerBudget::PhysicsWorkerBudget(std::shared_ptr<RetainedMemoryBudget> memory,
                                         std::size_t maximumInstances,
                                         std::size_t maximumThreads) {
    if (!memory)
        throw std::invalid_argument("worker admission requires a shared byte ledger");
    state_ = std::make_shared<PhysicsWorkerLease::State>(
        std::move(memory), maximumInstances, maximumThreads);
}
PhysicsWorkerLease PhysicsWorkerBudget::reserve(std::size_t bytes, std::size_t threads) const {
    const std::lock_guard lock(state_->mutex);
    if (state_->used.instances == state_->maximumInstances)
        throw PhysicsWorkerResourceError{PhysicsWorkerResourceFailure::instanceLimit};
    if (threads > state_->maximumThreads - state_->used.threads)
        throw PhysicsWorkerResourceError{PhysicsWorkerResourceFailure::threadLimit};
    auto memory = state_->memory->tryReserve(bytes);
    if (!memory)
        throw PhysicsWorkerResourceError{PhysicsWorkerResourceFailure::memoryLimit};
    ++state_->used.instances;
    state_->used.threads += threads;
    // This sum cannot overflow: these still-live reservations are a subset of
    // the shared subtraction-checked byte ledger's representable maximum.
    state_->used.bytes += bytes;
    return PhysicsWorkerLease{state_, std::move(*memory), threads};
}
PhysicsWorkerResourceUsage PhysicsWorkerBudget::usage() const {
    const std::lock_guard lock(state_->mutex);
    return state_->used;
}
PhysicsWorkerLease::PhysicsWorkerLease(std::shared_ptr<State> state,
                                       RetainedMemoryBudget::Reservation memory,
                                       std::size_t threads)
    : state_(std::move(state)), memory_(std::move(memory)), threads_(threads) {}
PhysicsWorkerLease::~PhysicsWorkerLease() {
    release();
}
PhysicsWorkerLease::PhysicsWorkerLease(PhysicsWorkerLease&&) noexcept = default;
PhysicsWorkerLease& PhysicsWorkerLease::operator=(PhysicsWorkerLease&& other) noexcept {
    if (this != &other) {
        release();
        state_ = std::move(other.state_);
        memory_ = std::move(other.memory_);
        threads_ = other.threads_;
    }
    return *this;
}
bool PhysicsWorkerLease::valid() const noexcept {
    return bool(state_);
}
void PhysicsWorkerLease::release() noexcept {
    if (!state_)
        return;
    const auto retained = state_;
    const std::lock_guard lock(retained->mutex);
    --retained->used.instances;
    retained->used.threads -= threads_;
    retained->used.bytes -= memory_.bytes();
    memory_ = RetainedMemoryBudget::Reservation{};
    state_.reset();
}
} // namespace rgn::test_lab
