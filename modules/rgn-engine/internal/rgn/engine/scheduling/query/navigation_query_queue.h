#pragma once

#include <rgn/engine/scheduling/query/scheduled_navigation_query.h>
#include <rgn/framework/scheduling/priority_work_queue.h>

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace rgn::runtime_detail {

class NavigationQueryQueue final {
public:
    [[nodiscard]] bool atCapacity(std::size_t capacity) const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::size_t pendingCount() const noexcept;

    void push(ScheduledNavigationQuery&& query);
    [[nodiscard]] ScheduledNavigationQuery pop();
    [[nodiscard]] std::vector<ScheduledNavigationQuery> drainPending() noexcept;
    void requestCancellationForAll() noexcept;
    void erase(NavigationQueryId id) noexcept;

private:
    PriorityWorkQueue<ScheduledNavigationQuery> pending_;
    std::unordered_map<NavigationQueryId, std::shared_ptr<NavigationQueryControlBlock>> active_;
};

} // namespace rgn::runtime_detail
