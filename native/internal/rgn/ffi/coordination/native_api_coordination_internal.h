#pragma once
#include <rgn/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <memory>
struct RgnReservations {
    std::shared_ptr<rgn::NavigationReservations> value;
    std::size_t maximumPoints{};
    std::size_t maximumAgents{};
};
