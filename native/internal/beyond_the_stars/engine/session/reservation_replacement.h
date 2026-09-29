#pragma once

#include <beyond_the_stars/engine/session/navigation_service_state.h>
#include <beyond_the_stars/engine/session/service_planning.h>

#include <memory>
#include <optional>

namespace beyond_the_stars::engine_detail {
/// Prepared controller and route ownership shared by ordinary group replans and route catalogs.
/// The surrounding transaction retains this object at a stable address while forecasts run.
struct ServicePlanning::ReservationReplacement {
    NavigationService::Implementation::Agent* agent{};
    Work work;
    std::optional<MovementController> controller;
    std::unique_ptr<NavigationService> playback, currentPlayback;
    bool newRequest{};
};
} // namespace beyond_the_stars::engine_detail
