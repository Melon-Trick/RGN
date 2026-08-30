#pragma once

#include <beyond_the_stars/navigation/events/navigation_event_stream.h>
#include <beyond_the_stars/navigation/runtime/navigation_snapshot.h>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>

namespace beyond_the_stars {

using NavigationQueryId = std::uint64_t;

enum class NavigationQueryState {
    rejected,
    queued,
    running,
    succeeded,
    failed,
    cancelled,
    timedOut,
};

struct NavigationQuerySchedulerSettings {
    std::size_t workerCount{2};
    std::size_t maximumQueuedQueries{1'024};

    [[nodiscard]] bool valid() const noexcept {
        return workerCount > 0 && maximumQueuedQueries > 0;
    }
};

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

class NavigationQueryHandle final {
public:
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

class NavigationQueryScheduler final {
public:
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
