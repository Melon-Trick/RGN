#pragma once

#include <beyond_the_stars/engine/scheduling/navigation_query_scheduler.h>
#include <beyond_the_stars/engine/scheduling/query/navigation_query_control_block.h>

#include <chrono>
#include <cstdint>
#include <memory>

namespace beyond_the_stars::runtime_detail {

struct ScheduledNavigationQuery {
    int priority{};
    std::uint64_t sequence{};
    AsyncNavigationQuery query;
    std::shared_ptr<NavigationQueryControlBlock> control;
    std::chrono::steady_clock::time_point queuedAt;
};

} // namespace beyond_the_stars::runtime_detail
