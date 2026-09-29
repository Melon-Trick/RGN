#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/scheduling/query/navigation_query_queue.h>
#include <beyond_the_stars/engine/scheduling/query/scheduled_navigation_query.h>

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace beyond_the_stars::runtime_detail {

bool NavigationQueryQueue::atCapacity(std::size_t capacity) const noexcept {
    return pending_.atCapacity(capacity);
}

bool NavigationQueryQueue::empty() const noexcept {
    return pending_.empty();
}

std::size_t NavigationQueryQueue::pendingCount() const noexcept {
    return pending_.size();
}

void NavigationQueryQueue::push(ScheduledNavigationQuery&& query) {
    active_.emplace(query.control->id(), query.control);
    try {
        pending_.push(std::move(query));
    } catch (...) {
        active_.erase(query.control->id());
        throw;
    }
}

ScheduledNavigationQuery NavigationQueryQueue::pop() {
    return pending_.pop();
}

std::vector<ScheduledNavigationQuery> NavigationQueryQueue::drainPending() noexcept {
    return pending_.takeAll();
}

void NavigationQueryQueue::requestCancellationForAll() noexcept {
    for (const auto& [id, control] : active_) {
        static_cast<void>(id);
        static_cast<void>(control->requestCancellation());
    }
}

void NavigationQueryQueue::erase(NavigationQueryId id) noexcept {
    active_.erase(id);
}

} // namespace beyond_the_stars::runtime_detail
