#pragma once

#include <beyond_the_stars/navigation/runtime/navigation_query_scheduler.h>
#include <beyond_the_stars/navigation/runtime/query_scheduler/navigation_query_control_block.h>

#include <chrono>
#include <cstdint>
#include <memory>

namespace beyond_the_stars::runtime_detail {

struct ScheduledNavigationQuery {
    int priority{};
    std::uint64_t sequence{};
    AsyncNavigationQuery query;
    std::shared_ptr<NavigationQueryControlBlock> control;
    std::chrono::steady_clock::time_point queuedAt{};
};

struct ScheduledNavigationQueryOrder {
    [[nodiscard]] bool operator()(const ScheduledNavigationQuery& lhs,
                                  const ScheduledNavigationQuery& rhs) const noexcept {
        if (lhs.priority != rhs.priority)
            return lhs.priority < rhs.priority;
        return lhs.sequence > rhs.sequence;
    }
};

} // namespace beyond_the_stars::runtime_detail
