#pragma once
#include <rgn/motion/control/reservation_relative_band_contract.h>
namespace rgn::coordination_detail {
struct ReservationExactContiguousRelativeBand {
    template <class Conflict, class Expand>
    std::optional<ReservationRelativeBandCertificate>
    operator()(std::span<const ReservationRelativeDelayBand> cache,
               const ReservationRelativeBandQuery& query,
               ReservationDifferenceBound maximum,
               const Conflict& conflict,
               const Expand& expand) const {
        for (const auto& band : cache) {
            expand();
            if (band.first == query.first && band.second == query.second
                && band.firstRoute == query.firstRoute && band.secondRoute == query.secondRoute
                && band.lower <= query.relative && query.relative <= band.upper)
                return ReservationRelativeBandCertificate{band, true};
        }
        if (!conflict(query.first, query.second, query.relative))
            return {};
        ReservationRelativeDelayBand band{query.first,
                                          query.second,
                                          query.relative,
                                          query.relative,
                                          query.firstRoute,
                                          query.secondRoute};
        while (band.lower > -maximum && conflict(query.first, query.second, band.lower - 1))
            --band.lower;
        while (band.upper < maximum && conflict(query.first, query.second, band.upper + 1))
            ++band.upper;
        return ReservationRelativeBandCertificate{band, false};
    }
};
} // namespace rgn::coordination_detail
