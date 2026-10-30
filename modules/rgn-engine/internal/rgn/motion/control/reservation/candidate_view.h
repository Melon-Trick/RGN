#pragma once

#include <rgn/motion/control/navigation_reservation_catalog.h>
#include <rgn/motion/control/reservation/forecast_view.h>

#include <cstddef>
#include <span>

namespace rgn::motion_detail {
/// One borrowed view for both legacy single-route inputs and physical route catalogs.
/// No forecast copy or allocation is needed to adapt the original public entry points.
class ReservationCandidateView final {
public:
    explicit ReservationCandidateView(std::span<const NavigationPreparedReservation> agents)
        : fixed_(agents) {}
    explicit ReservationCandidateView(std::span<const NavigationPreparedReservationCatalog> agents)
        : catalogs_(agents) {}
    explicit ReservationCandidateView(std::span<const ReservationCatalogReadView> agents)
        : views_(agents) {}
    [[nodiscard]] const NavigationReservationDestination*
    destination(std::size_t agent) const noexcept {
        if (!views_.empty())
            return views_[agent].destination ? &*views_[agent].destination : nullptr;
        return !catalogs_.empty() && catalogs_[agent].destination ? &*catalogs_[agent].destination
                                                                  : nullptr;
    }
    [[nodiscard]] std::size_t size() const noexcept {
        return !views_.empty()     ? views_.size()
               : catalogs_.empty() ? fixed_.size()
                                   : catalogs_.size();
    }
    [[nodiscard]] ReservationRouteReadView routes(std::size_t agent) const noexcept {
        if (!views_.empty())
            return views_[agent].routes;
        return catalogs_.empty() ? fixed_.subspan(agent, 1) : catalogs_[agent].routes;
    }

private:
    std::span<const NavigationPreparedReservation> fixed_;
    std::span<const NavigationPreparedReservationCatalog> catalogs_;
    std::span<const ReservationCatalogReadView> views_;
};

/// Route alternatives may change motion and duration, never the agent's physical observation,
/// occupancy envelope, owner, captured table revision or final navigation anchor.
[[nodiscard]] inline bool sameReservationAgent(const ReservationPreparedReadView& first,
                                               const ReservationPreparedReadView& second,
                                               bool exactDestination = true) {
    const auto& a = first.observed;
    const auto& b = second.observed;
    return first.execution.table == second.execution.table
           && first.execution.revision == second.execution.revision
           && first.execution.identity == second.execution.identity
           && first.execution.radius == second.execution.radius
           && first.execution.centerOffset == second.execution.centerOffset
           && a.position == b.position && a.velocity == b.velocity
           && a.acceleration == b.acceleration && a.forward == b.forward && a.up == b.up
           && a.support == b.support
           && (!exactDestination
               || first.schedule.terminal.position == second.schedule.terminal.position);
}
} // namespace rgn::motion_detail
