#pragma once
#include <rgn/motion/control/reservation_cbs_conflict_selection.h>
namespace rgn::coordination_detail {
// Pure ordinal rank of an already certified conflict; higher is preferred.
// Borrow the immutable options and canonical cost service synchronously. No
// geometry, node state, allocation, callback retention or budget credit. A rank
// is neither cardinality, an admissible distance nor a collision certificate.
template <class Rank, class Context>
concept CbsConflictRank =
    requires(const Rank& rank,
             Context& context,
             std::span<const motion_detail::ReservationDepartureOption> options,
             std::size_t first,
             std::size_t second) {
        { rank(context, options, first, second) } -> std::same_as<double>;
    };
} // namespace rgn::coordination_detail
