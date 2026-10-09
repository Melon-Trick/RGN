#pragma once

#include <rgn/motion/control/reservation/candidate_view.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <optional>

namespace rgn::coordination_detail {
struct CbsDelayWindow {
    std::size_t steps{};
    double quantum{};
};
// Pure time-domain admission after group validation (count > 0). Align departure
// ticks to the recovery timestep while preserving the configured delay ceiling.
// An absent value means the finite/indexable time domain cannot be represented.
inline std::optional<CbsDelayWindow>
cbsDelayWindow(const NavigationReservationSettings& tableSettings,
               const NavigationReservationRecoverySettings& recovery,
               std::size_t count) {
    assert(count > 0);
    const double maximumDelay =
        static_cast<double>(tableSettings.maximumDelaySteps) * tableSettings.delayStepSeconds;
    const double quantum =
        std::ceil(tableSettings.delayStepSeconds / static_cast<double>(recovery.timeStep))
        * static_cast<double>(recovery.timeStep);
    const double rawSteps = std::floor(maximumDelay / quantum);
    if (!std::isfinite(maximumDelay) || !std::isfinite(quantum) || quantum <= 0
        || !std::isfinite(rawSteps)
        || rawSteps >= static_cast<double>(std::numeric_limits<std::size_t>::max()))
        return std::nullopt;
    const auto delaySteps =
        std::min(tableSettings.maximumDelaySteps, static_cast<std::size_t>(rawSteps));
    if (delaySteps > std::numeric_limits<std::size_t>::max() / count)
        return std::nullopt;
    return CbsDelayWindow{delaySteps, quantum};
}
// Borrow validated nonempty route catalogs and charge every knot in their original
// order. No memory allocation, ownership transfer or retained callback. A finite
// result includes the full delay window; failure keeps invalidRequest semantics.
template <class Expand>
std::optional<double> cbsRouteHorizon(motion_detail::ReservationCandidateView agents,
                                      double now,
                                      CbsDelayWindow window,
                                      const Expand& expand) {
    double horizon = now;
    for (std::size_t a = 0; a < agents.size(); ++a) {
        for (const auto& route : agents.routes(a)) {
            const auto& points = route.schedule.points;
            for (std::size_t i = 0; i < points.size(); ++i) {
                expand();
                if (!points[i].position.finite() || !std::isfinite(points[i].seconds)
                    || (i > 0 && points[i].seconds <= points[i - 1].seconds))
                    return std::nullopt;
            }
            horizon = std::max(horizon, points.back().seconds);
        }
    }
    horizon += static_cast<double>(window.steps) * window.quantum;
    if (!std::isfinite(horizon))
        return std::nullopt;
    return horizon;
}
} // namespace rgn::coordination_detail
