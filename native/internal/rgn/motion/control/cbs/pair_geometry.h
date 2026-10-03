#pragma once

#include <rgn/motion/control/cbs/trajectory_capture.h>
#include <rgn/motion/control/reservation_departure_options.h>

namespace rgn::coordination_detail {
// Borrow validated catalogs and their index capture under the snapshot read
// lock. Both storage owners and their PMR resource outlive this geometry/views.
// Clock/margin are already admitted; selecting a route neither copies points
// nor charges work. Keep each radius+margin addition in float before widening.
struct CbsPairGeometry {
    motion_detail::ReservationCandidateView agents;
    const CbsTrajectoryCapture& captured;
    double quantum{}, horizon{};
    float trackingMargin{};

    [[nodiscard]] ReservationTrajectoryIndex::View
    view(std::size_t agent, motion_detail::ReservationDepartureOption option) const {
        return {&captured.routes[agent][option.route],
                static_cast<double>(option.tick) * quantum,
                horizon,
                true};
    }
    [[nodiscard]] double radius(std::size_t a,
                                motion_detail::ReservationDepartureOption first,
                                std::size_t b,
                                motion_detail::ReservationDepartureOption second) const {
        return static_cast<double>(agents.routes(a)[first.route].execution.radius + trackingMargin)
               + static_cast<double>(agents.routes(b)[second.route].execution.radius
                                     + trackingMargin);
    }
};
} // namespace rgn::coordination_detail
