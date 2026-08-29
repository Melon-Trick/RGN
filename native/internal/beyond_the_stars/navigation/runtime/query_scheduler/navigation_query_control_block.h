#pragma once

#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>

namespace beyond_the_stars::runtime_detail {

[[nodiscard]] bool isTerminalQueryState(
    NavigationQueryState state) noexcept;

class NavigationQueryControlBlock final {
public:
    explicit NavigationQueryControlBlock(
        NavigationQueryId id = 0,
        NavigationQueryState initialState = NavigationQueryState::rejected);

    [[nodiscard]] NavigationQueryId id() const noexcept;
    [[nodiscard]] NavigationQueryState state() const noexcept;
    [[nodiscard]] bool ready() const noexcept;
    [[nodiscard]] bool requestCancellation() noexcept;
    [[nodiscard]] bool cancellationRequested() const noexcept;
    [[nodiscard]] std::shared_ptr<const std::atomic_bool>
    cancellationFlag() const noexcept;
    [[nodiscard]] bool waitFor(std::chrono::milliseconds timeout) const;
    [[nodiscard]] std::optional<PathResult> result() const;

    void markRunning() noexcept;
    void complete(NavigationQueryState finalState, PathResult result);

private:
    NavigationQueryId id_{};
    std::atomic<NavigationQueryState> state_{NavigationQueryState::rejected};
    std::shared_ptr<std::atomic_bool> cancellationRequested_;
    mutable std::mutex mutex_;
    mutable std::condition_variable completed_;
    std::optional<PathResult> result_;
};

} // namespace beyond_the_stars::runtime_detail
