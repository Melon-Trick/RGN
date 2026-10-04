#pragma once
#include <rgn/motion/control/reservation_cbs_route_support_contract.h>

#include <array>
#include <bit>
namespace rgn::coordination_detail {
// Unobserved pairs remain possible. Retain only complete noPath evidence
// obtained by already charged scalar queries, including same-key cached
// certificates.
struct CbsCompleteRouteSupport {
    std::array<std::uint64_t, 64> excludedFirst{}, excludedSecond{};
    void record(motion_detail::ReservationDepartureOption a,
                motion_detail::ReservationDepartureOption b,
                CbsPairEstimate value) {
        if (!value.exact || value.cost || a.tick || b.tick)
            return;
        excludedFirst.at(a.route) |= std::uint64_t{1} << b.route;
        excludedSecond.at(b.route) |= std::uint64_t{1} << a.route;
    }
    CbsSupportedRouteMasks reduce(std::uint64_t first, std::uint64_t second) const {
        CbsSupportedRouteMasks result{first, second};
        for (auto mask = first; mask; mask &= mask - 1) {
            auto route = static_cast<std::size_t>(std::countr_zero(mask));
            if ((excludedFirst[route] & second) == second)
                result.first &= ~(std::uint64_t{1} << route);
        }
        for (auto mask = second; mask; mask &= mask - 1) {
            auto route = static_cast<std::size_t>(std::countr_zero(mask));
            if ((excludedSecond[route] & first) == first)
                result.second &= ~(std::uint64_t{1} << route);
        }
        return result;
    }
};
static_assert(CbsCompleteRouteSupportStrategy<CbsCompleteRouteSupport>);
} // namespace rgn::coordination_detail
