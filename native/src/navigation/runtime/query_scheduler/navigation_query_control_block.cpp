#include <beyond_the_stars/navigation/pathfinding/core/navigation_pathing_types.h>
#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/query_scheduler/navigation_query_control_block.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace beyond_the_stars::runtime_detail {

bool isTerminalQueryState(NavigationQueryState state) noexcept {
    return state == NavigationQueryState::rejected || state == NavigationQueryState::succeeded
           || state == NavigationQueryState::failed || state == NavigationQueryState::cancelled
           || state == NavigationQueryState::timedOut;
}

NavigationQueryControlBlock::NavigationQueryControlBlock(NavigationQueryId id,
                                                         NavigationQueryState initialState)
    : id_(id), state_(initialState),
      cancellationRequested_(std::make_shared<std::atomic_bool>(false)) {}

NavigationQueryId NavigationQueryControlBlock::id() const noexcept {
    return id_;
}

NavigationQueryState NavigationQueryControlBlock::state() const noexcept {
    return state_.load();
}

bool NavigationQueryControlBlock::ready() const noexcept {
    return isTerminalQueryState(state());
}

bool NavigationQueryControlBlock::requestCancellation() noexcept {
    if (ready())
        return false;
    cancellationRequested_->store(true);
    return true;
}

bool NavigationQueryControlBlock::cancellationRequested() const noexcept {
    return cancellationRequested_->load();
}

std::shared_ptr<const std::atomic_bool>
NavigationQueryControlBlock::cancellationFlag() const noexcept {
    return cancellationRequested_;
}

bool NavigationQueryControlBlock::waitFor(std::chrono::milliseconds timeout) const {
    if (timeout.count() < 0)
        return false;
    std::unique_lock lock(mutex_);
    return completed_.wait_for(lock, timeout, [this] { return ready(); });
}

std::optional<PathResult> NavigationQueryControlBlock::result() const {
    if (!ready())
        return std::nullopt;
    std::lock_guard lock(mutex_);
    return result_;
}

void NavigationQueryControlBlock::markRunning() noexcept {
    state_.store(NavigationQueryState::running);
}

void NavigationQueryControlBlock::complete(NavigationQueryState finalState, PathResult result) {
    {
        std::lock_guard lock(mutex_);
        result_ = std::move(result);
        state_.store(finalState);
    }
    completed_.notify_all();
}

} // namespace beyond_the_stars::runtime_detail
