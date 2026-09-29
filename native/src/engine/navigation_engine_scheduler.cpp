#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/navigation_engine_scheduler.h>
#include <beyond_the_stars/engine/navigation_engine_types.h>
#include <beyond_the_stars/navigation/foundation/memory/reserve_capacity.h>
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>
#include <beyond_the_stars/planning/core/navigation_pathing_types.h>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

namespace beyond_the_stars::engine_detail {
namespace {
void rejectFailure(const std::shared_ptr<AsyncRequestState>& request, const char* message) {
    if (!request)
        return;
    try {
        request->reject({NavigationEngineStatus::noRoute, 0, PathStatus::invalidRequest, message});
    } catch (const std::bad_alloc&) {
        request->reject(
            {NavigationEngineStatus::budgetExceeded, 0, PathStatus::budgetExceeded, {}});
    }
}
} // namespace

NavigationEngineRequestState AsyncRequestState::state() const noexcept {
    return state_.load(std::memory_order_acquire);
}

bool AsyncRequestState::ready() const noexcept {
    const auto current = state();
    return current == NavigationEngineRequestState::succeeded
           || current == NavigationEngineRequestState::failed
           || current == NavigationEngineRequestState::cancelled;
}

bool AsyncRequestState::cancelled() const noexcept {
    return cancellation_->load(std::memory_order_relaxed);
}

bool AsyncRequestState::cancel() noexcept {
    std::scoped_lock lock(mutex_);
    cancellation_->store(true, std::memory_order_relaxed);
    auto current = state_.load(std::memory_order_acquire);
    while (current == NavigationEngineRequestState::queued
           && !state_.compare_exchange_weak(
               current, NavigationEngineRequestState::cancelled, std::memory_order_acq_rel)) {}
    condition_.notify_all();
    return current == NavigationEngineRequestState::queued
           || current == NavigationEngineRequestState::running;
}

bool AsyncRequestState::markRunning() noexcept {
    auto expected = NavigationEngineRequestState::queued;
    return state_.compare_exchange_strong(
        expected, NavigationEngineRequestState::running, std::memory_order_acq_rel);
}

void AsyncRequestState::complete(NavigationStartResult result) {
    const bool succeeded = static_cast<bool>(result);
    {
        std::scoped_lock lock(mutex_);
        result_ = std::move(result);
        // The predicate must change under the wait mutex; an atomic alone can lose a wakeup
        // between wait's predicate check and its registration with the condition variable.
        state_.store(succeeded ? NavigationEngineRequestState::succeeded
                               : NavigationEngineRequestState::failed,
                     std::memory_order_release);
    }
    condition_.notify_all();
}

void AsyncRequestState::reject(NavigationStartResult result) {
    {
        std::scoped_lock lock(mutex_);
        result_ = std::move(result);
        state_.store(cancelled() ? NavigationEngineRequestState::cancelled
                                 : NavigationEngineRequestState::failed,
                     std::memory_order_release);
    }
    condition_.notify_all();
}

bool AsyncRequestState::waitFor(std::chrono::milliseconds timeout) const {
    std::unique_lock lock(mutex_);
    return condition_.wait_for(lock, timeout, [&] {
        const auto current = state();
        return current == NavigationEngineRequestState::succeeded
               || current == NavigationEngineRequestState::failed
               || current == NavigationEngineRequestState::cancelled;
    });
}

void AsyncRequestState::wait() const {
    std::unique_lock lock(mutex_);
    condition_.wait(lock, [&] { return ready(); });
}

std::optional<NavigationStartResult> AsyncRequestState::result() const {
    std::scoped_lock lock(mutex_);
    return result_;
}

std::shared_ptr<const std::atomic_bool> AsyncRequestState::cancellationFlag() const noexcept {
    return cancellation_;
}

NavigationEngineScheduler::NavigationEngineScheduler(std::size_t workerCount,
                                                     std::size_t maximumQueuedJobs,
                                                     const RetainedMemoryBudget* budget)
    : maximumQueuedJobs_(maximumQueuedJobs), requestAllocator_(budget), jobs_(requestAllocator_),
      retirement_(requestAllocator_), activeRequests_(requestAllocator_),
      workers_(requestAllocator_) {
    workers_.reserve(workerCount);
    for (std::size_t index = 0; index < workerCount; ++index) {
        static_cast<void>(index);
        workers_.emplace_back([this](std::stop_token stopToken) { worker(stopToken); });
    }
}

NavigationEngineScheduler::~NavigationEngineScheduler() {
    cancelAll();
    for (auto& workerThread : workers_)
        workerThread.request_stop();
    condition_.notify_all();
}

std::shared_ptr<AsyncRequestState> NavigationEngineScheduler::submit(
    int priority, std::function<void(const std::shared_ptr<AsyncRequestState>&)> task) {
    if (!task)
        return {};
    Job prepared{
        priority, 0, {}, std::allocate_shared<RequestTask>(requestAllocator_, std::move(task)), {}};
    std::scoped_lock lock(mutex_);
    if (jobs_.atCapacity(maximumQueuedJobs_) || nextId_ == std::numeric_limits<std::uint64_t>::max()
        || nextSequence_ == std::numeric_limits<std::uint64_t>::max())
        return {};
    foundation_detail::reserveGeometrically(retirement_, jobs_.size() + 1);
    auto request =
        std::allocate_shared<AsyncRequestState>(requestAllocator_, nextId_, requestAllocator_);
    // Metadata and heap insertion are one publication under the queue lock. On allocation
    // refusal no worker may execute a task whose submitter did not receive its request.
    activeRequests_.emplace(request->id(), request);
    try {
        prepared.sequence = nextSequence_;
        prepared.request = request;
        jobs_.push(std::move(prepared));
    } catch (...) {
        activeRequests_.erase(request->id());
        throw;
    }
    ++nextId_;
    ++nextSequence_;
    submitted_.fetch_add(1, std::memory_order_relaxed);
    condition_.notify_one();
    return request;
}

bool NavigationEngineScheduler::submitDetached(int priority, std::function<void()> task) {
    if (!task)
        return false;
    Job prepared{priority,
                 0,
                 {},
                 {},
                 std::allocate_shared<DetachedTask>(requestAllocator_, std::move(task))};
    std::scoped_lock lock(mutex_);
    if (jobs_.atCapacity(maximumQueuedJobs_)
        || nextSequence_ == std::numeric_limits<std::uint64_t>::max())
        return false;
    foundation_detail::reserveGeometrically(retirement_, jobs_.size() + 1);
    prepared.sequence = nextSequence_;
    jobs_.push(std::move(prepared));
    ++nextSequence_;
    submitted_.fetch_add(1, std::memory_order_relaxed);
    condition_.notify_one();
    return true;
}

void NavigationEngineScheduler::cancelRequests() noexcept {
    cancelWork(false);
}

void NavigationEngineScheduler::cancelAll() noexcept {
    cancelWork(true);
}

void NavigationEngineScheduler::cancelWork(bool discardMaintenance) noexcept {
    std::vector<Job, foundation_detail::SharedBudgetAllocator<Job>> retired(requestAllocator_);
    {
        std::scoped_lock lock(mutex_);
        for (const auto& [id, weakRequest] : activeRequests_) {
            static_cast<void>(id);
            if (const auto request = weakRequest.lock(); request && !request->ready())
                static_cast<void>(request->cancel());
        }
        if (discardMaintenance)
            retired = jobs_.takeAll();
        else {
            retired.swap(retirement_);
            if (!jobs_.extractIf([](const Job& job) noexcept { return bool(job.request); },
                                 retired))
                std::terminate(); // Insertion must admit retirement before publishing any job.
        }
        cancelled_.fetch_add(static_cast<std::uint64_t>(retired.size()), std::memory_order_relaxed);
        activeRequests_.clear();
    }
    retired.clear();
    // Reentrant insertion may have admitted new retirement storage. Keep the larger
    // empty buffer; no live work is exchanged or destroyed under the lock.
    {
        std::scoped_lock lock(mutex_);
        if (retired.capacity() > retirement_.capacity())
            retired.swap(retirement_);
    }
}

EngineSchedulerStats NavigationEngineScheduler::stats() const noexcept {
    std::scoped_lock lock(mutex_);
    return {jobs_.size(),
            running_.load(std::memory_order_relaxed),
            submitted_.load(std::memory_order_relaxed),
            completed_.load(std::memory_order_relaxed),
            cancelled_.load(std::memory_order_relaxed)};
}

void NavigationEngineScheduler::worker(std::stop_token stopToken) {
    while (!stopToken.stop_requested()) {
        Job job;
        {
            std::unique_lock lock(mutex_);
            condition_.wait(lock, stopToken, [&] { return !jobs_.empty(); });
            if (stopToken.stop_requested())
                return;
            job = jobs_.pop();
        }
        if (job.request && !job.request->markRunning()) {
            cancelled_.fetch_add(1, std::memory_order_relaxed);
            retireRequest(job.request->id());
            continue;
        }
        running_.fetch_add(1, std::memory_order_relaxed);
        try {
            if (job.request)
                (*job.task)(job.request);
            else
                (*job.detachedTask)();
        } catch (const std::bad_alloc&) {
            // Error reporting must remain possible when admission or the upstream heap fails.
            if (job.request)
                job.request->reject(
                    {NavigationEngineStatus::budgetExceeded, 0, PathStatus::budgetExceeded, {}});
        } catch (const std::exception& failure) {
            rejectFailure(job.request, failure.what());
        } catch (...) {
            rejectFailure(job.request, "unhandled asynchronous navigation failure");
        }
        completed_.fetch_add(1, std::memory_order_relaxed);
        if (job.request && job.request->state() == NavigationEngineRequestState::cancelled)
            cancelled_.fetch_add(1, std::memory_order_relaxed);
        if (job.request)
            retireRequest(job.request->id());
        // An idle observation must not precede release of the active-request metadata charge.
        running_.fetch_sub(1, std::memory_order_relaxed);
    }
}

void NavigationEngineScheduler::retireRequest(std::uint64_t id) noexcept {
    std::scoped_lock lock(mutex_);
    activeRequests_.erase(id);
}

} // namespace beyond_the_stars::engine_detail
