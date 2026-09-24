#pragma once
#include <beyond_the_stars/planning/coordination/navigation_reservations.h>

#include <cstddef>
#include <memory>
struct BtsReservations {
    std::shared_ptr<beyond_the_stars::NavigationReservations> value;
    std::size_t maximumPoints{};
    std::size_t maximumAgents{};
};
