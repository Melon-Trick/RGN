#pragma once

#include <rgn/motion/control/cbs/time_domain.h>
#include <rgn/planning/core/query_failure.h>

#include <array>
#include <limits>
#include <stdexcept>

namespace cbs_test {
inline void timeDomainAdmission() {
    using namespace rgn;
    using namespace rgn::coordination_detail;
    NavigationReservationSettings table;
    table.delayStep(.375).delaySteps(8);
    NavigationReservationRecoverySettings recovery;
    recovery.timeStep = .25f;
    for (const std::size_t count : {1U, 4U, 64U}) {
        const auto window = cbsDelayWindow(table, recovery, count);
        if (!window || window->steps != 6 || window->quantum != .5)
            throw std::runtime_error("CBS delay window lost aligned bounded departures");
    }
    table.delaySteps(0);
    if (const auto window = cbsDelayWindow(table, recovery, 1); !window || window->steps != 0)
        throw std::runtime_error("CBS zero-delay domain was rejected");
    table.delaySteps(8);
    if (cbsDelayWindow(table, recovery, std::numeric_limits<std::size_t>::max()))
        throw std::runtime_error("CBS participant/tick indexing overflow was admitted");
    table.delayStep(std::numeric_limits<double>::max());
    if (cbsDelayWindow(table, recovery, 1))
        throw std::runtime_error("CBS nonfinite delay ceiling was admitted");

    std::array<NavigationPreparedReservation, 2> agents;
    agents[0].schedule.points = {{{1, 0, 2}, 0}, {{2, 0, 3}, 2}, {{2, 0, 3}, 4}};
    agents[1].schedule.points = {{{4, 0, 5}, 0}, {{5, 0, 6}, 3}, {{5, 0, 6}, 5}};
    const motion_detail::ReservationCandidateView view(agents);
    std::size_t work{};
    const auto charge = [&] { ++work; };
    if (cbsRouteHorizon(view, 0, {6, .5}, charge) != 8. || work != 6
        || agents[0].schedule.points.front().position != Vec3{1, 0, 2}
        || agents[1].schedule.points.back().seconds != 5)
        throw std::runtime_error("CBS horizon changed borrowed routes or knot accounting");
    std::array<NavigationPreparedReservationCatalog, 1> catalogs;
    catalogs[0].routes = agents;
    work = 0;
    if (cbsRouteHorizon(motion_detail::ReservationCandidateView(catalogs), 0, {6, .5}, charge) != 8.
        || work != 6)
        throw std::runtime_error("CBS fixed/catalog time-domain adapters diverged");
    agents[0].schedule.points[1].seconds = 0;
    work = 0;
    if (cbsRouteHorizon(view, 0, {6, .5}, charge) || work != 2)
        throw std::runtime_error("CBS nonmonotone knots bypassed temporal admission");
    agents[0].schedule.points[1].seconds = 2;
    work = 0;
    if (cbsRouteHorizon(view, 0, {8, std::numeric_limits<double>::max()}, charge) || work != 6)
        throw std::runtime_error("CBS nonfinite horizon bypassed temporal admission");
    bool cancelled = false;
    try {
        static_cast<void>(cbsRouteHorizon(
            view, 0, {6, .5}, [] { throw query_detail::QueryFailure(PathStatus::cancelled); }));
    } catch (const query_detail::QueryFailure& error) {
        cancelled = error.status == PathStatus::cancelled;
    }
    if (!cancelled)
        throw std::runtime_error("CBS time-domain admission swallowed cancellation");
}
} // namespace cbs_test
