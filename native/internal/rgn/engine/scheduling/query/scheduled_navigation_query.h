#pragma once

#include <rgn/engine/scheduling/navigation_query_scheduler.h>
#include <rgn/engine/scheduling/query/navigation_query_control_block.h>

#include <chrono>
#include <cstdint>
#include <memory>

namespace rgn::runtime_detail {

struct ScheduledNavigationQuery {
    int priority{};
    std::uint64_t sequence{};
    AsyncNavigationQuery query;
    std::shared_ptr<NavigationQueryControlBlock> control;
    std::chrono::steady_clock::time_point queuedAt;
};

} // namespace rgn::runtime_detail
