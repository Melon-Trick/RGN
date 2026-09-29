#pragma once

#include <beyond_the_stars/engine/events/navigation_event_stream.h>
#include <beyond_the_stars/engine/world/navigation_snapshot.h>
#include <beyond_the_stars/navigation/configuration/navigation_defaults.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

namespace beyond_the_stars {

/// Monotonic identity assigned to a submitted asynchronous query.
using NavigationQueryId = std::uint64_t;

/// Terminal and non-terminal states of asynchronous navigation work.
enum class NavigationQueryState {
    rejected,
    queued,
    running,
    succeeded,
    failed,
    cancelled,
    timedOut,
};

/// Worker-pool and admission limits for NavigationQueryScheduler.
struct NavigationQuerySchedulerSettings {
    std::size_t workerCount{configuration::defaults::runtime::scheduler::workerCount};
    std::size_t maximumQueuedQueries{
        configuration::defaults::runtime::scheduler::maximumQueuedQueries};

    [[nodiscard]] bool valid() const noexcept {
        return workerCount > 0 && maximumQueuedQueries > 0;
    }
};

/// Fully self-contained work item executed against an immutable world snapshot.
struct AsyncNavigationQuery {
    std::shared_ptr<const NavigationSnapshot> snapshot;
    Vec3 start{};
    Vec3 goal{};
    QueryOptions options{};
    float maximumInterVolumeGap{};
    int priority{};
    std::chrono::milliseconds maximumQueueWait{};
    std::chrono::milliseconds maximumRuntime{};
};

/// Lock-free observable counters and current queue occupancy.
struct NavigationQuerySchedulerStats {
    std::size_t queued{};
    std::size_t running{};
    std::uint64_t submitted{};
    std::uint64_t completed{};
    std::uint64_t cancelled{};
    std::uint64_t timedOut{};
    std::uint64_t rejected{};
    std::size_t queueHighWatermark{};
    std::uint64_t totalQueueWaitNanoseconds{};
    std::uint64_t totalExecutionNanoseconds{};
};

namespace runtime_detail {
class NavigationQueryControlBlock;
}

/// Copyable observer/cancellation token for one submitted query.
class NavigationQueryHandle final {
public:
    /// Constructs an invalid handle.
    NavigationQueryHandle() = default;

    [[nodiscard]] NavigationQueryId id() const noexcept;
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationQueryState state() const noexcept;
    [[nodiscard]] bool ready() const noexcept;
    bool cancel() const noexcept;
    [[nodiscard]] bool waitFor(std::chrono::milliseconds timeout) const;
    [[nodiscard]] std::optional<PathResult> result() const;

private:
    friend class NavigationQueryScheduler;
    explicit NavigationQueryHandle(
        std::shared_ptr<runtime_detail::NavigationQueryControlBlock> state);
    std::shared_ptr<runtime_detail::NavigationQueryControlBlock> state_;
};

/// Bounded priority scheduler for snapshot-isolated path queries.
///
/// Destruction performs shutdown. Cancellation is cooperative: already-running planners observe
/// query budgets/cancellation at their normal checkpoints rather than being forcefully interrupted.
/// Pending work is retired atomically; terminal states are published before its host owners
/// are released outside the scheduler lock. Ordinary read/submit calls may reenter from
/// release callbacks (submissions during shutdown are rejected). Shutdown does not allocate
/// its own retirement storage; event sinks remain responsible for their noexcept contract.
/// Do not destroy the scheduler, or join it from one of its own worker callbacks.
class NavigationQueryScheduler final {
public:
    /// Starts worker threads using @p settings and an optional event sink.
    explicit NavigationQueryScheduler(NavigationQuerySchedulerSettings settings = {},
                                      std::shared_ptr<NavigationEventSink> events = {});
    ~NavigationQueryScheduler();
    NavigationQueryScheduler(const NavigationQueryScheduler&) = delete;
    NavigationQueryScheduler& operator=(const NavigationQueryScheduler&) = delete;
    NavigationQueryScheduler(NavigationQueryScheduler&&) noexcept;
    NavigationQueryScheduler& operator=(NavigationQueryScheduler&&) noexcept;

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] NavigationQueryHandle submit(AsyncNavigationQuery query);
    void cancelAll() noexcept;
    void shutdown() noexcept;
    [[nodiscard]] NavigationQuerySchedulerStats stats() const noexcept;

private:
    struct Implementation;
    std::unique_ptr<Implementation> implementation_;
};

} // namespace beyond_the_stars
