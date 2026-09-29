#pragma once

#include <beyond_the_stars/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/engine/scheduling/priority_work_queue.h>
#include <beyond_the_stars/navigation/foundation/memory/shared_budget_allocator.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::engine_detail {

class AsyncRequestState final {
public:
    explicit AsyncRequestState(
        std::uint64_t id,
        const foundation_detail::SharedBudgetAllocator<std::atomic_bool>& allocator = {})
        : id_(id), cancellation_(std::allocate_shared<std::atomic_bool>(allocator, false)) {}

    [[nodiscard]] std::uint64_t id() const noexcept {
        return id_;
    }
    [[nodiscard]] NavigationEngineRequestState state() const noexcept;
    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] bool cancelled() const noexcept;
    bool cancel() noexcept;
    bool markRunning() noexcept;
    void complete(NavigationStartResult result);
    void reject(NavigationStartResult result);
    void wait() const;
    [[nodiscard]] bool waitFor(std::chrono::milliseconds timeout) const;
    [[nodiscard]] std::optional<NavigationStartResult> result() const;
    [[nodiscard]] std::shared_ptr<const std::atomic_bool> cancellationFlag() const noexcept;

private:
    std::uint64_t id_{};
    std::atomic<NavigationEngineRequestState> state_{NavigationEngineRequestState::queued};
    std::shared_ptr<std::atomic_bool> cancellation_;
    mutable std::mutex mutex_;
    mutable std::condition_variable condition_;
    std::optional<NavigationStartResult> result_;
};

struct EngineSchedulerStats {
    std::size_t queued{};
    std::size_t running{};
    std::uint64_t submitted{};
    std::uint64_t completed{};
    std::uint64_t cancelled{};
};

class NavigationEngineScheduler final {
public:
    NavigationEngineScheduler(std::size_t workerCount,
                              std::size_t maximumQueuedJobs,
                              const RetainedMemoryBudget* budget = nullptr);
    ~NavigationEngineScheduler();
    NavigationEngineScheduler(const NavigationEngineScheduler&) = delete;
    NavigationEngineScheduler& operator=(const NavigationEngineScheduler&) = delete;
    NavigationEngineScheduler(NavigationEngineScheduler&&) = delete;
    NavigationEngineScheduler& operator=(NavigationEngineScheduler&&) = delete;

    [[nodiscard]] std::shared_ptr<AsyncRequestState>
    submit(int priority, std::function<void(const std::shared_ptr<AsyncRequestState>&)> task);
    /// Schedules Engine maintenance on the same priority queue as path requests.
    [[nodiscard]] bool submitDetached(int priority, std::function<void()> task);
    /// Cancels agent planning while preserving world maintenance and its priority/sequence.
    /// Removed captures are released outside the mutex after cancellation is published.
    /// Retiring is allocation-free; insertion admits its storage on the shared ledger.
    /// Reentrant submission/cancellation is allowed, but not destruction of this scheduler.
    void cancelRequests() noexcept;
    /// Shutdown policy: also discards pending maintenance. Running maintenance is joined.
    void cancelAll() noexcept;
    [[nodiscard]] EngineSchedulerStats stats() const noexcept;

private:
    using RequestTask = std::function<void(const std::shared_ptr<AsyncRequestState>&)>;
    using DetachedTask = std::function<void()>;
    struct Job {
        int priority{};
        std::uint64_t sequence{};
        std::shared_ptr<AsyncRequestState> request;
        // std::function's noexcept move can copy a small host callable. Only stable
        // owners move through the heap; callable construction happens before locking.
        std::shared_ptr<RequestTask> task;
        std::shared_ptr<DetachedTask> detachedTask;
    };
    void worker(std::stop_token stopToken);
    void retireRequest(std::uint64_t id) noexcept;
    void cancelWork(bool discardMaintenance) noexcept;

    const std::size_t maximumQueuedJobs_;
    // Shared allocator state outlives this scheduler when callers retain requests or tokens.
    foundation_detail::SharedBudgetAllocator<AsyncRequestState> requestAllocator_;
    mutable std::mutex mutex_;
    std::condition_variable_any condition_;
    runtime_detail::PriorityWorkQueue<Job, foundation_detail::SharedBudgetAllocator<Job>> jobs_;
    std::vector<Job, foundation_detail::SharedBudgetAllocator<Job>> retirement_;
    using ActiveRequest = std::pair<const std::uint64_t, std::weak_ptr<AsyncRequestState>>;
    std::unordered_map<std::uint64_t,
                       std::weak_ptr<AsyncRequestState>,
                       std::hash<std::uint64_t>,
                       std::equal_to<>,
                       foundation_detail::SharedBudgetAllocator<ActiveRequest>>
        activeRequests_;
    std::uint64_t nextId_{1};
    std::uint64_t nextSequence_{};
    std::atomic_size_t running_;
    std::atomic_uint64_t submitted_;
    std::atomic_uint64_t completed_;
    std::atomic_uint64_t cancelled_;
    // Join before destroying counters/queues, including partial constructor unwinding.
    std::vector<std::jthread, foundation_detail::SharedBudgetAllocator<std::jthread>> workers_;
};

} // namespace beyond_the_stars::engine_detail
