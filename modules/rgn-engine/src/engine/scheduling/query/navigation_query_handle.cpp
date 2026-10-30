#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/engine/scheduling/query/navigation_query_control_block.h>
#include <rgn/planning/core/navigation_pathing_types.h>

#include <chrono>
#include <memory>
#include <optional>
#include <utility>

namespace rgn {

NavigationQueryHandle::NavigationQueryHandle(
    std::shared_ptr<runtime_detail::NavigationQueryControlBlock> state)
    : state_(std::move(state)) {}

NavigationQueryId NavigationQueryHandle::id() const noexcept {
    return state_ ? state_->id() : 0;
}

bool NavigationQueryHandle::valid() const noexcept {
    return state_ && state_->state() != NavigationQueryState::rejected;
}

NavigationQueryState NavigationQueryHandle::state() const noexcept {
    return state_ ? state_->state() : NavigationQueryState::rejected;
}

bool NavigationQueryHandle::ready() const noexcept {
    return !state_ || state_->ready();
}

bool NavigationQueryHandle::cancel() const noexcept {
    return state_ && state_->requestCancellation();
}

bool NavigationQueryHandle::waitFor(std::chrono::milliseconds timeout) const {
    return state_ && state_->waitFor(timeout);
}

std::optional<PathResult> NavigationQueryHandle::result() const {
    return state_ ? state_->result() : std::nullopt;
}

} // namespace rgn
