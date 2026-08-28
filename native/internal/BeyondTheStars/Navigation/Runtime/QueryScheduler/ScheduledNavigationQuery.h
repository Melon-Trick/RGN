#pragma once

#include <BeyondTheStars/Navigation/Runtime/NavigationQueryScheduler.h>
#include <BeyondTheStars/Navigation/Runtime/QueryScheduler/NavigationQueryControlBlock.h>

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
    [[nodiscard]] bool operator()(
        const ScheduledNavigationQuery& lhs,
        const ScheduledNavigationQuery& rhs) const noexcept {
        if (lhs.priority != rhs.priority)
            return lhs.priority < rhs.priority;
        return lhs.sequence > rhs.sequence;
    }
};

} // namespace beyond_the_stars::runtime_detail
