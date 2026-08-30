#pragma once

#include <beyond_the_stars/navigation/runtime/query_scheduler/scheduled_navigation_query.h>

#include <cstddef>
#include <queue>
#include <unordered_map>
#include <vector>

namespace beyond_the_stars::runtime_detail {

class NavigationQueryQueue final {
public:
    [[nodiscard]] bool atCapacity(std::size_t capacity) const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] std::size_t pendingCount() const noexcept;

    void push(ScheduledNavigationQuery query);
    [[nodiscard]] ScheduledNavigationQuery pop();
    [[nodiscard]] std::vector<std::shared_ptr<NavigationQueryControlBlock>> drainPending();
    void requestCancellationForAll() noexcept;
    void erase(NavigationQueryId id) noexcept;

private:
    std::priority_queue<ScheduledNavigationQuery,
                        std::vector<ScheduledNavigationQuery>,
                        ScheduledNavigationQueryOrder>
        pending_;
    std::unordered_map<NavigationQueryId, std::shared_ptr<NavigationQueryControlBlock>> active_;
};

} // namespace beyond_the_stars::runtime_detail
