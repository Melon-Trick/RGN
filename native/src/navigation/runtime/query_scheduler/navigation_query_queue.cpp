#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/query_scheduler/navigation_query_queue.h>
#include <beyond_the_stars/navigation/runtime/query_scheduler/scheduled_navigation_query.h>

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace beyond_the_stars::runtime_detail {

bool NavigationQueryQueue::atCapacity(std::size_t capacity) const noexcept {
    return pending_.size() >= capacity;
}

bool NavigationQueryQueue::empty() const noexcept {
    return pending_.empty();
}

std::size_t NavigationQueryQueue::pendingCount() const noexcept {
    return pending_.size();
}

void NavigationQueryQueue::push(ScheduledNavigationQuery query) {
    active_.emplace(query.control->id(), query.control);
    pending_.push(std::move(query));
}

ScheduledNavigationQuery NavigationQueryQueue::pop() {
    ScheduledNavigationQuery query = pending_.top();
    pending_.pop();
    return query;
}

std::vector<std::shared_ptr<NavigationQueryControlBlock>> NavigationQueryQueue::drainPending() {
    std::vector<std::shared_ptr<NavigationQueryControlBlock>> drained;
    drained.reserve(pending_.size());
    while (!pending_.empty()) {
        drained.push_back(pending_.top().control);
        pending_.pop();
    }
    return drained;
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
