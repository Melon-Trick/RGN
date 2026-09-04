#pragma once

#include <beyond_the_stars/navigation/engine/navigation_engine_runtime.h>
#include <beyond_the_stars/navigation/runtime/scheduling/priority_work_queue.h>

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
    explicit AsyncRequestState(std::uint64_t id) : id_(id) {}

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
    std::shared_ptr<std::atomic_bool> cancellation_{std::make_shared<std::atomic_bool>(false)};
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
    NavigationEngineScheduler(std::size_t workerCount, std::size_t maximumQueuedJobs);
    ~NavigationEngineScheduler();
    NavigationEngineScheduler(const NavigationEngineScheduler&) = delete;
    NavigationEngineScheduler& operator=(const NavigationEngineScheduler&) = delete;
    NavigationEngineScheduler(NavigationEngineScheduler&&) = delete;
    NavigationEngineScheduler& operator=(NavigationEngineScheduler&&) = delete;

    [[nodiscard]] std::shared_ptr<AsyncRequestState>
    submit(int priority, std::function<void(const std::shared_ptr<AsyncRequestState>&)> task);
    /// Schedules Engine maintenance on the same priority queue as path requests.
    [[nodiscard]] bool submitDetached(int priority, std::function<void()> task);
    void cancelAll() noexcept;
    [[nodiscard]] EngineSchedulerStats stats() const noexcept;

private:
    struct Job {
        int priority{};
        std::uint64_t sequence{};
        std::shared_ptr<AsyncRequestState> request;
        std::function<void(const std::shared_ptr<AsyncRequestState>&)> task;
        std::function<void()> detachedTask;
    };
    void worker(std::stop_token stopToken);
    void retireRequest(std::uint64_t id) noexcept;

    const std::size_t maximumQueuedJobs_;
    mutable std::mutex mutex_;
    std::condition_variable_any condition_;
    runtime_detail::PriorityWorkQueue<Job> jobs_;
    std::unordered_map<std::uint64_t, std::weak_ptr<AsyncRequestState>> activeRequests_;
    std::vector<std::jthread> workers_;
    std::uint64_t nextId_{1};
    std::uint64_t nextSequence_{};
    std::atomic_size_t running_;
    std::atomic_uint64_t submitted_;
    std::atomic_uint64_t completed_;
    std::atomic_uint64_t cancelled_;
};

} // namespace beyond_the_stars::engine_detail
