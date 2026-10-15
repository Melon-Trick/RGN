#pragma once

#include <rgn/engine/session/navigation_service_state.h>
#include <rgn/engine/session/service_planning.h>

#include <memory>
#include <optional>

namespace rgn::engine_detail {
/// Prepared controller and route ownership shared by ordinary group replans and route catalogs.
/// The surrounding transaction retains this object at a stable address while forecasts run.
struct ServicePlanning::ReservationReplacement {
    NavigationService::Implementation::Agent* agent{};
    Work work;
    std::optional<MovementController> controller;
    std::unique_ptr<NavigationService> playback, currentPlayback;
    bool newRequest{};
    std::optional<Vec3> requestedDestination;
};
} // namespace rgn::engine_detail
