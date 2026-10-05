#pragma once
#include <rgn/motion/control/cbs/nearest_radial_pair_escape.h>
#include <rgn/motion/control/reservation_pair_cost_bound_contract.h>
namespace rgn::coordination_detail {
// Scalar compatibility consumer of the shared departure-envelope kernel. Cache
// payloads and host substitutions keep their existing value/completeness ABI.
struct CbsRadialPairExclusionBound {
    template <class Context>
    CbsPairEstimate operator()(Context& context,
                               std::size_t a,
                               std::size_t b,
                               motion_detail::ReservationDepartureOption first,
                               motion_detail::ReservationDepartureOption second,
                               std::size_t maximum,
                               double ceiling) const {
        static_assert(CbsPairEscapeStrategy<CbsNearestRadialPairEscape, Context>);
        return CbsNearestRadialPairEscape{}(context, a, b, first, second, maximum, ceiling).scalar;
    }
};
} // namespace rgn::coordination_detail